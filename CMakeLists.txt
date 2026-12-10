cmake_minimum_required(VERSION 3.22)

# Runtime estático no Windows: o plugin corre sem instalar o Visual C++ Redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>" CACHE STRING "" FORCE)

project(GainZero VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    ON
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(GainZero
    COMPANY_NAME            "Nizzorhouxxy"
    PLUGIN_MANUFACTURER_CODE Nzzr
    PLUGIN_CODE             Gnz0
    FORMATS                 VST3
    PRODUCT_NAME            "GainZero"
    VST3_CATEGORIES         Fx Analyzer
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(GainZero PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(GainZero PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    # Desenho por software: mais previsível e leve em PCs com gráficos integrados
    JUCE_DIRECT2D=0)

if (MSVC)
    target_compile_options(GainZero PRIVATE /utf-8)
endif()

target_link_libraries(GainZero
    PRIVATE
        juce::juce_audio_processors
        juce::juce_gui_basics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
