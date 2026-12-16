cmake_minimum_required(VERSION 3.22)
project(GlizzarineTransmitter2 VERSION 2.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

option(GZT_TESTS "Build the test tools" OFF)

# the build date is shown in the plugin, so you can always tell versions apart
string(TIMESTAMP GZT_DATE "%Y-%m-%d" UTC)
add_compile_definitions(GZT_BUILD_DATE="${GZT_DATE}")

# Version 2 has its own name and code (Gzt2): it installs next to version 1 and never replaces it.
# Audio effect that also takes MIDI: the voice comes in as audio, the KeyLab as MIDI.
juce_add_plugin(GlizzarineTransmitter2
    COMPANY_NAME                "NebulaAudio"
    PLUGIN_MANUFACTURER_CODE    Nbla
    PLUGIN_CODE                 Gzt2
    FORMATS                     VST3 Standalone
    PRODUCT_NAME                "Glizzarine Transmitter 2"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    MICROPHONE_PERMISSION_ENABLED TRUE
    VST3_CATEGORIES             Fx)

target_sources(GlizzarineTransmitter2 PRIVATE
    PluginProcessor.cpp
    PluginEditor.cpp)

target_compile_definitions(GlizzarineTransmitter2 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(GlizzarineTransmitter2
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Test tool (-DGZT_TESTS=ON): renders every preset and checks clicks, peaks, loudness and many keys.
if(GZT_TESTS)
    add_library(gzt_testlib STATIC PluginProcessor.cpp PluginEditor.cpp)
    target_include_directories(gzt_testlib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_definitions(gzt_testlib PUBLIC
        JUCE_STANDALONE_APPLICATION=1
        JUCE_USE_CURL=0
        JUCE_WEB_BROWSER=0
        JUCE_USE_MP3AUDIOFORMAT=1
        JUCE_MODAL_LOOPS_PERMITTED=1
        JucePlugin_Name="Glizzarine Transmitter 2"
        JucePlugin_Build_VST3=0
        JucePlugin_Build_Standalone=0)
    target_link_libraries(gzt_testlib PUBLIC juce::juce_audio_utils juce::juce_recommended_config_flags)

    add_executable(qa qa.cpp)
    target_link_libraries(qa PRIVATE gzt_testlib)
    
    # linking, ending and repeatability, without JUCE
    add_executable(engine_test engine_test.cpp)
    set_target_properties(qa engine_test PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests)
endif()
