#pragma once

#include "dsp/AudioBlock.h"
#include "dsp/ProcessSpec.h"

#include <concepts>

namespace stools::dsp
{

/// The contract between an effect's DSP and its plugin glue. The glue takes the core as a template
/// parameter (static polymorphism, E-07), so the audio thread makes no virtual call into the DSP.
///
/// - prepare(): message thread, before playback or after a change of sample rate or block size;
///   may allocate.
/// - reset(): clears the effect's state (e.g. filter memories) without allocating.
/// - process(): audio thread, in place, at most maxBlockSize samples; no allocation, no lock, no exception
///   (Q-01).
/// - latencySamples(): the delay the effect adds, reported to the host (Q-03).
template <typename Core>
concept AudioProcessorCore =
    requires(Core core, const Core constCore, const ProcessSpec& spec, const AudioBlock& block) {
        core.prepare(spec);
        { core.reset() } noexcept;
        { core.process(block) } noexcept;
        { constCore.latencySamples() } noexcept -> std::convertible_to<int>;
    };

} // namespace stools::dsp
