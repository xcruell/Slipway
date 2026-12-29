#include "Slipway.Core/Audio/Limiter.h"

#include <algorithm>
#include <cmath>

namespace slipway
{

namespace
{

// For each block. The full volume is back within about half a second.
constexpr float Recovery = 1.002f;

// The highest volume at which none of the samples is too loud.
float AllowedGain(std::span<const float> samples) noexcept
{
    float peak = 0;
    for (const float sample : samples)
    {
        peak = std::max(peak, std::abs(sample));
    }
    return peak > Limiter::Ceiling ? Limiter::Ceiling / peak : 1.0f;
}

} // namespace

void Limiter::Reset() noexcept
{
    *this = {};
}

void Limiter::Process(std::span<float> samples) noexcept
{
    for (float& sample : samples)
    {
        const float arriving = sample;
        // Both sides of a frame have the same volume.
        const float gain = m_gain + m_gainStep * static_cast<float>(m_position / 2 + 1);
        sample = m_blocks.front()[m_position] * gain;
        m_blocks.back()[m_position] = arriving;
        if (++m_position == m_blocks.back().size())
        {
            StartBlock();
        }
    }
}

void Limiter::StartBlock() noexcept
{
    m_gain += m_gainStep * BlockFrames;
    m_position = 0;
    std::ranges::rotate(m_blocks, m_blocks.begin() + 1);
    // At its end, a block must already have the volume that the next one needs from its beginning on.
    const float target = std::min({AllowedGain(m_blocks[0]), AllowedGain(m_blocks[1]), m_gain * Recovery});
    m_gainStep = (target - m_gain) / BlockFrames;
}

} // namespace slipway
