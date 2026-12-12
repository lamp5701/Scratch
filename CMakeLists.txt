cmake_minimum_required(VERSION 3.22)

project(Scratch VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(DEFINED JUCE_PATH AND EXISTS "${JUCE_PATH}/CMakeLists.txt")
    add_subdirectory("${JUCE_PATH}" "${CMAKE_BINARY_DIR}/JUCE")
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(Scratch
    COMPANY_NAME "M32 Producciones"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE M32P
    PLUGIN_CODE Scrt
    FORMATS VST3 Standalone
    PRODUCT_NAME "Scratch"
)

# Soporta tanto estructura con carpetas (Resources/, Source/) como archivos sueltos en la raiz
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Resources/bg_plate.png")
    set(SCRATCH_BG_PLATE "Resources/bg_plate.png")
else()
    set(SCRATCH_BG_PLATE "bg_plate.png")
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Source/PluginProcessor.cpp")
    set(SCRATCH_SRC_PROC "Source/PluginProcessor.cpp")
    set(SCRATCH_SRC_EDIT "Source/PluginEditor.cpp")
else()
    set(SCRATCH_SRC_PROC "PluginProcessor.cpp")
    set(SCRATCH_SRC_EDIT "PluginEditor.cpp")
endif()

juce_add_binary_data(ScratchAssets
    SOURCES
        ${SCRATCH_BG_PLATE}
)

target_sources(Scratch
    PRIVATE
        ${SCRATCH_SRC_PROC}
        ${SCRATCH_SRC_EDIT}
)

target_compile_definitions(Scratch
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(Scratch
    PRIVATE
        ScratchAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
