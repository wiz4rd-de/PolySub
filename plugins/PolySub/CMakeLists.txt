# =================================================================================================
# Engine library: everything of SPEC.md §7.1 to §7.4 without JUCE (§9.4)
# =================================================================================================
add_library(polysub_core STATIC
    core/Arpeggiator.h
    core/Decimator.h
    core/Effects.cpp
    core/Effects.h
    core/Engine.cpp
    core/Engine.h
    core/Format.cpp
    core/Format.h
    core/Json.cpp
    core/Json.h
    core/Layer.cpp
    core/Layer.h
    core/MathUtil.h
    core/Modulators.h
    core/Params.cpp
    core/Params.h
    core/Patch.cpp
    core/Patch.h
    core/Simd.h
    core/Styles.cpp
    core/Styles.h
    core/VoiceKernel.cpp
    core/VoiceKernel.h)
target_include_directories(polysub_core PUBLIC core)
target_compile_features(polysub_core PUBLIC cxx_std_20)
set_target_properties(polysub_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
template_enable_warnings(polysub_core)
# The engine renders many times faster than real time only when it is optimised; the debug and
# sanitizer builds of the tests would take very long without.
target_compile_options(polysub_core PRIVATE $<$<AND:$<CONFIG:Debug>,$<NOT:$<CXX_COMPILER_ID:MSVC>>>:-O2>)

# =================================================================================================
# The plugin
# =================================================================================================
add_template_plugin(PolySub
    PRODUCT_NAME  "PolySub"
    VERSION       1.0.0
    PLUGIN_CODE   Psub
    TYPE          instrument
    SOURCES
        source/HostParameters.h
        source/Mailbox.h
        source/PluginEditor.h
        source/PluginProcessor.cpp
        source/PluginProcessor.h
        source/PresetLibrary.cpp
        source/PresetLibrary.h
        source/Session.cpp
        source/Session.h
        source/Settings.cpp
        source/Settings.h)
# The search field, the shortcuts and the computer keyboard need it (§9.3).
set_target_properties(PolySub PROPERTIES JUCE_EDITOR_WANTS_KEYBOARD_FOCUS TRUE)
target_include_directories(PolySub PUBLIC source)
target_link_libraries(PolySub PUBLIC polysub_core)
# Only the tests run message loops of their own.
target_compile_definitions(PolySub PUBLIC JUCE_MODAL_LOOPS_PERMITTED=1)

# =================================================================================================
# Tools: the benchmark of §9.1 and the generator of docs/PARAMETERS.md
# =================================================================================================
add_executable(polysub_bench bench/Bench.cpp bench/Scenarios.h)
target_link_libraries(polysub_bench PRIVATE polysub_core)
template_enable_warnings(polysub_bench)

add_executable(polysub_params tools/ParameterDocs.cpp tools/ParameterDocs.h)
target_link_libraries(polysub_params PRIVATE polysub_core)
template_enable_warnings(polysub_params)

# =================================================================================================
# Tests
# =================================================================================================
if(TEMPLATE_BUILD_TESTS)
    # Links the engine library and Catch2 only: the engine works without JUCE (AC-N4.1).
    add_executable(PolySubCoreTests
        tests/core/ArpMidiTests.cpp
        tests/core/FilterTests.cpp
        tests/core/ModulatorTests.cpp
        tests/core/OscillatorTests.cpp
        tests/core/PatchTests.cpp
        tests/core/Rig.h
        tests/core/StyleTests.cpp
        tests/core/VoiceTests.cpp)
    target_include_directories(PolySubCoreTests PRIVATE bench)
    target_link_libraries(PolySubCoreTests PRIVATE polysub_core Catch2::Catch2WithMain)
    target_compile_options(PolySubCoreTests PRIVATE $<$<AND:$<CONFIG:Debug>,$<NOT:$<CXX_COMPILER_ID:MSVC>>>:-O1>)
    template_enable_warnings(PolySubCoreTests)
    template_register_tests(PolySubCoreTests)

    template_add_plugin_tests(PolySub
        SOURCES
            tests/plugin/Instance.h
            tests/plugin/ProcessorTests.cpp
            tests/plugin/SessionTests.cpp)
    target_include_directories(PolySubTests PRIVATE tests/plugin tools)
    target_compile_definitions(PolySubTests PRIVATE POLYSUB_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
endif()
