# Testable logic (E-02): everything in this library is measured by the coverage gate. No JUCE here, so the
# tests, the coverage build and the sanitizer builds need neither JUCE nor its system libraries.
add_library(stools_core STATIC
    dsp/Decibels.cpp
    dsp/Fft.cpp
    dsp/SpscRingBuffer.cpp
    i18n/LanguageSetting.cpp
    i18n/Texts.cpp
    tuner/NoteScale.cpp
    tuner/PhaseTracker.cpp
    tuner/PitchDetector.cpp
    tuner/TunerAnalysis.cpp
    tuner/TunerCore.cpp
    tuner/TunerDisplay.cpp)

target_include_directories(stools_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
stools_enable_warnings(stools_core)
