cmake_minimum_required(VERSION 3.22)

# macOS: binario universal (Apple Silicon + Intel)
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
endif()

# Windows: runtime de C++ estático, así el .vst3 no depende de instalar
# "Visual C++ Redistributable" en la compu donde se usa
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(DUBZY VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(DUBZY_BUILD_TESTS "Compilar el programa de pruebas (render offline + captura de la UI)" OFF)
set(DUBZY_JUCE_PATH "" CACHE PATH "Ruta a una copia local de JUCE (opcional). Si está vacía, se descarga sola.")

if(DUBZY_JUCE_PATH)
    add_subdirectory(${DUBZY_JUCE_PATH} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable(JUCE)
endif()

set(DUBZY_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND DUBZY_FORMATS AU)
endif()

juce_add_binary_data(DubzyData SOURCES
    Resources/CascadiaCode-Light.ttf
    Resources/CascadiaCode-Regular.ttf
    Resources/CascadiaCode-SemiBold.ttf)

# Un mismo código, dos plugins:
#   DubzyFX    -> "DUBZY FX"    efecto de audio (gate rítmico tipo Tantra)
#   DubzySynth -> "DUBZY SYNTH" instrumento (acordes dub con 2 osciladores + FM)
function(dubzy_add_variant target product code is_synth)
    if(is_synth)
        set(kind_args IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE VST3_CATEGORIES Instrument Synth AU_MAIN_TYPE kAudioUnitType_MusicDevice)
    else()
        set(kind_args IS_SYNTH FALSE NEEDS_MIDI_INPUT TRUE VST3_CATEGORIES Fx Delay AU_MAIN_TYPE kAudioUnitType_MusicEffect)
    endif()

    juce_add_plugin(${target}
        COMPANY_NAME              "Dubzy"
        PRODUCT_NAME              "${product}"
        ${kind_args}
        NEEDS_MIDI_OUTPUT         FALSE
        IS_MIDI_EFFECT            FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD   FALSE
        PLUGIN_MANUFACTURER_CODE  Dbzy
        PLUGIN_CODE               ${code}
        FORMATS                   ${DUBZY_FORMATS}
        BUNDLE_ID                 com.dubzy.${target})

    target_sources(${target} PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/DubzyLookAndFeel.cpp)

    if(MSVC)
        target_compile_options(${target} PRIVATE /utf-8)
    endif()
    if(DUBZY_BUILD_TESTS)
        target_compile_definitions(${target} PUBLIC JUCE_MODAL_LOOPS_PERMITTED=1)
    endif()

    target_compile_definitions(${target} PUBLIC
        DUBZY_SYNTH=$<IF:$<BOOL:${is_synth}>,1,0>
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

    target_link_libraries(${target}
        PRIVATE
            DubzyData
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)

    if(DUBZY_BUILD_TESTS)
        juce_add_console_app(${target}Tests PRODUCT_NAME "${target}Tests")
        target_sources(${target}Tests PRIVATE Tests/DubzyTests.cpp)
        target_include_directories(${target}Tests PRIVATE $<TARGET_PROPERTY:${target},INCLUDE_DIRECTORIES>)
        target_compile_definitions(${target}Tests PRIVATE $<TARGET_PROPERTY:${target},COMPILE_DEFINITIONS>)
        target_link_libraries(${target}Tests PRIVATE ${target} juce::juce_recommended_config_flags)
    endif()
endfunction()

dubzy_add_variant(DubzyFX    "DUBZY FX"    Dbfx OFF)
dubzy_add_variant(DubzySynth "DUBZY SYNTH" Dbsy ON)
