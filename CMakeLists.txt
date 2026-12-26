cmake_minimum_required(VERSION 3.22)
project(ReverbLuna VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                          GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(ReverbLuna
    PRODUCT_NAME "Reverb Luna"
    COMPANY_NAME "Joseph Tineo"
    PLUGIN_MANUFACTURER_CODE Jtin
    PLUGIN_CODE Rlun
    FORMATS VST3
    VST3_CATEGORIES Fx Reverb
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(ReverbLuna PRIVATE
    Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/PresetManager.cpp
    Source/ReverbEngine.cpp Source/ReverbAlgorithms.cpp)
target_compile_definitions(ReverbLuna PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ReverbLuna
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags juce::juce_recommended_lto_flags)

add_executable(engine_test tests/engine_test.cpp Source/ReverbEngine.cpp Source/ReverbAlgorithms.cpp)
enable_testing()
add_test(NAME engine COMMAND engine_test)
