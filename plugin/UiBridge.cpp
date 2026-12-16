#include "UiBridge.h"
#include "menu_bridge.h"

namespace
{
// Menu page numbers (PageNames in the firmware's menu.h).
constexpr int globalPage = 7, perfPage = 10, stepPage = 11, euklidPage = 12, fxPage = 15;
constexpr int numSubPages = 8, numSlots = 8;

const char* const trackNames[LEXY_TRACKS] = { "Drum 1", "Drum 2", "Drum 3", "Snare", "Cymbal", "Hat Cl", "Hat Op" };
const char* const trackShort[LEXY_TRACKS] = { "BD", "T1", "T2", "SN", "CY", "CH", "OH" };
// Sub pages of a voice page, in menuPages order.
const char* const voiceTabs[numSubPages] = { "Osc", "Amp", "Mod", "FM", "Trans", "Filter", "LFO", "Mix" };

juce::var slotVar (int page, int sub, int slot, uint16_t param, uint8_t text)
{
    char shortName[4], category[17], longName[17];
    lexy_menu_label (text, shortName, category, longName);
    uint8_t lo = 0, hi = 0;
    lexy_menu_range (param, &lo, &hi);

    auto* o = new juce::DynamicObject();
    o->setProperty ("page", page);
    o->setProperty ("sub", sub);
    o->setProperty ("slot", slot);
    o->setProperty ("param", (int) param);
    o->setProperty ("short", juce::String (shortName).trim());
    o->setProperty ("category", juce::String (category).trim());
    o->setProperty ("name", juce::String (longName).trim());
    o->setProperty ("min", (int) lo);
    o->setProperty ("max", (int) hi);
    const auto dtype = lexy_menu_dtype (param) & 0xff;
    // DTYPE_MENU, DTYPE_ON_OFF: a short list of named values.
    o->setProperty ("discrete", (dtype == 3 || dtype == 6) && hi < 16);
    // DTYPE_PM63: centred around zero.
    o->setProperty ("bipolar", dtype == 4);
    return o;
}

juce::var subVar (int page, int sub, const juce::String& label)
{
    juce::Array<juce::var> slots;
    for (int slot = 0; slot < numSlots; ++slot)
    {
        uint16_t param;
        uint8_t text;
        if (lexy_menu_slot ((uint8_t) page, (uint8_t) sub, (uint8_t) slot, &param, &text))
            slots.add (slotVar (page, sub, slot, param, text));
    }
    auto* o = new juce::DynamicObject();
    o->setProperty ("sub", sub);
    o->setProperty ("label", label);
    o->setProperty ("slots", slots);
    return o;
}

juce::var pageVar (const juce::String& id, const juce::String& label, int page, const juce::StringArray& subLabels)
{
    juce::Array<juce::var> subs;
    for (int sub = 0; sub < subLabels.size(); ++sub)
    {
        auto s = subVar (page, sub, subLabels[sub]);
        if (s["slots"].size() > 0)
            subs.add (s);
    }
    auto* o = new juce::DynamicObject();
    o->setProperty ("id", id);
    o->setProperty ("label", label);
    o->setProperty ("page", page);
    o->setProperty ("subs", subs);
    return o;
}

juce::Array<juce::var> bits (const uint16_t (&bars)[LEXY_STEPS / 16])
{
    juce::Array<juce::var> out;
    for (auto b : bars)
        out.add ((int) b);
    return out;
}
} // namespace

juce::var UiBridge::model()
{
    juce::Array<juce::var> tracks;
    for (int t = 0; t < LEXY_TRACKS; ++t)
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("name", trackNames[t]);
        o->setProperty ("short", trackShort[t]);
        o->setProperty ("page", pageVar ("voice" + juce::String (t), trackNames[t], t, juce::StringArray (voiceTabs, numSubPages)));
        tracks.add (o);
    }

    juce::Array<juce::var> kitPages;
    kitPages.add (pageVar ("fx", "FX", fxPage, { "Type", "Tube", "Ring", "Comp", "Delay", "Reverb" }));
    kitPages.add (pageVar ("perf", "Perf", perfPage, { "Perf" }));
    kitPages.add (pageVar ("euklid", "Euklid", euklidPage, { "Euklid" }));
    kitPages.add (pageVar ("global", "Global", globalPage, { "Global", "Clock" }));

    auto* o = new juce::DynamicObject();
    o->setProperty ("tracks", tracks);
    o->setProperty ("kitPages", kitPages);
    o->setProperty ("stepPage", pageVar ("step", "Step", stepPage, { "Step", "Locks" }));
    o->setProperty ("patterns", LEXY_PATTERNS);
    o->setProperty ("steps", LEXY_STEPS);
    return o;
}

