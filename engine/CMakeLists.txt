# The LXR firmware engine, compiled for desktop. firmware/ is an unmodified copy of the
# upstream sources; shim/ stands in for the STM32 hardware; host/ is the plugin's entry point.

set(FW ${CMAKE_CURRENT_SOURCE_DIR}/firmware/Src)

add_library(lexy_engine STATIC
    ${FW}/Parameters.c
    ${FW}/frontPanelParser.c
    ${FW}/menu/Cc2Text.c
    ${FW}/menu/copyClearTools.c
    ${FW}/Preset/initKit.c
    ${FW}/Preset/presetManager.c
    ${FW}/Soundengine/FIFO.c
    ${FW}/Soundengine/FxBus.c
    ${FW}/Soundengine/Soundengine.c
    ${FW}/Soundengine/MIDI/CortexParser.c
    ${FW}/Soundengine/MIDI/MidiMessages.c
    ${FW}/Soundengine/MIDI/MidiParser.c
    ${FW}/Soundengine/MIDI/MidiVoiceControl.c
    ${FW}/Soundengine/MIDI/ParameterArray.c
    ${FW}/Soundengine/Sequencer/clockSync.c
    ${FW}/Soundengine/Sequencer/EuklidGenerator.c
    ${FW}/Soundengine/DSPAudio/1PoleLp.c
    ${FW}/Soundengine/DSPAudio/automationNode.c
    ${FW}/Soundengine/DSPAudio/BufferTools.c
    ${FW}/Soundengine/DSPAudio/CymbalVoice.c
    ${FW}/Soundengine/DSPAudio/Decay.c
    ${FW}/Soundengine/DSPAudio/distortion.c
    ${FW}/Soundengine/DSPAudio/dither.c
    ${FW}/Soundengine/DSPAudio/DrumVoice.c
    ${FW}/Soundengine/DSPAudio/HiHat.c
    ${FW}/Soundengine/DSPAudio/lfo.c
    ${FW}/Soundengine/DSPAudio/mixer.c
    ${FW}/Soundengine/DSPAudio/modulationNode.c
    ${FW}/Soundengine/DSPAudio/Oscillator.c
    ${FW}/Soundengine/DSPAudio/random.c
    ${FW}/Soundengine/DSPAudio/ResonantFilter.c
    ${FW}/Soundengine/DSPAudio/Samples.c
    ${FW}/Soundengine/DSPAudio/SlopeEg2.c
    ${FW}/Soundengine/DSPAudio/snapEg.c
    ${FW}/Soundengine/DSPAudio/Snare.c
    ${FW}/Soundengine/DSPAudio/squareRootLut.c
    ${FW}/Soundengine/DSPAudio/TiltEq.c
    ${FW}/Soundengine/DSPAudio/transientGenerator.c
    ${FW}/Soundengine/DSPAudio/transientTables.c
    ${FW}/Soundengine/DSPAudio/wavetable.c
    ${FW}/Soundengine/DSPAudio/FX/Compressor.c
    ${FW}/Soundengine/DSPAudio/FX/Delay.c
    ${FW}/Soundengine/DSPAudio/FX/Distortion.c
    ${FW}/Soundengine/DSPAudio/FX/FxRamBuffer.c
    ${FW}/Soundengine/DSPAudio/FX/Reverb.c
    ${FW}/Soundengine/DSPAudio/FX/Ringmod.c
    ${FW}/Soundengine/DSPAudio/FX/VerbTools/AllpassDelay.c
    ${FW}/Soundengine/DSPAudio/FX/VerbTools/sinCos.c
    ${FW}/Soundengine/DSPAudio/FX/VerbTools/VerbDelay.c
    ${FW}/Soundengine/DSPAudio/FX/VerbTools/VerbModDelay.c
    shim/ff_stdio.c
    shim/hardware_stubs.c
    host/lexy_engine.c
    host/menu_bridge.c
    host/sequencer_bridge.c)

target_include_directories(lexy_engine
    PUBLIC host
    PRIVATE shim firmware/Inc)
set_target_properties(lexy_engine PROPERTIES
    C_STANDARD 11
    C_EXTENSIONS ON
    POSITION_INDEPENDENT_CODE ON)
target_compile_options(lexy_engine PRIVATE
    -include ${CMAKE_CURRENT_SOURCE_DIR}/shim/desktop_prelude.h
    -O3
    -w)
target_link_libraries(lexy_engine PRIVATE m)

add_executable(lexy_render tools/lexy_render.c)
target_link_libraries(lexy_render PRIVATE lexy_engine)

add_executable(lexy_sync_test tools/lexy_sync_test.c)
target_link_libraries(lexy_sync_test PRIVATE lexy_engine)
add_test(NAME sequencer_follows_midi_clock COMMAND lexy_sync_test)

add_executable(lexy_edit_test tools/lexy_edit_test.c)
target_link_libraries(lexy_edit_test PRIVATE lexy_engine)
add_test(NAME editing_api COMMAND lexy_edit_test)

add_executable(lexy_card_test tools/lexy_card_test.c)
target_link_libraries(lexy_card_test PRIVATE lexy_engine)
add_test(NAME boots_from_card_and_project_folders COMMAND lexy_card_test)

add_executable(lexy_output_test tools/lexy_output_test.c)
target_link_libraries(lexy_output_test PRIVATE lexy_engine)
add_test(NAME voices_reach_their_outputs COMMAND lexy_output_test)

add_test(NAME engine_renders_audio
    COMMAND lexy_render ${CMAKE_CURRENT_BINARY_DIR}/smoke.wav)
