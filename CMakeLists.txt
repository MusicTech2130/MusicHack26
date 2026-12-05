cmake_minimum_required(VERSION 3.22)
project(MusicHack26 VERSION 0.1.0 LANGUAGES C CXX)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.12
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(MusicHack26
    COMPANY_NAME MusicTech2130
    BUNDLE_ID com.musictech2130.musichack26
    PLUGIN_MANUFACTURER_CODE Mtch
    PLUGIN_CODE Mh26
    PRODUCT_NAME MusicHack26
    FORMATS Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
)

juce_add_binary_data(MusicHack26Assets
    HEADER_NAME MusicHack26Assets.h
    NAMESPACE MusicHack26Assets
    SOURCES
        assets/fonts/Inter_18pt-Regular.ttf
        assets/fonts/Inter_18pt-Medium.ttf
        assets/fonts/Inter_18pt-SemiBold.ttf
        assets/flute.jpg
)

set_source_files_properties(assets/fonts/Inter-OFL.txt PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
target_sources(MusicHack26_Standalone PRIVATE assets/fonts/Inter-OFL.txt)

juce_generate_juce_header(MusicHack26)
target_sources(MusicHack26 PRIVATE PluginEditor.cpp PluginProcessor.cpp)
target_compile_features(MusicHack26 PRIVATE cxx_std_17)
target_compile_definitions(MusicHack26 PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(MusicHack26 PRIVATE juce::juce_audio_utils MusicHack26Assets)
