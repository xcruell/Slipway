#pragma once

#include "Slipway/Controls/Dialog.h"

namespace slipway
{

// Asks what to do with changes to name that are not saved yet. Runs save or discard, or nothing if the user
// cancels. save has to go on with closing itself once it has succeeded.
void AskAboutUnsavedChanges(winrt::Microsoft::UI::Xaml::FrameworkElement const& owner, std::wstring_view name,
                            std::function<void()> save, std::function<void()> discard, DialogQueue& dialogs);

} // namespace slipway
