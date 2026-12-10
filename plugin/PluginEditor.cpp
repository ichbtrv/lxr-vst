#include "PluginEditor.h"

LexyEditor::LexyEditor (LexyProcessor& p)
    : AudioProcessorEditor (p), lexy (p)
{
    status.setJustificationType (juce::Justification::topLeft);
    addAndMakeVisible (status);
    addAndMakeVisible (chooseCard);
    addAndMakeVisible (clearCard);

    chooseCard.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Choose a copy of the LXR SD card", lexy.getCardFolder());
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                              [this] (const juce::FileChooser& fc)
                              {
                                  const auto folder = fc.getResult();
                                  if (folder.isDirectory())
                                  {
                                      lexy.setCardFolder (folder);
                                      refresh();
                                  }
                              });
    };
    clearCard.onClick = [this]
    {
        lexy.setCardFolder ({});
        refresh();
    };

    refresh();
    setSize (480, 200);
}

void LexyEditor::refresh()
{
    if (! lexy.ownsEngine())
    {
        status.setText ("Another Lexy II instance is already running in this process.\n"
                        "The engine is single-instance, so this one is silent.",
                        juce::dontSendNotification);
        chooseCard.setEnabled (false);
        clearCard.setEnabled (false);
        return;
    }

    const auto card = lexy.getCardFolder();
    const auto source = card == juce::File() ? juce::String ("Init kit, empty patterns")
                                             : "Card: " + card.getFullPathName();
    status.setText (source + "\n\n"
                    "Plays notes from the host's MIDI using the LXR's MIDI note and CC map.\n"
                    "The sequencer follows the host's tempo and start/stop.",
                    juce::dontSendNotification);
}

void LexyEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1b1b1f));
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("Lexy II", 16, 12, getWidth() - 32, 28, juce::Justification::left);
}

void LexyEditor::resized()
{
    auto area = getLocalBounds().reduced (16);
    area.removeFromTop (36);
    auto buttons = area.removeFromBottom (28);
    chooseCard.setBounds (buttons.removeFromLeft (200));
    buttons.removeFromLeft (8);
    clearCard.setBounds (buttons.removeFromLeft (140));
    area.removeFromBottom (8);
    status.setBounds (area);
}
