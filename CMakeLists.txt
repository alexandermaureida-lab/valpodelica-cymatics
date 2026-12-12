cmake_minimum_required(VERSION 3.22)
project(ValpodelicaCymatics VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(CYMATICS_BUILD_TESTS "Compilar el arnés de render (WAV + captura de UI)" OFF)

# JUCE: usa una copia local con -DJUCE_DIR=/ruta/JUCE, o se descarga sola.
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_binary_data(CymaticsAssets SOURCES Resources/valpodelica_logo.png)

set(CYMATICS_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND CYMATICS_FORMATS AU)
endif()

juce_add_plugin(Cymatics
    COMPANY_NAME "Valpodelica Music"
    PRODUCT_NAME "Valpodelica Cymatics"
    PLUGIN_MANUFACTURER_CODE Vlpd
    PLUGIN_CODE Cymt
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    FORMATS ${CYMATICS_FORMATS})

target_sources(Cymatics PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(Cymatics PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Cymatics
    PRIVATE
        CymaticsAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(CYMATICS_BUILD_TESTS)
    juce_add_console_app(CymaticsRender PRODUCT_NAME "CymaticsRender")
    target_sources(CymaticsRender PRIVATE
        Tests/RenderTest.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)
    target_compile_definitions(CymaticsRender PRIVATE
        JUCE_MODAL_LOOPS_PERMITTED=1
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0)
    target_link_libraries(CymaticsRender PRIVATE
        CymaticsAssets
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_audio_formats
        juce::juce_recommended_config_flags)
endif()
