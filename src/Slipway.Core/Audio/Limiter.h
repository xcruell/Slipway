#pragma once

#include <array>
#include <cstddef>
#include <span>

namespace slipway
{

// Turns loud chords down before they distort, and slowly up again afterwards. Looks ahead, so that the volume
// changes before the loud part and never jumps. Belongs to the audio thread.
class Limiter
{
public:
    // How much later the sound comes out, in frames.
    static constexpr int Delay = 64;
    static constexpr float Ceiling = 0.98f;

    // Forgets what is still waiting.
    void Reset() noexcept;
    // Pairs of left and right, changed in place.
    void Process(std::span<float> samples) noexcept;

private:
    static constexpr int BlockFrames = Delay / 2;
    using Block = std::array<float, BlockFrames * 2>;

    void StartBlock() noexcept;

    // The first one comes out while the last one comes in.
    std::array<Block, 3> m_blocks{};
    size_t m_position{};
    float m_gain{1};
    float m_gainStep{};
};

} // namespace slipway
