juce_add_plugin(LexyII
    PRODUCT_NAME "Lexy II"
    COMPANY_NAME "ichbtrv"
    BUNDLE_ID com.ichbtrv.lexy-ii
    PLUGIN_MANUFACTURER_CODE Ichb
    PLUGIN_CODE Lxy2
    FORMATS VST3 AU Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    VST3_CATEGORIES Instrument Drum)

target_sources(LexyII PRIVATE
    PluginProcessor.cpp
    PluginEditor.cpp)

target_compile_definitions(LexyII PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(LexyII
    PRIVATE
        lexy_engine
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
