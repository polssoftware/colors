cmake_minimum_required(VERSION 3.22)
project(Colors VERSION 1.0.0 LANGUAGES C CXX)
set(JUCE_DIR "" CACHE PATH "Path to a JUCE 8.0.12 checkout")
if(JUCE_DIR)
    add_subdirectory("${JUCE_DIR}" juce)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.12 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(Colors COMPANY_NAME "polS Software"
    BUNDLE_ID com.polssoftware.colors
    PLUGIN_MANUFACTURER_CODE PolS PLUGIN_CODE Clrs
    PRODUCT_NAME Colors FORMATS VST3 VST3_CATEGORIES Fx
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(Colors PRIVATE Plugin.cpp Dsp.h)
target_compile_features(Colors PRIVATE cxx_std_17)
target_compile_definitions(Colors PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Colors PRIVATE juce::juce_audio_processors juce::juce_gui_basics juce::juce_recommended_config_flags)


option(COLORS_BUILD_TESTS "Build the Colors smoke tests" OFF)
if(COLORS_BUILD_TESTS)
    enable_testing()
    add_executable(Colors_Smoke SmokeTest.cpp)
    target_compile_features(Colors_Smoke PRIVATE cxx_std_17)
    target_include_directories(Colors_Smoke PRIVATE $<TARGET_PROPERTY:Colors,INCLUDE_DIRECTORIES>)
    target_compile_definitions(Colors_Smoke PRIVATE $<TARGET_PROPERTY:Colors,COMPILE_DEFINITIONS>)
    target_link_libraries(Colors_Smoke PRIVATE Colors)
    add_test(NAME Colors_Smoke COMMAND Colors_Smoke)
endif()

