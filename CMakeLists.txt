# Mandatory line, sets the minimum version of CMake that should be used with this repository.
# 3.22 is the minimum CMake version required by JUCE.
# 3.25 is required for the MSVC_DEBUG_INFORMATION_FORMAT feature to work.
# To verify your version run
# $ cmake --version
cmake_minimum_required(VERSION 3.25 FATAL_ERROR)

# Enable setting CMAKE_MSVC_DEBUG_INFORMATION_FORMAT
set(CMAKE_POLICY_DEFAULT_CMP0141        NEW      CACHE STRING "" FORCE)

# Sets the minimum deployment target
# macOS 10.15 is the minimum required by JUCE
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "" FORCE)
# Builds a binary that works on Apple Silicon (arm64) and Intel-based Macs
set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "" FORCE)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)
set(CMAKE_XCODE_GENERATE_SCHEME ON)

# Sets a few variables, like PROJECT_NAME.
project(Lyrescribe VERSION 0.1.0)


# Set the C++ standard only if this project is standalone;
# otherwise, let clients decide.
if(PROJECT_IS_TOP_LEVEL)
  if (NOT CMAKE_CXX_STANDARD)
    # Always use the newest C++ standard on green-field projects if possible.
    set(CMAKE_CXX_STANDARD 23)
  endif()

  # Links to C++ runtime statically
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  # Embeds debug information
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>" CACHE STRING "" FORCE)
endif()

# I like to download the dependencies to the same folder as the project.
# If you want to install them system-wide, set CPM_SOURCE_CACHE with a path to the dependencies
# either as an environment variable or pass it with -DCPM_SOURCE_CACHE=<path> when invoking cmake.
set(LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR}/libs)

# Downloads CPM (CMake Package Manager)
set(CPM_DOWNLOAD_VERSION 0.42.1)
set(CPM_DOWNLOAD_LOCATION "${CMAKE_BINARY_DIR}/cmake/CPM_${CPM_DOWNLOAD_VERSION}.cmake")

if (NOT EXISTS ${CPM_DOWNLOAD_LOCATION})
  message(STATUS "Downloading CPM.cmake to ${CPM_DOWNLOAD_LOCATION}")
  file(DOWNLOAD
    https://github.com/cpm-cmake/CPM.cmake/releases/download/v${CPM_DOWNLOAD_VERSION}/CPM.cmake ${CPM_DOWNLOAD_LOCATION}
)
endif()

#CPM is an easy-to-use package manager nicely integrated with CMake.
include(${CPM_DOWNLOAD_LOCATION})

# This commands downloads AND configures JUCE. It sets up some variables, like JUCE_SOURCE_DIR.
CPMAddPackage(
  NAME
    JUCE
  GIT_TAG
    8.0.12 # specific version for reproducibility
  GITHUB_REPOSITORY
    juce-framework/JUCE
  SOURCE_DIR
    ${LIB_DIR}/juce
)


# Signalsmith Stretch (MIT): pitch-preserving time-stretch for the playback speed control.
# Header-only; pulls in Signalsmith Linear (FFTs) by itself.
CPMAddPackage(
  NAME signalsmith-stretch
  GIT_TAG 1.4.0
  GITHUB_REPOSITORY Signalsmith-Audio/signalsmith-stretch
  SOURCE_DIR ${LIB_DIR}/signalsmith-stretch
)

# ONNX Runtime (MIT) runs the Basic Pitch note-transcription model. It is NOT linked: the app
# loads it at runtime from Contents/Frameworks (see Audio/BasicPitch.cpp), so the universal
# build compiles everywhere and machines without a matching library fall back to DSP detection.
# Prebuilt binaries only exist for arm64 on macOS; other platforms can add theirs here.
option(LYRESCRIBE_BASIC_PITCH "Bundle ONNX Runtime for Basic Pitch note transcription" ON)
set(ORT_VERSION 1.32.0)
if (LYRESCRIBE_BASIC_PITCH AND APPLE)
  CPMAddPackage(
    NAME onnxruntime
    URL https://github.com/microsoft/onnxruntime/releases/download/v${ORT_VERSION}/onnxruntime-osx-arm64-${ORT_VERSION}.tgz
    DOWNLOAD_ONLY YES
    SOURCE_DIR ${LIB_DIR}/onnxruntime
  )
  set(ORT_INCLUDE_DIR ${onnxruntime_SOURCE_DIR}/include)
  set(ORT_DYLIB ${onnxruntime_SOURCE_DIR}/lib/libonnxruntime.${ORT_VERSION}.dylib)
