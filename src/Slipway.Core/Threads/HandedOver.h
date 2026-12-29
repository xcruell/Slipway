#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

namespace slipway
{

// Keeps alive what the audio thread uses, so that it never has to free anything itself. Each new object takes
// the place of the one before.
template <typename T> class HandedOver
{
public:
    // Only the thread that hands them over. The result belongs into a command.
    [[nodiscard]] T* Give(std::shared_ptr<T> object)
    {
        // What the audio thread has left behind is no longer in use.
        const uint64_t waiting = m_given - m_taken.load(std::memory_order_acquire);
        if (m_objects.size() > waiting + 1)
        {
            m_objects.erase(m_objects.begin(), m_objects.end() - static_cast<ptrdiff_t>(waiting + 1));
        }
        m_objects.push_back(std::move(object));
        ++m_given;
        return m_objects.back().get();
    }

    // The audio thread, once it uses the next one.
    void Taken() noexcept
    {
        m_taken.fetch_add(1, std::memory_order_release);
    }

private:
    std::vector<std::shared_ptr<T>> m_objects;
    uint64_t m_given{};
    std::atomic<uint64_t> m_taken{};
};

} // namespace slipway
