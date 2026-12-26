#include "pch.h"
#include "Slipway/Controls/UnsavedChanges.h"

#include "Slipway.Core/Language/Language.h"
#include "Slipway/Controls/StyledElements.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

void AskAboutUnsavedChanges(FrameworkElement const& owner, std::wstring_view name, std::function<void()> save,
                            std::function<void()> discard, DialogQueue& dialogs)
{
    const Texts& texts = CurrentTexts();
    const auto dialog =
        BuildDialog(owner, texts.saveChanges(), CreateText(texts.changesGetLost(name), L"FormTextStyle"));
    dialog.PrimaryButtonText(texts.save());
    dialog.SecondaryButtonText(texts.doNotSave());
    dialog.CloseButtonText(texts.cancel());
    dialogs.Show(dialog, [save = std::move(save), discard = std::move(discard)](ContentDialogResult chosen) {
        if (chosen == ContentDialogResult::Primary)
        {
            save();
        }
        else if (chosen == ContentDialogResult::Secondary)
        {
            discard();
        }
    });
}

} // namespace slipway
