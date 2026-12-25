#include "tuner/NoteScale.h"

#include <array>
#include <cmath>

namespace stools::tuner
{
namespace
{
constexpr int kReferenceNote = 69;
constexpr double kCentsPerOctave = 1200.0;
constexpr double kCentsPerSemitone = 100.0;
constexpr int kNotesPerOctave = 12;
} // namespace

double NoteScale::frequencyOf(int midiNote) const noexcept
{
    return referenceHz_ * std::exp2(static_cast<double>(midiNote - kReferenceNote) / kNotesPerOctave);
}

NoteReading NoteScale::nearest(double frequencyHz) const noexcept
{
    const double semitonesFromReference = centsBetween(referenceHz_, frequencyHz) / kCentsPerSemitone;
    const auto nearestSemitone = static_cast<int>(std::lround(semitonesFromReference));
    const int midiNote = kReferenceNote + nearestSemitone;
    return {.midiNote = midiNote,
            .cents = (semitonesFromReference - nearestSemitone) * kCentsPerSemitone,
            .targetHz = frequencyOf(midiNote)};
}

std::string noteName(int midiNote)
{
    static constexpr std::array<const char*, kNotesPerOctave> kNames{
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    // Floor division, so notes below C-1 would still get the right pitch class.
    const int octave = (midiNote >= 0 ? midiNote / kNotesPerOctave : (midiNote - 11) / kNotesPerOctave) - 1;
    const int pitchClass = midiNote - (octave + 1) * kNotesPerOctave;
    return std::string{kNames.at(static_cast<std::size_t>(pitchClass))} + std::to_string(octave);
}

double centsBetween(double fromHz, double toHz) noexcept
{
    return kCentsPerOctave * std::log2(toHz / fromHz);
}

} // namespace stools::tuner
