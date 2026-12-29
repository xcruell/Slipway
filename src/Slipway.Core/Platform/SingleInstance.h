#pragma once

#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include <Windows.h>
#include <wil/resource.h>

namespace slipway
{

// Makes sure that a user has only one running instance. Every further start hands what it was started
// with over to the first one and ends. Belongs to a thread with a message loop.
class SingleInstance
{
public:
    // Runs on the thread of this object.
    using ReceivedAction = std::function<void(std::vector<std::wstring> message)>;
    // Is called inside a catch block.
    using UnexpectedErrorHandler = std::function<void()>;

    // name tells the program from all others and is the same for all of its versions.
    explicit SingleInstance(std::wstring name);
    ~SingleInstance();
    SingleInstance(const SingleInstance&) = delete;
    SingleInstance& operator=(const SingleInstance&) = delete;

    [[nodiscard]] bool IsFirst() const noexcept;
    // The process of the first instance. Empty for the first one itself, or if it cannot be reached.
    [[nodiscard]] std::optional<unsigned long> FirstProcess() const;

    // Whether message, any number of texts, has reached the first instance. If it cannot be reached, for
    // example because it runs as an administrator, this one has to go on by itself.
    [[nodiscard]] bool HandOver(std::span<const std::wstring> message) const;

    // Takes messages of later starts from now on.
    void Receive(ReceivedAction received, UnexpectedErrorHandler onUnexpectedError);

private:
    // Null if it cannot be reached.
    [[nodiscard]] HWND FindFirst() const;
    static LRESULT CALLBACK WindowProcedure(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) noexcept;

    std::wstring m_name;
    // Exists as long as an instance is running.
    wil::unique_mutex_nothrow m_running;
    bool m_isFirst{};
    // Set as soon as the first instance can receive messages.
    wil::unique_event_nothrow m_ready;
    ReceivedAction m_received;
    UnexpectedErrorHandler m_onUnexpectedError;
    // Invisible.
    wil::unique_hwnd m_window;
};

} // namespace slipway
