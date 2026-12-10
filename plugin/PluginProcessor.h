#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <vector>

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

    // The folder that plays the role of the LXR's SD card. Empty: boot with the init kit.
    void setCardFolder (const juce::File& folder);
    juce::File getCardFolder() const { return cardFolder; }

    // The engine is global C state, so only the first instance in a process owns it.
    bool ownsEngine() const { return owner; }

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
    void renderEngineBlock();

    bool owner = false;
    juce::File cardFolder;

    double hostRate = 44100.0;
    double ratio = 1.0; // engine samples per host sample

    // Engine output not yet resampled: St1 L/R, St2 L/R.
    std::array<std::vector<float>, 4> pending;
    std::array<juce::WindowedSincInterpolator, 4> resamplers;
    std::vector<float> scratch;

    // Engine time (in engine samples) of the next block to render and of the next host sample.
    double engineRendered = 0.0;
    double engineConsumed = 0.0;
    std::vector<TimedBytes> events;

    bool hostWasPlaying = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LexyProcessor)
};
