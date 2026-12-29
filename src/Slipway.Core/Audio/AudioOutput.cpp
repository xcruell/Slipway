#include "Slipway.Core/Audio/AudioOutput.h"

#include <algorithm>
#include <array>
#include <format>
#include <vector>

#include <Audioclient.h>
#include <avrt.h>
#include <mmdeviceapi.h>
#include <wrl/implements.h>
#include <wil/com.h>
#include <wil/result.h>

#include "Slipway.Core/Domain/MultiplyDivide.h"
#include "Slipway.Core/Platform/PerformanceCounter.h"

// For the priority of the audio thread.
#pragma comment(lib, "avrt.lib")

namespace slipway
{

namespace
{

constexpr int64_t TicksPerSecond = 10'000'000;
// Long enough for the last sound to leave the loudspeaker.
constexpr int SecondsUntilRest = 5;

// IAudioClock uses this unit for the performance counter.
int64_t TicksOf(int64_t counter) noexcept
{
    const int64_t frequency = CounterFrequency();
    return counter / frequency * TicksPerSecond + counter % frequency * TicksPerSecond / frequency;
}

// Tells when Windows uses another device.
struct DeviceListener
    : Microsoft::WRL::RuntimeClass<Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>,
                                   IMMNotificationClient>
{
    explicit DeviceListener(HANDLE changed) : m_changed{changed} {}

    HRESULT __stdcall OnDefaultDeviceChanged(EDataFlow flow, ERole role, LPCWSTR) noexcept override
    {
        if (flow == eRender && role == eMultimedia)
        {
            RETURN_IF_WIN32_BOOL_FALSE(SetEvent(m_changed));
        }
        return S_OK;
    }
    HRESULT __stdcall OnDeviceStateChanged(LPCWSTR, DWORD) noexcept override
    {
        return S_OK;
    }
    HRESULT __stdcall OnDeviceAdded(LPCWSTR) noexcept override
    {
        return S_OK;
    }
    HRESULT __stdcall OnDeviceRemoved(LPCWSTR) noexcept override
    {
        return S_OK;
    }
    HRESULT __stdcall OnPropertyValueChanged(LPCWSTR, const PROPERTYKEY) noexcept override
    {
        return S_OK;
    }

private:
    HANDLE m_changed;
};

// Tells about changes as long as it lives.
class DeviceSubscription
{
public:
    DeviceSubscription(IMMDeviceEnumerator* devices, HANDLE changed)
        : m_devices{devices}, m_listener{Microsoft::WRL::Make<DeviceListener>(changed).Get()}
    {
        THROW_IF_NULL_ALLOC(m_listener);
        THROW_IF_FAILED(m_devices->RegisterEndpointNotificationCallback(m_listener.get()));
    }
    ~DeviceSubscription()
    {
        LOG_IF_FAILED(m_devices->UnregisterEndpointNotificationCallback(m_listener.get()));
    }
    DeviceSubscription(const DeviceSubscription&) = delete;
    DeviceSubscription& operator=(const DeviceSubscription&) = delete;

private:
    wil::com_ptr<IMMDeviceEnumerator> m_devices;
    wil::com_ptr<IMMNotificationClient> m_listener;
};

bool IsFloat(const WAVEFORMATEX& format) noexcept
{
    if (format.wBitsPerSample != 32)
    {
        return false;
    }
    if (format.wFormatTag == WAVE_FORMAT_IEEE_FLOAT)
    {
        return true;
    }
    // KSDATAFORMAT_SUBTYPE_IEEE_FLOAT, without the header that needs a library of its own.
    constexpr GUID FloatFormat{
        WAVE_FORMAT_IEEE_FLOAT, 0x0000, 0x0010, {0x80, 0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71}};
    return format.wFormatTag == WAVE_FORMAT_EXTENSIBLE &&
           reinterpret_cast<const WAVEFORMATEXTENSIBLE&>(format).SubFormat == FloatFormat;
}

// Returns how many frames Windows asks for at once.
UINT32 Initialize(IAudioClient* client, const WAVEFORMATEX* format)
{
    if (const auto client3 = wil::try_com_query<IAudioClient3>(client))
    {
        UINT32 usual = 0;
        UINT32 step = 0;
        UINT32 shortest = 0;
        UINT32 longest = 0;
        THROW_IF_FAILED(client3->GetSharedModeEnginePeriod(format, &usual, &step, &shortest, &longest));
        THROW_IF_FAILED(client3->InitializeSharedAudioStream(AUDCLNT_STREAMFLAGS_EVENTCALLBACK, shortest,
                                                             format, nullptr));
        return shortest;
    }
    REFERENCE_TIME period = 0;
    THROW_IF_FAILED(client->GetDevicePeriod(&period, nullptr));
    THROW_IF_FAILED(client->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_EVENTCALLBACK, 0, 0,
                                       format, nullptr));
    return static_cast<UINT32>(period * format->nSamplesPerSec / TicksPerSecond);
}

// These happen when a device is pulled out or its settings change. Then the output only starts anew.
bool IsDeviceLost(HRESULT result) noexcept
{
    return result == AUDCLNT_E_DEVICE_INVALIDATED || result == AUDCLNT_E_RESOURCES_INVALIDATED ||
           result == AUDCLNT_E_SERVICE_NOT_RUNNING;
}

// A program can use a device alone.
bool IsTaken(HRESULT result) noexcept
{
    return result == AUDCLNT_E_DEVICE_IN_USE || result == AUDCLNT_E_EXCLUSIVE_MODE_ONLY;
}

// The first two loudspeakers get the sides. The others stay silent.
void Spread(std::span<const float> samples, float* target, int channelCount) noexcept
{
    for (size_t frame = 0; frame < samples.size() / 2; ++frame)
    {
        const float left = samples[frame * 2];
        const float right = samples[frame * 2 + 1];
        if (channelCount == 1)
        {
            *target++ = (left + right) / 2;
            continue;
        }
        *target++ = left;
        *target++ = right;
        target = std::fill_n(target, channelCount - 2, 0.0f);
    }
}

// Tells Windows that this thread must not be late, as long as it lives.
class AudioPriority
{
public:
    AudioPriority()
    {
        DWORD task = 0;
        m_task = AvSetMmThreadCharacteristicsW(L"Pro Audio", &task);
        THROW_LAST_ERROR_IF_NULL(m_task);
    }
    ~AudioPriority()
    {
        LOG_IF_WIN32_BOOL_FALSE(AvRevertMmThreadCharacteristics(m_task));
    }
    AudioPriority(const AudioPriority&) = delete;
    AudioPriority& operator=(const AudioPriority&) = delete;

private:
    HANDLE m_task;
};

} // namespace

