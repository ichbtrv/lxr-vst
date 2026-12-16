#pragma once

#include "PluginProcessor.h"
#include <juce_gui_extra/juce_gui_extra.h>
#include <memory>

class LexyEditor final : public juce::AudioProcessorEditor
{
public:
    explicit LexyEditor (LexyProcessor&);

    void resized() override;

private:
    juce::WebBrowserComponent::Options makeOptions();
    void chooseCard();
    void chooseImport (bool kit);

    LexyProcessor& lexy;
    std::unique_ptr<juce::ZipFile> ui;
    juce::WebBrowserComponent browser;
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LexyEditor)
};
