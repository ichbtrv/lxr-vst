#pragma once

#include "PluginProcessor.h"
#include <juce_core/juce_core.h>

// Translates between the web UI and the engine: the menu model, the live state, and actions.
namespace UiBridge
{
// Pages, sub pages and slots the UI can show, with labels and ranges from the firmware menu.
juce::var model();
// The engine snapshot plus value texts, polled by the UI.
juce::var state (LexyProcessor&);
// Runs one UI action. Returns false for an unknown action.
bool act (LexyProcessor&, const juce::String& action, const juce::Array<juce::var>& args);
}
