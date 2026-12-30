# =================================================================================================
# Engine library: everything of SPEC.md §7.1 to §7.4 without JUCE (§9.4)
# =================================================================================================
add_library(polysub_core STATIC
    core/Arpeggiator.h
    core/BandLimit.h
    core/CrossModulation.h
    core/Decimator.h
    core/Effects.cpp
    core/Effects.h
    core/Engine.cpp
    core/Engine.h
    core/FactoryBank.cpp
    core/Format.cpp
    core/Format.h
    core/Json.cpp
    core/Json.h
    core/Layer.cpp
    core/Layer.h
    core/Limiter.h
    core/MathUtil.h
    core/Modulators.h
    core/Params.cpp
    core/Params.h
    core/Patch.cpp
    core/Patch.h
    core/Simd.h
    core/Styles.cpp
    core/Styles.h
    core/Upgrade.cpp
    core/Upgrade.h
    core/VoiceKernel.cpp
    core/VoiceKernel.h
    core/VoiceKernelAvx2.cpp
    core/VoiceKernelCode.h)
target_include_directories(polysub_core PUBLIC core)
target_compile_features(polysub_core PUBLIC cxx_std_20)
set_target_properties(polysub_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
template_enable_warnings(polysub_core)
# The padding that alignas causes is intended.
target_compile_options(polysub_core PUBLIC $<$<CXX_COMPILER_ID:MSVC>:/wd4324>)
# The voice kernel is compiled a second time for AVX2 and FMA. The engine chooses at run time (§9.1), so only this file
# may get these options.
if(CMAKE_OSX_ARCHITECTURES)
    set(polysub_architectures "${CMAKE_OSX_ARCHITECTURES}")
else()
    set(polysub_architectures "${CMAKE_SYSTEM_PROCESSOR}")
endif()
if(polysub_architectures MATCHES "x86_64|AMD64|amd64")
    if(MSVC)
        set(polysub_avx2_options /arch:AVX2)
    elseif(CMAKE_OSX_ARCHITECTURES)
        # One list item each: the prefix SHELL: works for targets only, not for source files.
        set(polysub_avx2_options -Xarch_x86_64 -mavx2 -Xarch_x86_64 -mfma -ffp-contract=fast)
    else()
        set(polysub_avx2_options -mavx2 -mfma -ffp-contract=fast)
    endif()
    set_source_files_properties(core/VoiceKernelAvx2.cpp PROPERTIES COMPILE_OPTIONS "${polysub_avx2_options}")
    set_source_files_properties(core/VoiceKernel.cpp PROPERTIES COMPILE_DEFINITIONS POLYSUB_HAS_AVX2_KERNEL=1)
endif()
# The engine renders many times faster than real time only when it is optimised; the debug and
# sanitizer builds of the tests would take very long without.
target_compile_options(polysub_core PRIVATE $<$<AND:$<CONFIG:Debug>,$<NOT:$<CXX_COMPILER_ID:MSVC>>>:-O2>)

# =================================================================================================
# The plugin
# =================================================================================================
add_template_plugin(PolySub
    PRODUCT_NAME  "PolySub"
    VERSION       1.2.1
    PLUGIN_CODE   Psub
    TYPE          instrument
    SOURCES
        source/DesktopScale.cpp
        source/DesktopScale.h
        source/HostParameters.h
        source/Mailbox.h
        source/PluginEditor.cpp
        source/PluginEditor.h
        source/PluginProcessor.cpp
        source/PluginProcessor.h
        source/PresetLibrary.cpp
        source/PresetLibrary.h
        source/Session.cpp
        source/Session.h
        source/Settings.cpp
        source/Settings.h
        source/ui/Controls.cpp
        source/ui/Controls.h
        source/ui/Drawings.cpp
        source/ui/Drawings.h
        source/ui/Graphs.cpp
        source/ui/Graphs.h
        source/ui/Group.h
        source/ui/Header.cpp
        source/ui/Header.h
        source/ui/Look.cpp
        source/ui/Look.h
        source/ui/MatrixView.cpp
        source/ui/MatrixView.h
        source/ui/Overlays.cpp
        source/ui/Overlays.h
        source/ui/PlayView.cpp
        source/ui/PlayView.h
        source/ui/SoundView.cpp
        source/ui/SoundView.h
        source/ui/Theme.cpp
        source/ui/Theme.h
        source/ui/Ui.cpp
        source/ui/Ui.h)
juce_add_binary_data(PolySubAssets SOURCES
    resources/BarlowSemiCondensed-Medium.ttf
    resources/BarlowSemiCondensed-Regular.ttf
    resources/BarlowSemiCondensed-SemiBold.ttf)
set_target_properties(PolySubAssets PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(PolySub PRIVATE PolySubAssets)
# The About dialog names the commit of the build.
execute_process(COMMAND git rev-parse --short HEAD
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    OUTPUT_VARIABLE polysub_commit OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(NOT polysub_commit)
    set(polysub_commit "unknown")
endif()
set_source_files_properties(source/ui/Overlays.cpp PROPERTIES COMPILE_DEFINITIONS "POLYSUB_COMMIT=\"${polysub_commit}\"")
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
        tests/core/AliasTests.cpp
        tests/core/ArpMidiTests.cpp
        tests/core/CalibrationTests.cpp
        tests/core/FilterTests.cpp
        tests/core/ModulatorTests.cpp
        tests/core/OscillatorTests.cpp
        tests/core/PatchTests.cpp
        tests/core/Rig.h
        tests/core/StyleTests.cpp
        tests/core/VoiceTests.cpp)
    target_include_directories(PolySubCoreTests PRIVATE bench)
    target_compile_definitions(PolySubCoreTests PRIVATE
        POLYSUB_ALIAS_BASELINE="${CMAKE_CURRENT_SOURCE_DIR}/tests/core/alias-baseline.txt")
    target_link_libraries(PolySubCoreTests PRIVATE polysub_core Catch2::Catch2WithMain)
    target_compile_options(PolySubCoreTests PRIVATE $<$<AND:$<CONFIG:Debug>,$<NOT:$<CXX_COMPILER_ID:MSVC>>>:-O1>)
    template_enable_warnings(PolySubCoreTests)
    template_register_tests(PolySubCoreTests)

    # The tests of the interface open the real editor; they get a virtual screen where there is none.
    # The variable is the launcher of the targets that are created while it is set.
    if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
        set(CMAKE_CROSSCOMPILING_EMULATOR "${CMAKE_SOURCE_DIR}/scripts/with-display.sh")
    endif()
    template_add_plugin_tests(PolySub
        SOURCES
            tests/plugin/Instance.h
            tests/plugin/ProcessorTests.cpp
            tests/plugin/Screen.h
            tests/plugin/ControlTests.cpp
            tests/plugin/DrawingTests.cpp
            tests/plugin/FlowTests.cpp
            tests/plugin/ScaleTests.cpp
            tests/plugin/SessionTests.cpp)
    unset(CMAKE_CROSSCOMPILING_EMULATOR)
    target_include_directories(PolySubTests PRIVATE tests/plugin tools)
    # Tests that measure time or processor load run alone; the others would distort the result.
    set(serial_tests "${CMAKE_CURRENT_BINARY_DIR}/serial-tests.cmake")
    file(WRITE "${serial_tests}" "")
    foreach(name IN ITEMS
            "AC-N1.4 the open editor at rest"
            "AC-P5.1 the browser with more than two thousand user presets"
            "AC-P5.1 two thousand user presets"
            "AC-U5.1 a change by the host shows within 50 ms"
            "AC-U11.2 the text of the Set all row"
            "Limits for opening the editor, loading a preset and memory")
        file(APPEND "${serial_tests}" "set_tests_properties([[PolySubTests: ${name}]] PROPERTIES RUN_SERIAL TRUE)\n")
    endforeach()
    set_property(DIRECTORY APPEND PROPERTY TEST_INCLUDE_FILES "${serial_tests}")
    target_compile_definitions(PolySubTests PRIVATE POLYSUB_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

    # AC-N1.2 replaces the allocation functions, so it is a program of its own. The sanitizers replace
    # them too; their builds go without it.
    if(NOT TEMPLATE_ENABLE_SANITIZERS)
        add_executable(PolySubRealtimeTests
            tests/realtime/RealtimeTests.cpp
            tests/realtime/Watch.cpp
            tests/realtime/Watch.h
            "${TEMPLATE_TEST_MAIN}")
        target_include_directories(PolySubRealtimeTests PRIVATE tests/plugin bench)
        target_include_directories(PolySubRealtimeTests SYSTEM PRIVATE $<TARGET_PROPERTY:PolySub,INCLUDE_DIRECTORIES>)
        target_link_libraries(PolySubRealtimeTests PRIVATE PolySub template::shared template::test_harness Catch2::Catch2 ${CMAKE_DL_LIBS})
        template_enable_warnings(PolySubRealtimeTests)
        template_register_tests(PolySubRealtimeTests)
    endif()

    if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
        if(polysub_avx2_options AND CMAKE_NM AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
            add_test(NAME "AC-N1.7 the AVX2 kernel shares no function with the rest"
                COMMAND ${CMAKE_COMMAND} "-DNM=${CMAKE_NM}" "-DOBJECTS=$<TARGET_OBJECTS:polysub_core>"
                        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/check-avx2-object.cmake")
            set_tests_properties("AC-N1.7 the AVX2 kernel shares no function with the rest" PROPERTIES LABELS unit)
        endif()
        add_test(NAME "AC-U6.1 no colour, font size or line width literal outside the theme table"
            COMMAND "${CMAKE_SOURCE_DIR}/scripts/check-theme-literals.sh")
        # The limits are defined for this system and for optimised code (§9.1).
        if(CMAKE_BUILD_TYPE STREQUAL "Release" OR CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
            add_test(NAME "AC-N1.1 benchmarks" COMMAND polysub_bench --check)
            set_tests_properties("AC-N1.1 benchmarks" PROPERTIES RUN_SERIAL TRUE TIMEOUT 900 LABELS benchmark)
        endif()
    endif()
endif()
