cmake_minimum_required(VERSION 3.22)
project(Glitchline VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()
enable_testing()
add_executable(GlitchlineTests Tests/main.cpp Source/core/Engine.cpp)
target_include_directories(GlitchlineTests PRIVATE Source)
add_test(NAME GlitchlineDSP COMMAND GlitchlineTests)
if(MINGW)
    target_link_options(GlitchlineTests PRIVATE -static -static-libgcc -static-libstdc++)
endif()
option(GLITCHLINE_DSP_ONLY "Build only the dependency-free DSP tests" OFF)
if(GLITCHLINE_DSP_ONLY)
    return()
endif()
set(GLITCHLINE_JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.tools/JUCE" CACHE PATH "JUCE 8.0.6 source tree")
if(NOT EXISTS "${GLITCHLINE_JUCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE missing: run build.ps1 or set GLITCHLINE_JUCE_DIR")
endif()
add_subdirectory("${GLITCHLINE_JUCE_DIR}" "${CMAKE_BINARY_DIR}/juce" EXCLUDE_FROM_ALL)
if(APPLE)
    set(IOLINE_ICON_ARGS
        ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Assets/icon-1024.png"
        ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Assets/icon-256.png")
endif()
juce_add_plugin(Glitchline
    ${IOLINE_ICON_ARGS}
    COMPANY_NAME "Cdbx"
    BUNDLE_ID "com.codebuff.glitchline"
    PLUGIN_MANUFACTURER_CODE Cdbx
    PLUGIN_CODE Gcln
    PRODUCT_NAME "glitchline"
    DESCRIPTION "Distort the ordinary"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "glitchline needs audio input to process your signal."
    COPY_PLUGIN_AFTER_BUILD FALSE
    FORMATS VST3 AU Standalone
    VST3_CATEGORIES "Fx" "Distortion")
target_sources(Glitchline PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/core/Engine.cpp)
target_include_directories(Glitchline PUBLIC Source)
target_compile_definitions(Glitchline PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0 JUCE_STRICT_REFCOUNTEDPOINTER=1)
target_link_libraries(Glitchline PRIVATE juce::juce_audio_utils
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
set(GL_WIN_LIBS)
if(WIN32)
    set(GL_WIN_LIBS wininet winmm ws2_32 ole32 oleaut32 uuid version shlwapi user32 gdi32
        shell32 comdlg32 imm32 rstrtmgr dwmapi d2d1 d3d11 dxgi dcomp windowscodecs setupapi
        crypt32 secur32 winhttp uxtheme oleacc propsys hid shcore dbghelp comctl32 avrt ksuser)
    target_link_libraries(Glitchline PRIVATE ${GL_WIN_LIBS})
    target_sources(Glitchline_Standalone PRIVATE Source/platform/win_manifest.rc)
    target_sources(Glitchline_VST3 PRIVATE Source/platform/dll_manifest.rc)
    if(MSVC)
        set(CMAKE_RC_FLAGS "${CMAKE_RC_FLAGS} /I\"${CMAKE_CURRENT_SOURCE_DIR}/Source/platform\"")
        target_link_options(Glitchline_Standalone PRIVATE /MANIFEST:NO)
        target_link_options(Glitchline_VST3 PRIVATE /MANIFEST:NO)
    else()
        set_source_files_properties(Source/platform/win_manifest.rc Source/platform/dll_manifest.rc
            PROPERTIES COMPILE_FLAGS "--include-dir=${CMAKE_CURRENT_SOURCE_DIR}/Source/platform")
    endif()
endif()
add_executable(GlitchlineSmoke Tests/smoke.cpp)
target_link_libraries(GlitchlineSmoke PRIVATE Glitchline ${GL_WIN_LIBS})
target_include_directories(GlitchlineSmoke PRIVATE "${GLITCHLINE_JUCE_DIR}/modules")
target_compile_definitions(GlitchlineSmoke PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1
    JUCE_STANDALONE_APPLICATION=1 JUCE_MODAL_LOOPS_PERMITTED=1)
if(WIN32)
    target_sources(GlitchlineSmoke PRIVATE Source/platform/win_manifest.rc)
    if(MSVC)
        target_link_options(GlitchlineSmoke PRIVATE /MANIFEST:NO)
    endif()
endif()
if(MINGW)
    foreach(t Glitchline Glitchline_VST3 Glitchline_Standalone GlitchlineSmoke)
        target_link_options(${t} PRIVATE -static -static-libgcc -static-libstdc++)
    endforeach()
endif()
add_test(NAME GlitchlineSmoke COMMAND GlitchlineSmoke --snapshot "${CMAKE_CURRENT_SOURCE_DIR}/docs/screenshots/glitchline.png")
if(WIN32)
    add_executable(GlitchlineVST3Check Tests/vst3.cpp)
    target_include_directories(GlitchlineVST3Check PRIVATE "${GLITCHLINE_JUCE_DIR}/modules/juce_audio_processors/format_types/VST3_SDK")
    if(MINGW)
        target_link_options(GlitchlineVST3Check PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
    add_test(NAME GlitchlineVST3Binary COMMAND GlitchlineVST3Check "$<TARGET_FILE:Glitchline_VST3>")
endif()
