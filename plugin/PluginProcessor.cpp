#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "menu_bridge.h"

#include <algorithm>
#include <cmath>

namespace
{
std::atomic<bool> engineTaken { false };

constexpr uint8_t midiClock = 0xF8;
constexpr uint8_t midiStart = 0xFA;
constexpr uint8_t midiStop = 0xFC;
constexpr uint8_t syncToMidi = 2;
constexpr double clocksPerQuarter = 24.0;
}

LexyProcessor::LexyProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("St1", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("St2", juce::AudioChannelSet::stereo(), false))
{
    bool expected = false;
    owner = engineTaken.compare_exchange_strong (expected, true);
    if (owner)
        bootEngine();
}

LexyProcessor::~LexyProcessor()
{
    if (owner)
        engineTaken = false;
}

void LexyProcessor::bootEngine()
{
    const auto path = cardFolder.getFullPathName();
    lexy_engine_init (path.isEmpty() ? nullptr : path.toRawUTF8());
    lexy_engine_set_sync (syncToMidi);
    for (auto& p : pending)
        p.clear();
    for (auto& r : resamplers)
        r.reset();
    events.clear();
    engineRendered = engineConsumed = 0.0;
    hostWasPlaying = false;
}

bool LexyProcessor::setCardFolder (const juce::File& folder)
{
    if (folder != juce::File() && ! lexy_engine_is_card (folder.getFullPathName().toRawUTF8()))
        return false;
    cardFolder = folder;
    if (! owner)
        return true;
    suspendProcessing (true);
    bootEngine();
    suspendProcessing (false);
    return true;
}

bool LexyProcessor::importKit (const juce::File& file)
{
    if (! owner)
        return false;
    suspendProcessing (true);
    const bool ok = lexy_engine_import_kit (file.getFullPathName().toRawUTF8()) != 0;
    suspendProcessing (false);
    return ok;
}

bool LexyProcessor::importPattern (const juce::File& file)
{
    if (! owner)
        return false;
    suspendProcessing (true);
    const bool ok = lexy_engine_import_pattern (file.getFullPathName().toRawUTF8()) != 0;
    suspendProcessing (false);
    return ok;
}

bool LexyProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    const auto aux = layouts.getChannelSet (false, 1);
    return aux.isDisabled() || aux == juce::AudioChannelSet::stereo();
}

void LexyProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    hostRate = sampleRate;
    ratio = LEXY_ENGINE_RATE / sampleRate;
    const auto reserve = (size_t) (samplesPerBlock * ratio) + 4 * LEXY_BLOCK;
    for (auto& p : pending)
    {
        p.clear();
        p.reserve (reserve);
    }
    for (auto& r : resamplers)
        r.reset();
    scratch.assign ((size_t) samplesPerBlock, 0.0f);
    events.clear();
    events.reserve (1024);
    engineRendered = engineConsumed = 0.0;
    setLatencySamples ((int) std::lround (juce::WindowedSincInterpolator::getBaseLatency() / ratio));
}

void LexyProcessor::queue (double engineTime, const uint8_t* bytes, int size)
{
    TimedBytes e { engineTime, {}, size };
    std::copy (bytes, bytes + size, e.bytes);
    events.push_back (e);
}

void LexyProcessor::addTransportClock (int numSamples)
{
    auto* playHead = getPlayHead();
    if (playHead == nullptr)
        return;
    const auto position = playHead->getPosition();
    if (! position.hasValue())
        return;

    const bool playing = position->getIsPlaying();
    if (playing != hostWasPlaying)
    {
        if (playing)
            lexy_engine_set_sync (2);
        const uint8_t msg = playing ? midiStart : midiStop;
        queue (engineConsumed, &msg, 1);
        hostWasPlaying = playing;
    }
    if (! playing)
        return;

    const auto ppq = position->getPpqPosition();
    const auto bpm = position->getBpm();
    if (! ppq.hasValue() || ! bpm.hasValue() || *bpm <= 0.0)
        return;

    // One MIDI clock every 1/24 quarter note that falls inside this block.
    const double quartersPerSample = *bpm / (60.0 * hostRate);
    const double startClock = *ppq * clocksPerQuarter;
    const double endClock = startClock + numSamples * quartersPerSample * clocksPerQuarter;
    for (double c = std::ceil (startClock); c < endClock; c += 1.0)
    {
        const double offset = (c - startClock) / (quartersPerSample * clocksPerQuarter);
        queue (engineConsumed + offset * ratio, &midiClock, 1);
    }
}

void LexyProcessor::post (const EngineCommand& command)
{
    const auto scope = commandFifo.write (1);
    if (scope.blockSize1 > 0)
        commands[(size_t) scope.startIndex1] = command;
}

