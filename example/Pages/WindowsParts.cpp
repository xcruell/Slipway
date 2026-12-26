#include "pch.h"
#include "Pages/Pages.h"

#include <shellapi.h>

#include "Slipway.Core/Domain/FileSize.h"
#include "Slipway/Composition/UiThread.h"
#include "Slipway/Controls/SettingsCard.h"

namespace example
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

void OpenWithWindows(const std::wstring& target)
{
    // Values up to 32 are errors.
    const auto result = reinterpret_cast<INT_PTR>(
        ShellExecuteW(nullptr, nullptr, target.c_str(), nullptr, nullptr, SW_SHOWNORMAL));
    THROW_HR_IF(E_FAIL, result <= 32);
}

void ShowWindowsParts(Panel const& page, Services& services)
{
    const auto card = slipway::AddCard(page, services.sections, L"Files and folders", L"example.files");
    const auto chosen = slipway::AddHint(card, L"The dialogs of Windows. Nothing is read or changed.");
    const auto dispatcher = page.DispatcherQueue();
    const auto add = [&](const wchar_t* name, slipway::ChoiceKind kind) {
        slipway::AddButton(card, name, services.errors, [&services, chosen, dispatcher, kind] {
            services.chooser.Choose(kind, [chosen, dispatcher](std::wstring path) {
                slipway::PostToUiThread(dispatcher, [chosen, path = std::move(path)] { chosen.Text(path); });
            });
        });
    };
    add(L"Choose a file", slipway::ChoiceKind::AnyFile);
    add(L"Choose a folder", slipway::ChoiceKind::Folder);
    add(L"Choose an image", slipway::ChoiceKind::Image);

    const auto system = slipway::AddCard(page, services.sections, L"This computer", L"example.system");
    slipway::AddHint(system, std::format(L"Windows build {}", services.platform.WindowsBuild()));
    constexpr uint64_t Size = 1'234'567'890;
    slipway::AddHint(system, std::format(L"{} bytes are {}.", Size, slipway::FormatSize(Size)));
}

} // namespace example
