FetchContent_Declare(juce
    URL https://github.com/juce-framework/JUCE/archive/2cdfca8feb300fb424002ba2c2751569e5bacb64.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(juce)
if(WIN32)
    include(cmake/WASAPIEndpoint.cmake)
endif()
configure_file("${juce_SOURCE_DIR}/LICENSE.md" "${CMAKE_BINARY_DIR}/JUCE.md" COPYONLY)
configure_file("${juce_SOURCE_DIR}/modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt"
               "${CMAKE_BINARY_DIR}/Steinberg.txt" COPYONLY)

juce_add_gui_app(XandMe PRODUCT_NAME "XandMe Equalizer" COMPANY_NAME "XandMe"
    BUNDLE_ID "id.xandme.equalizer" VERSION "${PROJECT_VERSION}")
target_sources(XandMe PRIVATE src/Main.cpp src/Windows.cpp src/DirectMicWin.cpp assets/app.rc)
target_include_directories(XandMe PRIVATE assets)
file(WRITE "${CMAKE_BINARY_DIR}/xm-version.txt" "${PROJECT_VERSION}")
target_compile_definitions(XandMe PRIVATE XM_VERSION="${PROJECT_VERSION}" JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0
    JUCE_PLUGINHOST_VST=0 JUCE_PLUGINHOST_VST3=1 JUCE_WASAPI=1
    NOMINMAX=1)
target_link_libraries(XandMe PRIVATE rnnoise speexdsp juce::juce_audio_devices
    juce::juce_audio_processors juce::juce_dsp juce::juce_gui_extra psapi)
option(XM_FIXTURES "Build two external test-only VST3s from the pinned JUCE example sources" OFF)
if(XM_FIXTURES)
    set_property(DIRECTORY PROPERTY JUCE_COMPANY_WEBSITE "https://juce.com")
    foreach(name GainPlugin NoiseGatePlugin)
        juce_add_pip("${juce_SOURCE_DIR}/examples/Plugins/${name}Demo.h")
        target_compile_definitions(${name} PUBLIC JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    endforeach()
endif()
