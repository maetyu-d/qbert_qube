cmake_minimum_required(VERSION 3.22)

project(QBertQubesLevel VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory("/Users/user/Documents/Fabric/JUCE" JUCE)

juce_add_gui_app(QBertQubesLevel
    PRODUCT_NAME "Q*bert Qubes Level")

juce_generate_juce_header(QBertQubesLevel)

target_sources(QBertQubesLevel
    PRIVATE
        Source/Main.cpp
        Source/MainComponent.cpp
        Source/MainComponent.h)

target_compile_definitions(QBertQubesLevel
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0)

target_link_libraries(QBertQubesLevel
    PRIVATE
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