// Everything that has to live while a device plays.
struct AudioOutput::Stream
{
    wil::com_ptr<IAudioClient> client;
    wil::com_ptr<IAudioRenderClient> buffer;
    wil::com_ptr<IAudioClock> clock;
    wil::unique_event_nothrow needsSamples;
    int frameRate{};
    int channelCount{};
    UINT32 period{};
    UINT32 bufferSize{};
    UINT64 clockFrequency{};

    static Stream Open(IMMDevice* device);
};

AudioOutput::Stream AudioOutput::Stream::Open(IMMDevice* device)
{
    Stream stream;
    THROW_IF_FAILED(device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, stream.client.put_void()));
    wil::unique_cotaskmem_ptr<WAVEFORMATEX> format;
    THROW_IF_FAILED(stream.client->GetMixFormat(wil::out_param(format)));
    // The mixer of Windows always works with these numbers.
    THROW_HR_IF(AUDCLNT_E_UNSUPPORTED_FORMAT, !IsFloat(*format));
    stream.frameRate = static_cast<int>(format->nSamplesPerSec);
    stream.channelCount = format->nChannels;
    stream.period = Initialize(stream.client.get(), format.get());
    THROW_IF_FAILED(stream.needsSamples.create(wil::EventOptions::None));
    THROW_IF_FAILED(stream.client->SetEventHandle(stream.needsSamples.get()));
    THROW_IF_FAILED(stream.client->GetBufferSize(&stream.bufferSize));
    THROW_IF_FAILED(stream.client->GetService(IID_PPV_ARGS(&stream.buffer)));
    THROW_IF_FAILED(stream.client->GetService(IID_PPV_ARGS(&stream.clock)));
    THROW_IF_FAILED(stream.clock->GetFrequency(&stream.clockFrequency));
    return stream;
}