endif()
# Without ORT_DYLIB, BasicPitch.cpp compiles to a stub that reports "unavailable".

#Including source files here
set(SourceFiles
  Lyrescribe/Source/App/Main.cpp
  Lyrescribe/Source/App/MainComponent.cpp
  Lyrescribe/Source/State/AppState.cpp
  Lyrescribe/Source/Audio/AudioEngine.cpp
  Lyrescribe/Source/Audio/WaveformPeaks.cpp
  Lyrescribe/Source/Audio/NoteAnalyzer.cpp
  Lyrescribe/Source/Audio/PreviewSynth.cpp
  Lyrescribe/Source/Audio/BasicPitch.cpp
  Lyrescribe/Source/Audio/TimeStretcher.cpp
  Lyrescribe/Source/Playback/AppController.cpp
  Lyrescribe/Source/UI/PlaybackControls.cpp
  Lyrescribe/Source/UI/WaveformDisplay.cpp
  Lyrescribe/Source/UI/WaveformOverview.cpp
  Lyrescribe/Source/UI/PianoKeyboard.cpp
  Lyrescribe/Source/UI/PianoPanel.cpp
  Lyrescribe/Source/UI/StaffView.cpp
  Lyrescribe/Source/UI/MenuComponent.cpp
  Lyrescribe/Source/Util/TimeFormat.cpp
  Lyrescribe/Source/Util/YouTubeImporter.cpp

  Lyrescribe/Include/Lyrescribe/App/MainComponent.h
  Lyrescribe/Include/Lyrescribe/App/TopBar.h
  Lyrescribe/Include/Lyrescribe/App/ThemeEditorComponent.h
  Lyrescribe/Include/Lyrescribe/App/ThemeEditorWindow.h

  Lyrescribe/Include/Lyrescribe/State/AppState.h
  Lyrescribe/Include/Lyrescribe/State/ThemeSettings.h
  Lyrescribe/Include/Lyrescribe/State/Project.h

  Lyrescribe/Include/Lyrescribe/Audio/AudioEngine.h
  Lyrescribe/Include/Lyrescribe/Audio/WaveformPeaks.h
  Lyrescribe/Include/Lyrescribe/Audio/NoteAnalyzer.h
  Lyrescribe/Include/Lyrescribe/Audio/PreviewSynth.h
  Lyrescribe/Include/Lyrescribe/Audio/PeakLimiter.h
  Lyrescribe/Include/Lyrescribe/Audio/BasicPitch.h
  Lyrescribe/Include/Lyrescribe/Audio/TimeStretcher.h

  Lyrescribe/Include/Lyrescribe/Playback/AppController.h

  Lyrescribe/Include/Lyrescribe/UI/PlaybackControls.h
  Lyrescribe/Include/Lyrescribe/UI/WaveformDisplay.h
  Lyrescribe/Include/Lyrescribe/UI/RulerComponent.h
  Lyrescribe/Include/Lyrescribe/UI/TimeAxis.h
  Lyrescribe/Include/Lyrescribe/UI/WaveformOverview.h
  Lyrescribe/Include/Lyrescribe/UI/WaveformRenderer.h
  Lyrescribe/Include/Lyrescribe/UI/MenuComponent.h
  Lyrescribe/Include/Lyrescribe/UI/PianoKeyboard.h
  Lyrescribe/Include/Lyrescribe/UI/PianoPanel.h
  Lyrescribe/Include/Lyrescribe/App/NoteDetectionWindow.h

  Lyrescribe/Include/Lyrescribe/Util/TimeFormat.h
  Lyrescribe/Include/Lyrescribe/Util/YouTubeImporter.h
  Lyrescribe/Include/Lyrescribe/App/YouTubeImportWindow.h

  Lyrescribe/Include/Lyrescribe/Debug/FocusDebugger.h

  #Mac haptics
  Lyrescribe/Include/Lyrescribe/Platform/Haptics.h

  #our own definitions for constants;
  Lyrescribe/Include/Lyrescribe/GLOBAL_CONSTANTS.h
  # TODO Potentially adding in the future

  #Source/LyrescribeApp.cpp
  #Source/LyrescribeApp.h
  #Source/TransportComponent.cpp
  #Source/TransportComponent.h

)



