cmake_minimum_required(VERSION 3.22)

project(CONTORT VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.6
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# ---------------------------------------------------------------------------
# DSP core: no GUI, no AudioProcessor. Unit-testable headless.
# ---------------------------------------------------------------------------
add_library(CONTORT_DSP STATIC
    Source/Core/Params.cpp
    Source/Core/Chaos.cpp
    Source/DSP/Drive.cpp
    Source/DSP/Engine.cpp
)

target_include_directories(CONTORT_DSP PUBLIC Source)
target_compile_definitions(CONTORT_DSP PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(CONTORT_DSP
    PUBLIC
        juce::juce_audio_basics
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

# ---------------------------------------------------------------------------
# Plugin
# ---------------------------------------------------------------------------
juce_add_plugin(CONTORT
    COMPANY_NAME "ACNA Audio"
    BUNDLE_ID "audio.acna.contort"
    PLUGIN_MANUFACTURER_CODE Acna
    PLUGIN_CODE AcCo
    FORMATS VST3 Standalone
    PRODUCT_NAME "ACNA CONTORT"
    PLUGIN_CATEGORY "Fx"
    VST3_CATEGORIES "Fx"
    DESCRIPTION "Chaos-driven multiband distortion processor"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Assets/acna-icon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Assets/acna-icon.png"
    )

target_sources(CONTORT PRIVATE
    Source/Plugin/PluginProcessor.cpp
    Source/Plugin/PluginEditor.cpp
    Source/Core/PresetManager.cpp
    Source/UI/Theme.cpp
    Source/UI/Widgets.cpp
    Source/UI/TopBar.cpp
    Source/UI/BandStrip.cpp
    Source/UI/ScopeView.cpp
    Source/UI/ChaosView.cpp
    Source/UI/TransientView.cpp
    Source/UI/SpectrumView.cpp
    Source/UI/PresetBrowser.cpp
)
target_include_directories(CONTORT PRIVATE Source)
target_compile_definitions(CONTORT PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
)
target_link_libraries(CONTORT
    PRIVATE
        CONTORT_DSP
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

juce_generate_juce_header(CONTORT)

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
add_executable(CONTORT_TESTS Tests/TestMain.cpp)
target_include_directories(CONTORT_TESTS PRIVATE Source)
target_link_libraries(CONTORT_TESTS PRIVATE CONTORT_DSP juce::juce_dsp juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Processor integration test: buses, parameters, automation, state round-trip.
# ---------------------------------------------------------------------------
juce_add_console_app(CONTORT_PROCESSOR_TEST PRODUCT_NAME "CONTORT Processor Test")

target_sources(CONTORT_PROCESSOR_TEST PRIVATE
    Tests/ProcessorTest.cpp
    Source/Plugin/PluginProcessor.cpp
    Source/Plugin/PluginEditor.cpp
    Source/Core/PresetManager.cpp
    Source/UI/Theme.cpp
    Source/UI/Widgets.cpp
    Source/UI/TopBar.cpp
    Source/UI/BandStrip.cpp
    Source/UI/ScopeView.cpp
    Source/UI/ChaosView.cpp
    Source/UI/TransientView.cpp
    Source/UI/SpectrumView.cpp
    Source/UI/PresetBrowser.cpp
)

target_include_directories(CONTORT_PROCESSOR_TEST PRIVATE Source)
target_compile_definitions(CONTORT_PROCESSOR_TEST PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1)
target_link_libraries(CONTORT_PROCESSOR_TEST PRIVATE
    CONTORT_DSP
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_extra
    juce::juce_dsp)

# ---------------------------------------------------------------------------
# CTest registration (ACNA release convention)
# ---------------------------------------------------------------------------
enable_testing()
add_test(NAME contort_dsp COMMAND CONTORT_TESTS)
add_test(NAME contort_processor COMMAND CONTORT_PROCESSOR_TEST)

# ---------------------------------------------------------------------------
# Off-screen UI preview: renders theme and layout shots into docs/images.
# ---------------------------------------------------------------------------
juce_add_console_app(CONTORT_UI_PREVIEW PRODUCT_NAME "CONTORT UI Preview")

target_sources(CONTORT_UI_PREVIEW PRIVATE
    Tests/UIPreview.cpp
    Source/Plugin/PluginProcessor.cpp
    Source/Plugin/PluginEditor.cpp
    Source/Core/PresetManager.cpp
    Source/UI/Theme.cpp
    Source/UI/Widgets.cpp
    Source/UI/TopBar.cpp
    Source/UI/BandStrip.cpp
    Source/UI/ScopeView.cpp
    Source/UI/ChaosView.cpp
    Source/UI/TransientView.cpp
    Source/UI/SpectrumView.cpp
    Source/UI/PresetBrowser.cpp
)

target_include_directories(CONTORT_UI_PREVIEW PRIVATE Source)
target_compile_definitions(CONTORT_UI_PREVIEW PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1
    JUCE_MODAL_LOOPS_PERMITTED=1)
target_link_libraries(CONTORT_UI_PREVIEW PRIVATE
    CONTORT_DSP
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_extra
    juce::juce_dsp)
