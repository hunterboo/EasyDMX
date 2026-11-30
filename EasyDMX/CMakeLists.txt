cmake_minimum_required(VERSION 3.22)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE est téléchargé automatiquement depuis GitHub au premier "Configurer"
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(EasyDMX
    COMPANY_NAME                "EasyDMX"
    PLUGIN_MANUFACTURER_CODE    Edmx
    PLUGIN_CODE                 Edm1
    FORMATS                     VST3 Standalone
    PRODUCT_NAME                "EasyDMX"
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Instrument Tools)

target_sources(EasyDMX PRIVATE
    Source/PluginProcessor.cpp
    Source/Langue.cpp
    Source/PluginEditor.cpp
    Source/EnttecOpenDmx.cpp
    Source/Moteur.cpp
    Source/Model/Profil.cpp
    Source/Model/Show.cpp
    Source/UI/OngletPatch.cpp
    Source/UI/OngletFaders.cpp
    Source/UI/OngletPresets.cpp
    Source/UI/OngletReglages.cpp
    Source/UI/FenetreTypologie.cpp
    Source/UI/FenetreMedia.cpp)

target_compile_definitions(EasyDMX PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

if (MSVC)
    target_compile_options(EasyDMX PRIVATE /utf-8)
endif()

target_link_libraries(EasyDMX
    PRIVATE
        juce::juce_audio_utils
        juce::juce_gui_extra
        juce::juce_osc
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# EasyDMX Projection : application compagnon qui affiche images et vidéos
juce_add_gui_app(EasyDMXProjection
    COMPANY_NAME     "EasyDMX"
    PRODUCT_NAME     "EasyDMX Projection")

target_sources(EasyDMXProjection PRIVATE
    Source/Projection/Main.cpp
    Source/Langue.cpp)

target_compile_definitions(EasyDMXProjection PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:EasyDMXProjection,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:EasyDMXProjection,JUCE_VERSION>")

if (MSVC)
    target_compile_options(EasyDMXProjection PRIVATE /utf-8)
endif()

target_link_libraries(EasyDMXProjection
    PRIVATE
        juce::juce_gui_extra
        juce::juce_osc
        juce::juce_video
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