void LexyProcessor::applyCommands()
{
    const auto scope = commandFifo.read (commandFifo.getNumReady());
    const auto apply = [this] (int start, int count)
    {
        for (int i = start; i < start + count; ++i)
        {
            const auto& c = commands[(size_t) i];
            switch (c.type)
            {
                case EngineCommand::Nudge: lexy_menu_nudge (c.a, c.b, c.c, c.value); break;
                case EngineCommand::ToggleStep: lexy_engine_toggle_step (c.a, c.b, c.c); break;
                case EngineCommand::SelectTrack: lexy_engine_select_track (c.a); break;
                case EngineCommand::Trigger: lexy_engine_trigger (c.a, c.b); break;
                case EngineCommand::Mute: lexy_engine_set_mute (c.a, c.b); break;
                case EngineCommand::SelectPattern: lexy_engine_select_pattern (c.a); break;
                case EngineCommand::Play: lexy_engine_play (c.a); break;
                case EngineCommand::SelectStep: lexy_engine_select_step (c.a, c.b, c.c); break;
                case EngineCommand::Roll: lexy_engine_roll (c.a, c.b); break;
                case EngineCommand::LoadKit: lexy_menu_load_kit (c.a); break;
            }
        }
    };
    apply (scope.startIndex1, scope.blockSize1);
    apply (scope.startIndex2, scope.blockSize2);
}

void LexyProcessor::renderEngineBlock()
{
    applyCommands();

    // Events land on the first engine block that starts at or after them, like the hardware,
    // which also applies incoming MIDI between 64-sample blocks.
    const double blockEnd = engineRendered + LEXY_BLOCK;
    size_t used = 0;
    for (; used < events.size() && events[used].engineTime < blockEnd; ++used)
        lexy_engine_midi (events[used].bytes, events[used].size);
    events.erase (events.begin(), events.begin() + (std::ptrdiff_t) used);

    int16_t st1[LEXY_BLOCK * 2], st2[LEXY_BLOCK * 2];
    lexy_engine_render (st1, st2);
    for (int i = 0; i < LEXY_BLOCK; ++i)
    {
        pending[0].push_back (st1[i * 2] / 32768.0f);
        pending[1].push_back (st1[i * 2 + 1] / 32768.0f);
        pending[2].push_back (st2[i * 2] / 32768.0f);
        pending[3].push_back (st2[i * 2 + 1] / 32768.0f);
    }
    engineRendered = blockEnd;

    auto& snap = snapshots.back();
    lexy_engine_status (&snap.status);
    const auto numParams = std::min<size_t> (lexy_engine_num_params(), snap.params.size());
    for (size_t i = 0; i < numParams; ++i)
        snap.params[i] = lexy_engine_param ((uint16_t) i);
    snap.hostPlaying = hostWasPlaying;
    snapshots.publish();
}

void LexyProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    buffer.clear();
    if (! owner)
        return;

    const bool auxConnected = getBusCount (false) > 1 && getBus (false, 1)->isEnabled();
    lexy_engine_set_outputs (1, auxConnected ? 1 : 0);

    addTransportClock (numSamples);
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        if (msg.isSysEx() || msg.getRawDataSize() > 3)
            continue;
        queue (engineConsumed + meta.samplePosition * ratio, msg.getRawData(), msg.getRawDataSize());
    }
    std::stable_sort (events.begin(), events.end(),
                      [] (const TimedBytes& a, const TimedBytes& b) { return a.engineTime < b.engineTime; });

    // The interpolator may read one input sample beyond ratio * numSamples.
    const auto needed = (size_t) std::ceil (numSamples * ratio) + 2;
    while (pending[0].size() < needed)
        renderEngineBlock();

    if ((int) scratch.size() < numSamples)
        scratch.resize ((size_t) numSamples);

    int consumed = 0;
    for (int ch = 0; ch < 4; ++ch)
    {
        consumed = resamplers[(size_t) ch].process (ratio, pending[(size_t) ch].data(), scratch.data(), numSamples);
        const int outChannel = ch;
        if (outChannel < buffer.getNumChannels() && (ch < 2 || auxConnected))
            buffer.copyFrom (outChannel, 0, scratch.data(), numSamples);
    }
    for (auto& p : pending)
        p.erase (p.begin(), p.begin() + consumed);
    engineConsumed += consumed;
    midi.clear();
}

void LexyProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree state ("LexyII");
    state.setProperty ("cardFolder", cardFolder.getFullPathName(), nullptr);
    if (owner)
    {
        juce::MemoryBlock engineState (lexy_engine_state_size());
        suspendProcessing (true);
        lexy_engine_save_state (static_cast<uint8_t*> (engineState.getData()));
        suspendProcessing (false);
        state.setProperty ("engine", engineState, nullptr);
    }
    juce::MemoryOutputStream out (destData, false);
    state.writeToStream (out);
}

void LexyProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto state = juce::ValueTree::readFromData (data, (size_t) sizeInBytes);
    if (! state.isValid())
        return;
    const auto path = state.getProperty ("cardFolder").toString();
    cardFolder = path.isEmpty() ? juce::File() : juce::File (path);
    if (! owner)
        return;

    suspendProcessing (true);
    bootEngine();
    if (const auto* engineState = state.getProperty ("engine").getBinaryData())
        lexy_engine_load_state (static_cast<const uint8_t*> (engineState->getData()), engineState->getSize());
    suspendProcessing (false);
}

juce::AudioProcessorEditor* LexyProcessor::createEditor()
{
    return new LexyEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LexyProcessor();
}