# Adds compiler warning utilities & other. May use in the future, not using now.
#include(cmake/CompilerWarnings.cmake)
#include(cmake/Util.cmake)


if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
  # Sets the Windows VST3 installation location to one
  # that doesn't require elevated permissions
  set_directory_properties(PROPERTIES JUCE_VST3_COPY_DIR "$ENV{LOCALAPPDATA}/Programs/Common/VST3")
endif()

# Adds a plugin target.
set(APP_NAME "Lyrescribe")

#for more info: https://github.com/juce-framework/JUCE/blob/master/docs/CMake%20API.md#juce_add_target
juce_add_gui_app(
  ${PROJECT_NAME}
  PRODUCT_NAME
    ${APP_NAME}
  VERSION
    0.0.0 # 0 forces AU hosts to always refresh
  COMPANY_NAME
    "LyreAudio"
  PLUGIN_MANUFACTURER_CODE
    Lsft #check for availability
  PLUGIN_CODE
    Ltcp #Lyre transcription
  FORMATS
    Standalone
    AU
    VST3
  IS_SYNTH
    FALSE
  NEEDS_MIDI_INPUT
    FALSE
  NEEDS_MIDI_OUTPUT
    FALSE
  VST3_AUTO_MANIFEST
    FALSE
  COPY_PLUGIN_AFTER_BUILD
    FALSE
)



#juce_add_module(lyrescribe_app ALIAS_NAMESPACE lyrescribe)

# Additional definitions required by all users of this module.
#target_compile_definitions(lyrescribe_app
#  INTERFACE
#    APP_NAME="${APP_NAME}"
#)

# Enables strict C++ warnings.
#target_compile_options(lyrescribe_app INTERFACE "${PROJECT_WARNINGS_CXX}")



# Zip the .vst3 bundle with the README.txt file
#get_target_property(VST3_BUNDLE_PATH ${APP_NAME}_VST3 JUCE_PLUGIN_ARTEFACT_FILE)
#cmake_path(GET VST3_BUNDLE_PATH PARENT_PATH VST3_BUNDLE_OUTPUT_DIR)
#add_custom_command(
#  TARGET ${APP_NAME}_VST3
#  POST_BUILD
#  WORKING_DIRECTORY ${VST3_BUNDLE_OUTPUT_DIR}
#)

# In Visual Studio this command provides a nice grouping of source files in "filters".
# You can add all files or just the ones in SourceFiles. (if you do: TREE ${CMAKE_CURRENT_SOURCE_DIR}/.. )
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${SourceFiles})

#Specifies the source files to use when building a target.
target_sources(${PROJECT_NAME}
  PRIVATE
    ${SourceFiles}
)

if (APPLE)
  target_sources(${PROJECT_NAME}
  PRIVATE
    Lyrescribe/Source/Platform/Haptics_mac.mm
  )
else()
  target_sources(${PROJECT_NAME}
  PRIVATE
    Lyrescribe/Source/Platform/Haptics_stub.cpp
  )
endif()

# Configures the JUCE sources included in the plugin target.
target_compile_definitions(${PROJECT_NAME}
  PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:${PROJECT_NAME},JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:${PROJECT_NAME},JUCE_VERSION>"
)


juce_add_binary_data(LyrescribeBinaryData
  HEADER_NAME
    "LyrescribeBinaryData.h"
  NAMESPACE
    Lyrescribe::BinaryData
  SOURCES
    graphics/playButton.svg
    graphics/playButtonLight.svg
    graphics/playButtonDark.svg
    graphics/pauseButton.svg
    graphics/pauseButtonLight.svg
    graphics/pauseButtonDark.svg
    graphics/stopButton.svg
    graphics/stopButtonLight.svg
    graphics/stopButtonDark.svg
    graphics/speakerOff.svg
    graphics/speakerOn.svg
    graphics/loopButton.svg
    models/basic-pitch/nmp.onnx
)
# Creates an alias for easier linking to the previous binary data target.
#otherwise it gets mapped to BinaryData
add_library(Lyrescribe::BinaryData ALIAS LyrescribeBinaryData)

