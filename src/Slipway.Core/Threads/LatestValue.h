#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace slipway
{

// Shows other threads the latest value of one thread, always as a whole. The writer never waits. A reader
// only repeats its attempt if the value changes at that very moment.
template <typename T> class LatestValue
{
    static_assert(std::is_trivially_copyable_v<T> && sizeof(T) % sizeof(uint64_t) == 0);

public:
    void Store(const T& value) noexcept
    {
        std::array<uint64_t, WordCount> words;
        std::memcpy(words.data(), &value, sizeof(T));
        // Odd while the words change.
        const uint64_t version = m_version.load(std::memory_order_relaxed);
        m_version.store(version + 1, std::memory_order_relaxed);
        std::atomic_thread_fence(std::memory_order_release);
        for (size_t index = 0; index < WordCount; ++index)
        {
            m_words[index].store(words[index], std::memory_order_relaxed);
        }
        m_version.store(version + 2, std::memory_order_release);
    }

    [[nodiscard]] T Load() const noexcept
    {
        std::array<uint64_t, WordCount> words;
        uint64_t before = 0;
        uint64_t after = 0;
        do
        {
            before = m_version.load(std::memory_order_acquire);
            for (size_t index = 0; index < WordCount; ++index)
            {
                words[index] = m_words[index].load(std::memory_order_relaxed);
            }
            std::atomic_thread_fence(std::memory_order_acquire);
            after = m_version.load(std::memory_order_relaxed);
        } while (before != after || before % 2 != 0);
        T value;
        std::memcpy(&value, words.data(), sizeof(T));
        return value;
    }

private:
    static constexpr size_t WordCount = sizeof(T) / sizeof(uint64_t);

    std::array<std::atomic<uint64_t>, WordCount> m_words{};
    std::atomic<uint64_t> m_version{};
};

} // namespace slipway
