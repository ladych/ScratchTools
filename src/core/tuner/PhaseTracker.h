#pragma once

#include <complex>
#include <cstdint>
#include <span>
#include <vector>

namespace stools::tuner
{

/// Fine frequency and strobe phase (section 1.4). Each window is mixed with a complex oscillator on a
/// reference frequency (the coarse estimate when the note started) and summed with a Blackman window; the
/// phase of the result, unwrapped over successive windows, turns at the difference between the tone and the
/// reference. A least-squares line through the last kHistorySeconds of phases gives the frequency to a
/// fraction of a cent (F-TU-02), and extended in time gives the strobe phase.
///
/// Runs on the analysis thread; allocates only in the constructor.
class PhaseTracker
{
public:
    static constexpr double kHistorySeconds = 0.5;
    /// A coarse estimate further than this from the reference starts a new note.
    static constexpr double kNewNoteCents = 10.0;

    /// windowSize: the length of every window update() gets.
    PhaseTracker(double sampleRate, int windowSize);

    /// Takes the next window, which starts at absolute sample `startSample`, and returns the refined
    /// frequency; the coarse one while there is only one window of the note.
    double update(std::span<const float> window, std::int64_t startSample, double coarseHz) noexcept;
    /// Forgets the note, e.g. after silence or a gap in the input.
    void reset() noexcept;
    /// Phase of the tone against an oscillator on targetHz at absolute sample `atSample`, in [0, 2 pi);
    /// 0 without a measurement.
    [[nodiscard]] double phaseRelativeTo(double targetHz, std::int64_t atSample) const noexcept;

private:
    struct Point
    {
        double seconds;
        double phase;
    };
    struct Line
    {
        double slope;
        double phaseAtMean;
        double meanSeconds;
    };

    [[nodiscard]] std::complex<double> demodulate(std::span<const float> window,
                                                  std::int64_t startSample) const noexcept;
    void addPoint(double seconds, double wrappedPhase) noexcept;
    [[nodiscard]] Line fitLine() const noexcept;

    double sampleRate_;
    std::vector<double> weights_;
    std::vector<Point> history_;
    double referenceHz_ = 0.0;
};

} // namespace stools::tuner
