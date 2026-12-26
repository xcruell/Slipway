#pragma once

namespace slipway
{

// TryEnqueue fails only after the window has closed. The action is not needed any more then.
template <typename Action>
void PostToUiThread(winrt::Microsoft::UI::Dispatching::DispatcherQueue const& dispatcher, Action&& action)
{
    static_cast<void>(dispatcher.TryEnqueue(std::forward<Action>(action)));
}

} // namespace slipway
