add_executable(stools_tests
    core/dsp/AudioBlockTest.cpp
    core/dsp/AudioProcessorCoreTest.cpp
    core/dsp/DecibelsTest.cpp
    core/i18n/LanguageSettingTest.cpp
    core/i18n/TextsTest.cpp
    core/tuner/NoteScaleTest.cpp)

stools_enable_warnings(stools_tests)
target_link_libraries(stools_tests PRIVATE stools_core GTest::gtest_main GTest::gmock)

include(GoogleTest)
gtest_discover_tests(stools_tests DISCOVERY_MODE PRE_TEST)
