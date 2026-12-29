#include "pch.h"
#include "Slipway/Commands/PressedKeys.h"

namespace slipway
{

bool IsKeyDown(winrt::Windows::System::VirtualKey key)
{
    using winrt::Windows::UI::Core::CoreVirtualKeyStates;
    const auto state = winrt::Microsoft::UI::Input::InputKeyboardSource::GetKeyStateForCurrentThread(key);
    return (state & CoreVirtualKeyStates::Down) == CoreVirtualKeyStates::Down;
}

} // namespace slipway