AudioOutput::AudioOutput(AudioRenderer& renderer, wil::shared_event wake, OnChange onChange, OnError onError)
    : m_renderer{renderer}, m_onChange{std::move(onChange)}, m_onError{std::move(onError)},
      m_wake{std::move(wake)}, m_thread{[this] { Run(); }}
{
}

AudioOutput::~AudioOutput()
{
    m_isEnding = true;
    m_wake.SetEvent();
    m_thread.join();
}

void AudioOutput::Wake() noexcept
{
    m_wake.SetEvent();
}

int64_t AudioOutput::AudibleFrame(int64_t counter) const noexcept
{
    const AudiblePosition position = m_position.Load();
    const int64_t passed =
        std::clamp<int64_t>(TicksOf(counter) - position.time, -TicksPerSecond, TicksPerSecond);
    // A picture is drawn for a moment that is not rendered yet. The music goes on until then, unless no more
    // samples come.
    const int64_t longestLead = position.frameRate / 10;
    return std::min(position.frame + passed * position.frameRate / TicksPerSecond,
                    position.renderedFrames + longestLead);
}

void AudioOutput::Run()
{
    try
    {
        const auto apartment = wil::CoInitializeEx(COINIT_MULTITHREADED);
        // Decaying sounds end in numbers so small that the processor would need very long for them.
        _mm_setcsr(_mm_getcsr() | 0x8040);
        while (!m_isEnding)
        {
            Play();
        }
    }
    catch (...)
    {
        m_onError();
    }
}

void AudioOutput::Play()
{
    const auto devices = wil::CoCreateInstance<MMDeviceEnumerator, IMMDeviceEnumerator>();
    const DeviceSubscription subscription{devices.get(), m_deviceChanged.get()};
    wil::com_ptr<IMMDevice> device;
    const HRESULT found = devices->GetDefaultAudioEndpoint(eRender, eMultimedia, &device);
    if (found == HRESULT_FROM_WIN32(ERROR_NOT_FOUND))
    {
        Report({.state = OutputState::NoDevice});
        PlayNowhere();
        return;
    }
    THROW_IF_FAILED(found);
    try
    {
        const Stream stream = Stream::Open(device.get());
        wil::unique_cotaskmem_string id;
        THROW_IF_FAILED(device->GetId(&id));
        const bool isOtherDevice = !m_deviceId.empty() && m_deviceId != id.get();
        m_deviceId = id.get();
        m_renderer.StartOutput(stream.frameRate);
        Report({.state = OutputState::Ready,
                .isOtherDevice = isOtherDevice,
                .description = std::format(L"{} Hz, {} channels, {} frames at once", stream.frameRate,
                                           stream.channelCount, stream.period)});
        Feed(stream);
    }
    catch (const wil::ResultException& error)
    {
        const HRESULT result = error.GetErrorCode();
        if (!IsDeviceLost(result) && !IsTaken(result))
        {
            throw;
        }
        // If it is not over yet, the next attempt has to wait for a change.
        const bool wasPlaying = m_state == OutputState::Ready;
        Report({.state = IsTaken(result) ? OutputState::InUse : OutputState::NoDevice});
        if (!wasPlaying)
        {
            PlayNowhere();
        }
    }
}