#the juce modules we want to use
target_link_libraries(${PROJECT_NAME}
  PRIVATE
    Lyrescribe::BinaryData
  PUBLIC
    
    juce::juce_audio_basics
    juce::juce_audio_devices
    juce::juce_audio_formats
    juce::juce_audio_processors
    juce::juce_audio_processors_headless
    juce::juce_audio_utils
    juce::juce_core
    juce::juce_data_structures
    juce::juce_dsp
    juce::juce_events
    juce::juce_graphics
    juce::juce_gui_basics
    juce::juce_gui_extra

    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)



# IMPORTANT: Tell CMake where to look for headers
target_include_directories(${PROJECT_NAME}
    PRIVATE
        #${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/Lyrescribe/Include/Lyrescribe
)

# (Signalsmith Linear's CMake enables Apple's Accelerate FFTs by itself.)
target_link_libraries(${PROJECT_NAME} PRIVATE signalsmith-stretch)
# Third-party headers: don't hold them to JUCE's strict warning flags.
set_target_properties(signalsmith-stretch signalsmith-linear PROPERTIES SYSTEM TRUE)
# Signalsmith is header-only and instantiated in TimeStretcher.cpp. Unoptimised (Debug) it is ~20x
# slower: re-aligning when playback leaves 100% speed took ~8 ms of a ~10 ms audio block, which
# under UI load misses the deadline and crackles. Optimise that one file in every configuration.
if(NOT MSVC)
  set_source_files_properties(Lyrescribe/Source/Audio/TimeStretcher.cpp PROPERTIES COMPILE_OPTIONS "$<$<CONFIG:Debug>:-O2>")
endif()

# Basic Pitch model is embedded via LyrescribeBinaryData; ONNX Runtime goes into the bundle.
if (DEFINED ORT_DYLIB AND EXISTS ${ORT_DYLIB})
  target_include_directories(${PROJECT_NAME} PRIVATE ${ORT_INCLUDE_DIR})
  target_compile_definitions(${PROJECT_NAME} PRIVATE LYRESCRIBE_ORT_LIBRARY_NAME="libonnxruntime.dylib")
  add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_BUNDLE_CONTENT_DIR:${PROJECT_NAME}>/Frameworks"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${ORT_DYLIB}" "$<TARGET_BUNDLE_CONTENT_DIR:${PROJECT_NAME}>/Frameworks/libonnxruntime.dylib"
    COMMENT "Bundling ONNX Runtime for Basic Pitch")
endif()

# Third-party licence texts travel with the app (Contents/Resources/Licenses on macOS).
if (APPLE)
  set(LICENSE_DIR "$<TARGET_BUNDLE_CONTENT_DIR:${PROJECT_NAME}>/Resources/Licenses")
  set(LICENSE_COMMANDS
    COMMAND ${CMAKE_COMMAND} -E make_directory "${LICENSE_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/models/basic-pitch/LICENSE" "${LICENSE_DIR}/BasicPitch-LICENSE.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${signalsmith-stretch_SOURCE_DIR}/LICENSE.txt" "${LICENSE_DIR}/SignalsmithStretch-LICENSE.txt")
  if (DEFINED ORT_DYLIB AND EXISTS ${onnxruntime_SOURCE_DIR}/LICENSE)
    list(APPEND LICENSE_COMMANDS COMMAND ${CMAKE_COMMAND} -E copy_if_different "${onnxruntime_SOURCE_DIR}/LICENSE" "${LICENSE_DIR}/ONNXRuntime-LICENSE.txt"
                                 COMMAND ${CMAKE_COMMAND} -E copy_if_different "${onnxruntime_SOURCE_DIR}/ThirdPartyNotices.txt" "${LICENSE_DIR}/ONNXRuntime-ThirdPartyNotices.txt")
  endif()
  add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD ${LICENSE_COMMANDS} COMMENT "Copying third-party licences")
endif()

#don't need to build examples
#option(BUILD_EXAMPLES "When on, the supplied example apps will be added as targets and built" OFF)
#if(BUILD_EXAMPLES)
#  add_subdirectory(examples)
#endif()

# Option to build tests
#option(BUILD_TESTS "When on, will download the GoogleTest framework and add the automated tests project" OFF)
#if(BUILD_TESTS)
  # This command allows running tests from the "build" folder (the one where CMake generates the project to).
#  enable_testing()
#
  # Adds all the targets configured in the "test" folder.
#  add_subdirectory(test)
#endif()
