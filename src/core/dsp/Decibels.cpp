#include "dsp/Decibels.h"

#include <cmath>

namespace stools::dsp
{

float decibelsToGain(float decibels) noexcept
{
    if (decibels <= kMinusInfinityDecibels)
        return 0.0F;
    return std::pow(10.0F, decibels / 20.0F);
}

float gainToDecibels(float gain) noexcept
{
    const float floorGain = std::pow(10.0F, kMinusInfinityDecibels / 20.0F);
    if (gain <= floorGain)
        return kMinusInfinityDecibels;
    return 20.0F * std::log10(gain);
}

} // namespace stools::dsp