void AudioOutput::Feed(const Stream& stream)
{
    const UINT32 target = std::min(stream.bufferSize, stream.period * 2);
    std::vector<float> samples(size_t{target} * 2);
    const int64_t firstFrame = m_renderedFrames;
    const auto render = [&](UINT32 frames) {
        BYTE* bytes = nullptr;
        THROW_IF_FAILED(stream.buffer->GetBuffer(frames, &bytes));
        const std::span<float> part{samples.data(), size_t{frames} * 2};
        m_renderer.Render(part);
        Spread(part, reinterpret_cast<float*>(bytes), stream.channelCount);
        THROW_IF_FAILED(stream.buffer->ReleaseBuffer(frames, 0));
        m_renderedFrames += frames;
    };
    m_position.Store({firstFrame, TicksOf(CurrentCounter()), stream.frameRate, firstFrame});

    const AudioPriority priority;
    render(target);
    THROW_IF_FAILED(stream.client->Start());
    int64_t silentFrames = 0;
    const std::array<HANDLE, 2> events{stream.needsSamples.get(), m_deviceChanged.get()};
    while (!m_isEnding)
    {
        // The device asks every few milliseconds.
        constexpr DWORD LongestWait = 2000;
        const DWORD event =
            WaitForMultipleObjects(static_cast<DWORD>(events.size()), events.data(), FALSE, LongestWait);
        THROW_LAST_ERROR_IF(event == WAIT_FAILED);
        THROW_HR_IF(AUDCLNT_E_DEVICE_INVALIDATED, event == WAIT_TIMEOUT);
        if (event == WAIT_OBJECT_0 + 1)
        {
            break;
        }
        UINT32 waiting = 0;
        THROW_IF_FAILED(stream.client->GetCurrentPadding(&waiting));
        const UINT32 frames = target - std::min(target, waiting);
        if (frames == 0)
        {
            continue;
        }
        render(frames);
        UINT64 position = 0;
        UINT64 time = 0;
        THROW_IF_FAILED(stream.clock->GetPosition(&position, &time));
        const int64_t played = MultiplyDivide(static_cast<int64_t>(position), stream.frameRate,
                                              static_cast<int64_t>(stream.clockFrequency));
        m_position.Store(
            {firstFrame + played, static_cast<int64_t>(time), stream.frameRate, m_renderedFrames});

        silentFrames = m_renderer.IsIdle() ? silentFrames + frames : 0;
        if (silentFrames > int64_t{SecondsUntilRest} * stream.frameRate)
        {
            THROW_IF_FAILED(stream.client->Stop());
            WaitForChange();
            THROW_IF_FAILED(stream.client->Start());
            silentFrames = 0;
        }
    }
    THROW_IF_FAILED(stream.client->Stop());
}

void AudioOutput::PlayNowhere()
{
    constexpr int UsualFrameRate = 48000;
    std::array<float, 256> samples{};
    m_renderer.StartOutput(UsualFrameRate);
    // Another attempt is worth it when something is to be played: not every change is announced.
    m_renderer.Render(samples);
    m_renderedFrames += samples.size() / 2;
    // Whatever nobody hears is over at once.
    m_position.Store({m_renderedFrames, TicksOf(CurrentCounter()), UsualFrameRate, m_renderedFrames});
    WaitForChange();
}

void AudioOutput::WaitForChange()
{
    const std::array<HANDLE, 2> events{m_wake.get(), m_deviceChanged.get()};
    const DWORD event =
        WaitForMultipleObjects(static_cast<DWORD>(events.size()), events.data(), FALSE, INFINITE);
    THROW_LAST_ERROR_IF(event == WAIT_FAILED);
    if (event == WAIT_OBJECT_0 + 1)
    {
        // Whoever goes on has to notice it as well.
        m_deviceChanged.SetEvent();
    }
}

void AudioOutput::Report(const OutputChange& change)
{
    if (m_state != change.state || change.isOtherDevice)
    {
        m_state = change.state;
        m_onChange(change);
    }
}

} // namespace slipway
