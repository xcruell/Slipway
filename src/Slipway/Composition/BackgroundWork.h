#pragma once

#include "Slipway/Composition/ErrorReporter.h"
#include "Slipway/Composition/UiThread.h"

namespace slipway
{

// Runs work on another thread, and then done with its result on the UI thread, where this has to be called.
// done does not run if stop was requested by then. An exception is reported with context, like that of a
// command.
template <typename Work, typename Done>
winrt::fire_and_forget RunInBackground(ErrorReporter& errors, const wchar_t* context, std::stop_token stop,
                                       Work work, Done done)
{
    // The parameters live as long as the coroutine, even if the caller is gone.
    const auto dispatcher = winrt::Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread();
    co_await winrt::resume_background();
    try
    {
        auto result = std::make_shared<decltype(work())>(work());
        PostToUiThread(dispatcher, [&errors, context, stop, done, result] {
            if (!stop.stop_requested())
            {
                errors.Guard(context, [&] { done(*result); });
            }
        });
    }
    catch (...)
    {
        PostToUiThread(dispatcher, [&errors, context, error = std::current_exception()] {
            errors.Guard(context, [&] { std::rethrow_exception(error); });
        });
    }
}

} // namespace slipway
