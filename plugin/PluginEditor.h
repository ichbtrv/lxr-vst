#pragma once

#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>

class LexyEditor final : public juce::AudioProcessorEditor
{
public:
    explicit LexyEditor (LexyProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void refresh();

    LexyProcessor& lexy;
    juce::Label status;
    juce::TextButton chooseCard { "Choose card folder..." };
    juce::TextButton clearCard { "Use init kit" };
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LexyEditor)
};
