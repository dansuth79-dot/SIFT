cmake_minimum_required(VERSION 3.22)
project(SIFT VERSION 1.0.1)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.15
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(SIFT
    COMPANY_NAME "Switchkicker"
    VERSION ${PROJECT_VERSION}
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Resources/icon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Resources/icon.png"
    PRODUCT_NAME "SIFT"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    PLUGIN_MANUFACTURER_CODE Swkk
    PLUGIN_CODE Sift
    FORMATS VST3 Standalone
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(SIFT PRIVATE
    Source/FreesoundClient.cpp
    Source/StudioControls.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

# Windows/macOS use the OS's own HTTP stack; Linux (test builds) needs curl.
if(UNIX AND NOT APPLE)
    set(SIFT_CURL 1)
else()
    set(SIFT_CURL 0)
endif()

target_compile_definitions(SIFT PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=${SIFT_CURL}
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(SIFT
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_cryptography
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(UNIX AND NOT APPLE)
    target_link_libraries(SIFT PRIVATE curl)
endif()
