add_executable(stools_tests
    core/dsp/AudioBlockTest.cpp
    core/dsp/AudioProcessorCoreTest.cpp
    core/dsp/DecibelsTest.cpp
    core/dsp/FftTest.cpp
    core/dsp/SpscRingBufferTest.cpp
    core/i18n/LanguageSettingTest.cpp
    core/i18n/TextsTest.cpp
    core/tuner/NoteScaleTest.cpp
    core/tuner/PhaseTrackerTest.cpp
    core/tuner/PitchDetectorTest.cpp
    core/tuner/TunerAnalysisTest.cpp
    core/tuner/TunerCoreTest.cpp
    core/tuner/TunerDisplayTest.cpp)

stools_enable_warnings(stools_tests)
target_include_directories(stools_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/core)
target_link_libraries(stools_tests PRIVATE stools_core GTest::gtest_main GTest::gmock)

include(GoogleTest)
gtest_discover_tests(stools_tests DISCOVERY_MODE PRE_TEST)
