cmake_minimum_required(VERSION 3.22)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version" FORCE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary architectures" FORCE)
endif()

project(Spaceinator VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

find_program(CCACHE_PROGRAM ccache)
if(CCACHE_PROGRAM)
    set(CMAKE_C_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
    set(CMAKE_CXX_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
endif()

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.18-security
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

set(SPACE_SOURCES
    Source/Parameters.cpp
    Source/Presets.cpp
    Source/dsp/Engine.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/ui/LookAndFeel.cpp
)

set(SPACE_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND SPACE_FORMATS AU)
endif()

juce_add_plugin(Spaceinator
    COMPANY_NAME "Relyea"
    BUNDLE_ID com.relyea.spaceinator
    PLUGIN_MANUFACTURER_CODE Rely
    PLUGIN_CODE Spcn
    FORMATS ${SPACE_FORMATS}
    PRODUCT_NAME "Spaceinator"
    PLUGIN_NAME "Spaceinator"
    DESCRIPTION "Spaceinator frequency-specific sidechain ducking"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Dynamics
    AU_MAIN_TYPE kAudioUnitType_Effect
    HARDENED_RUNTIME_ENABLED TRUE
    MICROPHONE_PERMISSION_ENABLED FALSE
)

target_sources(Spaceinator PRIVATE ${SPACE_SOURCES})

target_compile_definitions(Spaceinator
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
)

target_link_libraries(Spaceinator
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

juce_generate_juce_header(Spaceinator)

enable_testing()

function(space_console_defs target)
    target_compile_definitions(${target}
        PRIVATE
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
            JUCE_MODAL_LOOPS_PERMITTED=1
            JUCE_DISPLAY_SPLASH_SCREEN=0
            JUCE_REPORT_APP_USAGE=0
            SPACE_TESTS=1
            JucePlugin_Name="Spaceinator"
            JucePlugin_Desc="Spaceinator"
            JucePlugin_Manufacturer="Relyea"
            JucePlugin_ManufacturerWebsite=""
            JucePlugin_ManufacturerEmail=""
            JucePlugin_ManufacturerCode=0x52656c79
            JucePlugin_PluginCode=0x5370636e
            JucePlugin_IsSynth=0
            JucePlugin_WantsMidiInput=0
            JucePlugin_ProducesMidiOutput=0
            JucePlugin_IsMidiEffect=0
            JucePlugin_EditorRequiresKeyboardFocus=0
            JucePlugin_Version=1.0.0
            JucePlugin_VersionCode=0x10000
            JucePlugin_VersionString="1.0.0"
            JucePlugin_VSTUniqueID=JucePlugin_PluginCode
            JucePlugin_VSTCategory=kPlugCategEffect
            JucePlugin_Vst3Category="Fx|Dynamics"
            JucePlugin_AUMainType="'aufx'"
            JucePlugin_AUSubType=JucePlugin_PluginCode
            JucePlugin_AUExportPrefix=SpaceinatorAU
            JucePlugin_AUExportPrefixQuoted="SpaceinatorAU"
            JucePlugin_CFBundleIdentifier=com.relyea.spaceinator
            JucePlugin_AAXIdentifier=com.relyea.spaceinator
            JucePlugin_AAXManufacturerCode=JucePlugin_ManufacturerCode
            JucePlugin_AAXProductId=JucePlugin_PluginCode
            JucePlugin_AAXCategory=2
            JucePlugin_AAXDisableBypass=0
            JucePlugin_AAXDisableMultiMono=0
            JucePlugin_IAAType=0x61757278
            JucePlugin_IAASubType=JucePlugin_PluginCode
            JucePlugin_IAAName="Relyea: Spaceinator"
            JucePlugin_VSTNumMidiInputs=16
            JucePlugin_VSTNumMidiOutputs=16
            JucePlugin_Enable_ARA=0
            JucePlugin_LV2URI="urn:relyea:spaceinator"
    )
endfunction()

juce_add_console_app(SpaceinatorTests PRODUCT_NAME "Spaceinator Tests")
juce_generate_juce_header(SpaceinatorTests)
target_sources(SpaceinatorTests PRIVATE Tests/PluginTests.cpp ${SPACE_SOURCES})
space_console_defs(SpaceinatorTests)
target_link_libraries(SpaceinatorTests
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)
add_test(NAME SpaceinatorTests COMMAND SpaceinatorTests)
set_tests_properties(SpaceinatorTests PROPERTIES
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)

juce_add_console_app(SpaceinatorRender PRODUCT_NAME "Spaceinator Render")
juce_generate_juce_header(SpaceinatorRender)
target_sources(SpaceinatorRender PRIVATE Tools/RenderDemos.cpp ${SPACE_SOURCES})
space_console_defs(SpaceinatorRender)
target_link_libraries(SpaceinatorRender
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)
