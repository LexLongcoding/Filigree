cmake_minimum_required(VERSION 3.22)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" FG_VERSION LIMIT_COUNT 1)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
project(Filigree VERSION ${FG_VERSION} LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.9 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(Filigree
    COMPANY_NAME "LexLongcoding" BUNDLE_ID com.lexlongcoding.filigree
    PLUGIN_MANUFACTURER_CODE LexL PLUGIN_CODE Filg
    FORMATS VST3 Standalone PRODUCT_NAME "Filigree"
    DESCRIPTION "Three-band cascading filter delay"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Fx Delay
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Resources/icon.png")

set(FG_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/ui/Ornament.cpp)
juce_add_binary_data(FiligreeData SOURCES
    Resources/Fonts/CinzelDecorative-Bold.ttf Resources/Fonts/Marcellus-Regular.ttf)
set_target_properties(FiligreeData PROPERTIES POSITION_INDEPENDENT_CODE ON)

function(fg_setup target)
    target_sources(${target} PRIVATE ${FG_SOURCES})
    target_compile_definitions(${target} PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0
        FG_VERSION_STRING="${FG_VERSION}")
    if(MSVC)
        target_compile_options(${target} PRIVATE /bigobj /utf-8 /fp:fast /EHsc)
    else()
        target_compile_options(${target} PRIVATE $<$<CONFIG:Release>:-O3 -ffast-math -fno-finite-math-only>)
    endif()
    target_link_libraries(${target} PRIVATE FiligreeData juce::juce_audio_utils juce::juce_audio_processors juce::juce_gui_basics
        PUBLIC juce::juce_recommended_config_flags)
    if(MSVC)   # GCC 11 crashes in link-time optimization here, and the engine is a single unit anyway
        target_link_libraries(${target} PUBLIC juce::juce_recommended_lto_flags)
    endif()
endfunction()
fg_setup(Filigree)

option(FG_BUILD_TESTS "Build the test and screenshot tool" OFF)
if(FG_BUILD_TESTS)
    add_executable(FiligreeEngineTest Tests/EngineTest.cpp)   # the sound engine alone
    if(NOT MSVC)
        target_compile_options(FiligreeEngineTest PRIVATE -O3 -ffast-math -fno-finite-math-only)
    endif()
    juce_add_console_app(FiligreeTests PRODUCT_NAME "FiligreeTests")
    target_sources(FiligreeTests PRIVATE Tests/TestMain.cpp)
    fg_setup(FiligreeTests)
    target_compile_definitions(FiligreeTests PRIVATE JUCE_STANDALONE_APPLICATION=1 JucePlugin_Build_Standalone=0)

    # loads the finished VST3 like a DAW does, then closes it
    juce_add_console_app(FiligreeHostTest PRODUCT_NAME "FiligreeHostTest")
    target_sources(FiligreeHostTest PRIVATE Tests/HostTest.cpp)
    target_compile_features(FiligreeHostTest PRIVATE cxx_std_17)
    target_compile_definitions(FiligreeHostTest PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(FiligreeHostTest PRIVATE juce::juce_audio_processors juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
endif()
