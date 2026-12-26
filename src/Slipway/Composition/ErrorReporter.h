#pragma once

#include "Slipway.Core/Platform/Logger.h"

namespace slipway
{

// Text and error code of the exception that is being handled. Call only inside a catch block.
[[nodiscard]] std::wstring DescribeCurrentException();

// The boundary for unexpected errors: writes them to the log and shows them to the user.
class ErrorReporter
{
public:
    ErrorReporter(Logger& logger, const ProgramIdentity& program) noexcept;
    ErrorReporter(const ErrorReporter&) = delete;
    ErrorReporter& operator=(const ErrorReporter&) = delete;

    // context names the failed operation in English, for the log.
    void Report(std::wstring_view context, std::wstring_view description) noexcept;

    // Only writes to the log. For errors that cost nothing but decoration, where a message would disturb.
    void Log(std::wstring_view context, std::wstring_view description);

    // Call only inside a catch block.
    void ReportCurrentException(std::wstring_view context) noexcept;

    // Runs a UI command or event handler. No exception leaves this function.
    template <typename Function> void Guard(std::wstring_view context, Function&& function) noexcept
    {
        try
        {
            std::forward<Function>(function)();
        }
        catch (...)
        {
            ReportCurrentException(context);
        }
    }

    // An event handler that is guarded, and does nothing once its view is gone.
    template <typename View, typename Function>
    [[nodiscard]] auto Handler(winrt::weak_ref<View> weakView, const wchar_t* context, Function function)
    {
        return [this, weakView = std::move(weakView), context,
                function = std::move(function)](auto const& sender, auto const& args) {
            if (const auto view = weakView.get())
            {
                Guard(context, [&] { function(*view, sender, args); });
            }
        };
    }

    // Shows the error without logging it. Only for errors that happen before the log exists.
    static void ShowMessage(const ProgramIdentity& program, std::wstring_view context,
                            std::wstring_view description);

private:
    Logger& m_logger;
    const ProgramIdentity& m_program;
    std::atomic_flag m_isShowingMessage;
};

} // namespace slipway