juce::var UiBridge::state (LexyProcessor& p)
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("ownsEngine", p.ownsEngine());
    const auto card = p.getCardFolder();
    o->setProperty ("card", card == juce::File() ? juce::String() : card.getFileName());
    if (! p.ownsEngine())
        return o;

    const auto& snap = p.snapshot();
    const auto& st = snap.status;
    o->setProperty ("running", st.running != 0);
    o->setProperty ("hostPlaying", snap.hostPlaying);
    o->setProperty ("bpm", (int) st.bpm);
    o->setProperty ("pattern", (int) st.activePattern);
    o->setProperty ("pendingPattern", (int) st.pendingPattern);

    juce::Array<juce::var> steps, position, muted, length, velocity, flam;
    for (int t = 0; t < LEXY_TRACKS; ++t)
    {
        steps.add (bits (st.steps[t]));
        position.add ((int) st.step[t]);
        muted.add (st.muted[t] != 0);
        length.add ((int) st.length[t]);
        juce::Array<juce::var> v, f;
        for (int s = 0; s < LEXY_STEPS; ++s)
        {
            v.add ((int) st.velocity[t][s]);
            f.add ((int) st.flam[t][s]);
        }
        velocity.add (v);
        flam.add (f);
    }
    o->setProperty ("steps", steps);
    o->setProperty ("position", position);
    o->setProperty ("muted", muted);
    o->setProperty ("length", length);
    o->setProperty ("kit", (int) st.kit);
    juce::StringArray kitNames;
    for (const auto& name : st.kitNames)
        kitNames.add (juce::String (name).trim());
    o->setProperty ("kitNames", kitNames);
    o->setProperty ("velocity", velocity);
    o->setProperty ("flam", flam);

    // Values and their display texts for every parameter.
    const auto numParams = std::min<int> (lexy_engine_num_params(), (int) snap.params.size());
    juce::Array<juce::var> values, texts;
    char text[48];
    for (int i = 0; i < numParams; ++i)
    {
        values.add ((int) snap.params[(size_t) i]);
        lexy_menu_format ((uint16_t) i, snap.params[(size_t) i], text);
        texts.add (juce::String (text));
    }
    o->setProperty ("values", values);
    o->setProperty ("texts", texts);
    return o;
}

bool UiBridge::act (LexyProcessor& p, const juce::String& action, const juce::Array<juce::var>& args)
{
    const auto arg = [&args] (int i) { return i < args.size() ? (int) args[i] : 0; };
    const auto u8 = [] (int v) { return (uint8_t) juce::jlimit (0, 255, v); };

    EngineCommand c {};
    if (action == "nudge")
    {
        c = { EngineCommand::Nudge, u8 (arg (0)), u8 (arg (1)), u8 (arg (2)), (int16_t) juce::jlimit (-255, 255, arg (3)) };
    }
    else if (action == "toggleStep")
        c = { EngineCommand::ToggleStep, u8 (arg (0)), u8 (arg (1)), u8 (arg (2)) };
    else if (action == "selectTrack")
        c = { EngineCommand::SelectTrack, u8 (arg (0)) };
    else if (action == "trigger")
        c = { EngineCommand::Trigger, u8 (arg (0)), u8 (arg (1)) };
    else if (action == "mute")
        c = { EngineCommand::Mute, u8 (arg (0)), u8 (arg (1)) };
    else if (action == "play")
        c = { EngineCommand::Play, u8 (arg (0)) };
    else if (action == "loadKit")
        c = { EngineCommand::LoadKit, u8 (arg (0)) };
    else if (action == "selectStep")
        c = { EngineCommand::SelectStep, u8 (arg (0)), u8 (arg (1)), u8 (arg (2)) };
    else if (action == "roll")
        c = { EngineCommand::Roll, u8 (arg (0)), u8 (arg (1)) };
    else if (action == "selectPattern")
        c = { EngineCommand::SelectPattern, u8 (arg (0)) };
    else
        return false;
    p.post (c);
    return true;
}
