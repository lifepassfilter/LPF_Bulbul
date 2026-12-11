cmake_minimum_required(VERSION 3.22)
project(LPF_Bulbul VERSION 0.3.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")

# JUCE: either point JUCE_DIR at a local checkout, or let CMake download it.
if(DEFINED JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(BULBUL_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND BULBUL_FORMATS AU)
endif()

juce_add_binary_data(BulbulAssets SOURCES
    fonts/AtkinsonHyperlegible-Regular.ttf
    fonts/AtkinsonHyperlegible-Bold.ttf
    fonts/OpenDyslexic-Regular.otf
    fonts/OpenDyslexic-Bold.otf
    fonts/Rajdhani-Bold.ttf)

juce_add_plugin(LPF_Bulbul
    COMPANY_NAME "Life Pass Filter"
    COMPANY_WEBSITE "https://lifepassfilter.com"
    BUNDLE_ID "com.lifepassfilter.bulbul"
    PLUGIN_MANUFACTURER_CODE Lpfx
    PLUGIN_CODE Bbl1
    PRODUCT_NAME "Bulbul"
    FORMATS ${BULBUL_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth Generator)

target_sources(LPF_Bulbul PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Spatial.cpp)
target_include_directories(LPF_Bulbul PRIVATE Source)
target_compile_definitions(LPF_Bulbul PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(LPF_Bulbul
    PRIVATE BulbulAssets juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)

# Offline render test (no GUI): formats, factory sounds, determinism, extremes. "--demos <dir>" renders WAV demos.
option(BULBUL_BUILD_TESTS "Build offline render test" OFF)
if(BULBUL_BUILD_TESTS)
    juce_add_console_app(BulbulRenderTest PRODUCT_NAME "BulbulRenderTest")
    target_sources(BulbulRenderTest PRIVATE Tests/RenderTest.cpp Source/PluginProcessor.cpp Source/Spatial.cpp)
    target_include_directories(BulbulRenderTest PRIVATE Source)
    target_compile_definitions(BulbulRenderTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 BULBUL_NO_EDITOR=1
        JucePlugin_Name="Bulbul" JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(BulbulRenderTest PRIVATE juce::juce_audio_processors juce::juce_audio_formats juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
    enable_testing()
    add_test(NAME render_formats_and_determinism COMMAND BulbulRenderTest WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
endif()

# Editor snapshots (developer tool): renders every page to PNG.
option(BULBUL_BUILD_SNAPSHOT "Build the editor snapshot tool" OFF)
if(BULBUL_BUILD_SNAPSHOT)
    juce_add_console_app(BulbulSnapshot PRODUCT_NAME "BulbulSnapshot")
    target_sources(BulbulSnapshot PRIVATE Tests/Snapshot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Spatial.cpp)
    target_include_directories(BulbulSnapshot PRIVATE Source)
    target_compile_definitions(BulbulSnapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1
        JucePlugin_Name="Bulbul")
    target_link_libraries(BulbulSnapshot PRIVATE BulbulAssets juce::juce_audio_utils juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags)
endif()
