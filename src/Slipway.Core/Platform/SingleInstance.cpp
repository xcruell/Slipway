#include "Slipway.Core/Platform/SingleInstance.h"

#include <string_view>
#include <utility>

#include <wil/result.h>

namespace slipway
{

namespace
{

// Tells our messages from those of other programs.
constexpr ULONG_PTR MessageKind = 0x534C4950;
// Starting the first instance takes a moment. Whoever waits longer opens a window of their own.
constexpr DWORD LongestWait = 5000;

// Every text in joined ends with a zero.
std::vector<std::wstring> Split(std::wstring_view joined)
{
    std::vector<std::wstring> texts;
    while (!joined.empty())
    {
        texts.emplace_back(joined.substr(0, joined.find(L'\0')));
        joined.remove_prefix(texts.back().size() + 1);
    }
    return texts;
}

} // namespace

SingleInstance::SingleInstance(std::wstring name) : m_name{std::move(name)}
{
    // Only for this session, so that every user has their own instance.
    const std::wstring running = L"Local\\" + m_name + L".Running";
    SetLastError(ERROR_SUCCESS);
    m_running.reset(CreateMutexW(nullptr, FALSE, running.c_str()));
    // An instance of an administrator denies access, but it is there.
    m_isFirst = m_running && GetLastError() != ERROR_ALREADY_EXISTS;
    THROW_LAST_ERROR_IF(!m_running && GetLastError() != ERROR_ACCESS_DENIED);

    const std::wstring ready = L"Local\\" + m_name + L".Ready";
    m_ready.reset(CreateEventW(nullptr, TRUE, FALSE, ready.c_str()));
    THROW_LAST_ERROR_IF(!m_ready && GetLastError() != ERROR_ACCESS_DENIED);
}

SingleInstance::~SingleInstance()
{
    if (m_window)
    {
        // Another instance may still have the event open.
        m_ready.ResetEvent();
    }
}

bool SingleInstance::IsFirst() const noexcept
{
    return m_isFirst;
}

HWND SingleInstance::FindFirst() const
{
    if (m_isFirst || !m_ready || WaitForSingleObject(m_ready.get(), LongestWait) != WAIT_OBJECT_0)
    {
        return nullptr;
    }
    return FindWindowExW(HWND_MESSAGE, nullptr, m_name.c_str(), nullptr);
}

std::optional<unsigned long> SingleInstance::FirstProcess() const
{
    DWORD process = 0;
    const HWND window = FindFirst();
    return window && GetWindowThreadProcessId(window, &process) != 0 ? std::optional{process} : std::nullopt;
}

bool SingleInstance::HandOver(std::span<const std::wstring> message) const
{
    const HWND window = FindFirst();
    DWORD process = 0;
    if (!window || GetWindowThreadProcessId(window, &process) == 0)
    {
        return false;
    }
    // Only the program that the user has just started may bring another one to the front. Without the right,
    // its button in the taskbar flashes.
    AllowSetForegroundWindow(process);
    // Every text ends with a zero.
    std::wstring joined;
    for (const std::wstring& text : message)
    {
        joined.append(text.c_str(), text.size() + 1);
    }
    COPYDATASTRUCT data{MessageKind, static_cast<DWORD>(joined.size() * sizeof(wchar_t)), joined.data()};
    DWORD_PTR answer = 0;
    return SendMessageTimeoutW(window, WM_COPYDATA, 0, reinterpret_cast<LPARAM>(&data), SMTO_ABORTIFHUNG,
                               LongestWait, &answer) != 0 &&
           answer == TRUE;
}

void SingleInstance::Receive(ReceivedAction received, UnexpectedErrorHandler onUnexpectedError)
{
    m_received = std::move(received);
    m_onUnexpectedError = std::move(onUnexpectedError);
    if (!m_isFirst)
    {
        // Could not reach the first one, and must not take its messages.
        return;
    }
    const HINSTANCE instance = GetModuleHandleW(nullptr);
    const WNDCLASSEXW windowClass{.cbSize = sizeof(WNDCLASSEXW),
                                  .lpfnWndProc = &SingleInstance::WindowProcedure,
                                  .hInstance = instance,
                                  .lpszClassName = m_name.c_str()};
    THROW_LAST_ERROR_IF(RegisterClassExW(&windowClass) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS);
    m_window.reset(
        CreateWindowExW(0, m_name.c_str(), nullptr, 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, instance, nullptr));
    THROW_LAST_ERROR_IF(!m_window);
    SetLastError(ERROR_SUCCESS);
    THROW_LAST_ERROR_IF(SetWindowLongPtrW(m_window.get(), GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this)) ==
                            0 &&
                        GetLastError() != ERROR_SUCCESS);
    m_ready.SetEvent();
}

LRESULT CALLBACK SingleInstance::WindowProcedure(HWND hwnd, UINT message, WPARAM wParam,
                                                 LPARAM lParam) noexcept
{
    const auto self = reinterpret_cast<SingleInstance*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (message != WM_COPYDATA || !self)
    {
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
    const auto& data = *reinterpret_cast<const COPYDATASTRUCT*>(lParam);
    const std::wstring_view joined{static_cast<const wchar_t*>(data.lpData),
                                   data.lpData ? data.cbData / sizeof(wchar_t) : 0};
    if (data.dwData != MessageKind || data.cbData % sizeof(wchar_t) != 0 ||
        (!joined.empty() && joined.back() != L'\0'))
    {
        return FALSE;
    }
    try
    {
        self->m_received(Split(joined));
        return TRUE;
    }
    catch (...)
    {
        self->m_onUnexpectedError();
        return FALSE;
    }
}

} // namespace slipway
