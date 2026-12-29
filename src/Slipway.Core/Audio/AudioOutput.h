#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <span>
#include <string>
#include <thread>

#include <Windows.h>
#include <wil/resource.h>

#include "Slipway.Core/Threads/LatestValue.h"

namespace slipway
{

// What fills the output. Runs in the audio thread: it must not wait or allocate.
class AudioRenderer
{
public:
    virtual ~AudioRenderer() = default;

    // The output starts, or goes on with another device.
    virtual void StartOutput(int frameRate) noexcept = 0;
    // Pairs of left and right.
    virtual void Render(std::span<float> samples) noexcept = 0;
    // Whether nothing sounds and nothing will without a call of Wake.
    [[nodiscard]] virtual bool IsIdle() const noexcept = 0;
};

enum class OutputState
{
    Starting,
    Ready,
    // Windows has no device for sound at the moment. As soon as there is one, the output uses it.
    NoDevice,
    // Another program uses the device alone.
    InUse,
};

struct OutputChange
{
    OutputState state{};
    // Whether another device was in use before.
    bool isOtherDevice{};
    // Of the device, for the log.
    std::wstring description;
};

// The device that Windows uses for sound, shared with other programs and with the shortest delay that it
// offers. Follows when the user chooses another device or plugs it out.
class AudioOutput
{
public:
    using OnChange = std::function<void(const OutputChange&)>;
    using OnError = std::function<void()>;

    // wake is what Wake sets, so that others can do the same. renderer outlives the output. Both functions
    // are called in the audio thread, but never while the output needs it in time. onError belongs into a
    // catch block.
    AudioOutput(AudioRenderer& renderer, wil::shared_event wake, OnChange onChange, OnError onError);
    ~AudioOutput();
    AudioOutput(const AudioOutput&) = delete;
    AudioOutput& operator=(const AudioOutput&) = delete;

    // Something is to be played. While nothing sounds, the device rests, so that the computer can sleep.
    void Wake() noexcept;

    // The frame that is audible at this time of QueryPerformanceCounter, for any thread. All devices count
    // together. The time may also be slightly in the future, for a picture that is only about to appear, or
    // up to a second ago.
    [[nodiscard]] int64_t AudibleFrame(int64_t counter) const noexcept;

private:
    struct AudiblePosition
    {
        int64_t frame;
        // In units of 100 nanoseconds.
        int64_t time;
        int64_t frameRate;
        // No more than this can be audible.
        int64_t renderedFrames;
    };

    struct Stream;

    void Run();
    // Until the device changes or the output ends.
    void Play();
    void Feed(const Stream& stream);
    // Carries out the commands of the renderer while there is no device, then waits for a change.
    void PlayNowhere();
    // For another device, or a call of Wake.
    void WaitForChange();
    void Report(const OutputChange& change);

    AudioRenderer& m_renderer;
    OnChange m_onChange;
    OnError m_onError;
    LatestValue<AudiblePosition> m_position;
    int64_t m_renderedFrames{};
    std::atomic<bool> m_isEnding{};
    std::wstring m_deviceId;
    OutputState m_state{OutputState::Starting};
    wil::shared_event m_wake;
    wil::unique_event m_deviceChanged{wil::EventOptions::None};
    std::thread m_thread;
};

} // namespace slipway
