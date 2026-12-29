#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <optional>
#include <type_traits>

namespace slipway
{

// Hands values from one thread to one other. Neither ever waits or allocates.
template <typename T, size_t Capacity> class CommandQueue
{
    static_assert(std::is_trivially_copyable_v<T>);

public:
    // False if the queue is full.
    [[nodiscard]] bool Push(const T& value) noexcept
    {
        const size_t end = m_end.load(std::memory_order_relaxed);
        if (end - m_start.load(std::memory_order_acquire) == Capacity)
        {
            return false;
        }
        m_values[end % Capacity] = value;
        m_end.store(end + 1, std::memory_order_release);
        return true;
    }

    [[nodiscard]] std::optional<T> Pop() noexcept
    {
        const size_t start = m_start.load(std::memory_order_relaxed);
        if (start == m_end.load(std::memory_order_acquire))
        {
            return std::nullopt;
        }
        const T value = m_values[start % Capacity];
        m_start.store(start + 1, std::memory_order_release);
        return value;
    }

private:
    std::array<T, Capacity> m_values{};
    std::atomic<size_t> m_start{};
    std::atomic<size_t> m_end{};
};

} // namespace slipway
