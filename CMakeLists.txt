# VOXYMY - Professional Vocal Processing Suite (YMY Audio Engineering)
cmake_minimum_required(VERSION 3.22)

project(VOXYMY VERSION 0.0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set_property(GLOBAL PROPERTY USE_FOLDERS YES)

# Link the MSVC runtime statically so the plugin needs no VC++ redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

option(VOXYMY_BUILD_TESTS "Build the Catch2 unit tests" ON)
option(VOXYMY_COPY_AFTER_BUILD
       "Copy the VST3 to the system VST3 folder after building (needs admin rights on Windows)" OFF)
set(VOXYMY_JUCE_TAG "8.0.12" CACHE STRING "Pinned JUCE release tag")
set(VOXYMY_JUCE_DIR "" CACHE PATH "Use an existing JUCE checkout instead of downloading it")

include(FetchContent)

# ---------------------------------------------------------------- JUCE (pinned)
if(VOXYMY_JUCE_DIR)
    add_subdirectory("${VOXYMY_JUCE_DIR}" JUCE)
else()
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        ${VOXYMY_JUCE_TAG}
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable(JUCE)
endif()

# ------------------------------------------------------------------ Plugin target
juce_add_plugin(VOXYMY
    COMPANY_NAME               "YMY Audio Engineering"
    BUNDLE_ID                  com.ymyaudioengineering.voxymy
    PLUGIN_MANUFACTURER_CODE   Ymya
    PLUGIN_CODE                Vxmy
    FORMATS                    VST3
    PRODUCT_NAME               "VOXYMY"
    IS_SYNTH                   FALSE
    NEEDS_MIDI_INPUT           FALSE
    NEEDS_MIDI_OUTPUT          FALSE
    IS_MIDI_EFFECT             FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD    ${VOXYMY_COPY_AFTER_BUILD}
    VST3_CATEGORIES            Fx)

# ----------------------------------------------- Shared code (plugin + unit tests)
# An INTERFACE library: its sources are compiled into every consumer, so the
# unit-test executable exercises exactly the code that ships in the plugin.
add_library(VoxymyCore INTERFACE)

file(GLOB_RECURSE VOXYMY_SOURCES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.cpp")
list(FILTER VOXYMY_SOURCES EXCLUDE REGEX "PluginEntry\\.cpp$")

target_sources(VoxymyCore INTERFACE ${VOXYMY_SOURCES})
target_include_directories(VoxymyCore INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/Source")
target_compile_definitions(VoxymyCore INTERFACE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    VOXYMY_VERSION_STRING="${PROJECT_VERSION}")
target_link_libraries(VoxymyCore INTERFACE
    juce::juce_audio_processors
    juce::juce_dsp
    juce::juce_gui_basics
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
if(NOT MSVC)
    target_compile_options(VoxymyCore INTERFACE -fno-strict-aliasing)
endif()

target_sources(VOXYMY PRIVATE Source/PluginProcessor/PluginEntry.cpp)
target_link_libraries(VOXYMY PRIVATE VoxymyCore)
# Plugins must never run modal loops inside the host (tests need them for the GUI smoke test).
target_compile_definitions(VOXYMY PRIVATE JUCE_MODAL_LOOPS_PERMITTED=0)

# ------------------------------------------------------------------------ Tests
if(VOXYMY_BUILD_TESTS)
    enable_testing()
    FetchContent_Declare(Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG        v3.7.1
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable(Catch2)
    list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
    include(Catch)

    file(GLOB_RECURSE VOXYMY_TEST_SOURCES CONFIGURE_DEPENDS
         "${CMAKE_CURRENT_SOURCE_DIR}/Tests/*.cpp")
    add_executable(VoxymyTests ${VOXYMY_TEST_SOURCES})
    target_include_directories(VoxymyTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Tests")
    target_compile_definitions(VoxymyTests PRIVATE
        VOXYMY_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/Tests/data")
    # Test-only flags, linked after VoxymyCore so they come later on the command line.
    add_library(VoxymyTestFlags INTERFACE)
    target_compile_definitions(VoxymyTestFlags INTERFACE JUCE_MODAL_LOOPS_PERMITTED=1)
    if(NOT MSVC)
        target_compile_options(VoxymyTestFlags INTERFACE -Wno-float-equal) # tests compare exact values on purpose
    endif()
    target_link_libraries(VoxymyTests PRIVATE VoxymyCore Catch2::Catch2 VoxymyTestFlags)
    catch_discover_tests(VoxymyTests DISCOVERY_MODE PRE_TEST)
endif()
