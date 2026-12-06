#pragma once

#include <string>

namespace stools::tuner
{

/// The nearest note to a frequency and how far the frequency is from it.
struct NoteReading
{
    /// MIDI note number, 69 = A4.
    int midiNote = 0;
    /// Deviation from the note, -50 to +50 cents.
    double cents = 0.0;
    /// Frequency of the note itself.
    double targetHz = 0.0;
};

/// Equal temperament around an adjustable A4 (F-TU-01, F-TU-03).
class NoteScale
{
public:
    explicit NoteScale(double referenceHz) noexcept : referenceHz_(referenceHz) {}

    [[nodiscard]] double referenceHz() const noexcept { return referenceHz_; }
    [[nodiscard]] double frequencyOf(int midiNote) const noexcept;
    [[nodiscard]] NoteReading nearest(double frequencyHz) const noexcept;

private:
    double referenceHz_;
};

/// International name with sharps and octave, e.g. "E2", "G#0" (F-TU-01).
[[nodiscard]] std::string noteName(int midiNote);

/// Interval from one frequency to another in cents; positive if `to` is higher.
[[nodiscard]] double centsBetween(double fromHz, double toHz) noexcept;

} // namespace stools::tuner
