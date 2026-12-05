#pragma once

namespace stools::dsp
{

/// Levels at or below this count as silence.
inline constexpr float kMinusInfinityDecibels = -100.0F;

/// Linear gain of a level in dB; 0 at or below kMinusInfinityDecibels.
[[nodiscard]] float decibelsToGain(float decibels) noexcept;
/// Level in dB of a linear gain; kMinusInfinityDecibels for silence, negative gains and anything quieter.
[[nodiscard]] float gainToDecibels(float gain) noexcept;

} // namespace stools::dsp
