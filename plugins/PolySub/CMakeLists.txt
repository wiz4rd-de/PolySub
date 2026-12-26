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

add_executable(polysub_bench bench/Bench.cpp bench/Scenarios.h)
target_link_libraries(polysub_bench PRIVATE polysub_core)
template_enable_warnings(polysub_bench)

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
endif()
