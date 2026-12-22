juce_add_plugin(LexyII
    PRODUCT_NAME "Lexy II"
    COMPANY_NAME "ichbtrv"
    BUNDLE_ID com.ichbtrv.lexy-ii
    PLUGIN_MANUFACTURER_CODE Ichb
    PLUGIN_CODE Lxy2
    ICON_BIG ${CMAKE_CURRENT_SOURCE_DIR}/icon.png
    FORMATS VST3 AU Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    NEEDS_WEB_BROWSER TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    VST3_CATEGORIES Instrument Drum)

# The web UI (ui/) is built with npm and embedded as a zip the editor serves from memory.
find_program(NPM npm REQUIRED)
set(UI_DIR ${CMAKE_SOURCE_DIR}/ui)
set(UI_ZIP ${CMAKE_CURRENT_BINARY_DIR}/ui.zip)
file(GLOB_RECURSE UI_SOURCES CONFIGURE_DEPENDS ${UI_DIR}/src/*)
add_custom_command(
    OUTPUT ${UI_DIR}/node_modules/.package-lock.json
    COMMAND ${NPM} ci --no-audit --no-fund
    WORKING_DIRECTORY ${UI_DIR}
    DEPENDS ${UI_DIR}/package.json ${UI_DIR}/package-lock.json
    COMMENT "Installing UI dependencies")
add_custom_command(
    OUTPUT ${UI_ZIP}
    COMMAND ${NPM} run build
    COMMAND ${CMAKE_COMMAND} -E rm -f ${UI_ZIP}
    COMMAND ${CMAKE_COMMAND} -E chdir ${UI_DIR}/dist ${CMAKE_COMMAND} -E tar cf ${UI_ZIP} --format=zip .
    WORKING_DIRECTORY ${UI_DIR}
    DEPENDS ${UI_SOURCES} ${UI_DIR}/index.html ${UI_DIR}/vite.config.ts ${UI_DIR}/tsconfig.json
            ${UI_DIR}/node_modules/.package-lock.json
    COMMENT "Building the UI")
juce_add_binary_data(LexyUi HEADER_NAME LexyUi.h NAMESPACE LexyUi SOURCES ${UI_ZIP})

target_sources(LexyII PRIVATE
    PluginProcessor.cpp
    PluginEditor.cpp
    UiBridge.cpp)

target_compile_definitions(LexyII PUBLIC
    JUCE_WEB_BROWSER=1
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(LexyII
    PRIVATE
        lexy_engine
        LexyUi
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

add_executable(host_clock_test HostClockTest.cpp)
add_test(NAME host_transport_clock_does_not_drift COMMAND host_clock_test)
