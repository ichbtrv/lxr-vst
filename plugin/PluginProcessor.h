#pragma once

#include "HostClock.h"
#include "lexy_engine.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <vector>

// One engine command from the UI, applied on the audio thread before the next engine block.
struct EngineCommand
{
    enum Type : uint8_t { Nudge, ToggleStep, SelectTrack, Trigger, Mute, SelectPattern, Play, SelectStep, Roll, LoadKit };
    Type type;
    uint8_t a = 0, b = 0, c = 0;
    int16_t value = 0;
};

// What the UI shows, copied from the engine after every engine block.
struct EngineSnapshot
{
    LexyStatus status {};
    std::array<uint8_t, 512> params {};
    bool hostPlaying = false;
};

// Single-writer, single-reader triple buffer: the audio thread publishes, the message thread reads.
class SnapshotBuffer
{
public:
    EngineSnapshot& back() { return buffers[backIndex]; }
    void publish() { backIndex = middle.exchange ((uint8_t) (backIndex | freshBit)) & indexMask; }
    const EngineSnapshot& read()
    {
        if (middle.load() & freshBit)
            frontIndex = middle.exchange (frontIndex) & indexMask;
        return buffers[frontIndex];
    }

private:
    static constexpr uint8_t freshBit = 4, indexMask = 3;
    std::array<EngineSnapshot, 3> buffers;
    std::atomic<uint8_t> middle { 1 };
    uint8_t backIndex = 0, frontIndex = 2;
};

class LexyProcessor final : public juce::AudioProcessor
{
public:
    LexyProcessor();
    ~LexyProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // The folder that plays the role of the LXR's SD card: a card copy or one project folder.
    // Empty: boot with the init kit. False, changing nothing, if folder is neither.
    bool setCardFolder (const juce::File& folder);
    juce::File getCardFolder() const { return cardFolder; }

    // Load one kit (.snd) or pattern (.pat) file into the current kit or active pattern.
    // Message thread; false if the file couldn't be loaded.
    bool importKit (const juce::File& file);
    bool importPattern (const juce::File& file);

    // The engine is global C state, so only the first instance in a process owns it.
    bool ownsEngine() const { return owner; }

    // Message thread only.
    void post (const EngineCommand& command);
    const EngineSnapshot& snapshot() { return snapshots.read(); }

private:
    struct TimedBytes
    {
        double engineTime;
        uint8_t bytes[3];
        int size;
    };

    void bootEngine();
    void queue (double engineTime, const uint8_t* bytes, int size);
    void addTransportClock (int numSamples);
    void applyCommands();
    void renderEngineBlock();

    bool owner = false;
    juce::File cardFolder;

    double hostRate = 44100.0;
    double ratio = 1.0; // engine samples per host sample

    // Engine output not yet resampled: St1 L/R, St2 L/R.
    std::array<std::vector<float>, 4> pending;
    std::array<juce::WindowedSincInterpolator, 4> resamplers;
    std::vector<float> scratch;

    double engineRendered = 0.0;
    double engineConsumed = 0.0;
    std::vector<TimedBytes> events;

    bool hostWasPlaying = false;
    HostClock hostClock;

    static constexpr int commandCapacity = 256;
    juce::AbstractFifo commandFifo { commandCapacity };
    std::array<EngineCommand, commandCapacity> commands;

    SnapshotBuffer snapshots;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LexyProcessor)
};
