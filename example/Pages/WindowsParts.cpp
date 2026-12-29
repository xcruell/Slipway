#include "pch.h"
#include "Pages/Pages.h"

#include "Slipway.Core/Domain/FileSize.h"
#include "Slipway/Controls/SettingsCard.h"

namespace example
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

void ShowWindowsParts(Panel const& page, Services& services)
{
    const auto card = slipway::AddCard(page, services.sections, L"Files and folders", L"example.files");
    const auto chosen = slipway::AddHint(card, L"Shows what was chosen. No file is read or changed.");
    const auto show = [chosen](const std::wstring& path) { chosen.Text(path); };
    slipway::AddButton(card, L"Choose a file", services.errors,
                       [&services, show] { services.chooser.ChooseFile({}, show); });
    slipway::AddButton(card, L"Choose several files", services.errors, [&services, chosen] {
        services.chooser.ChooseFiles({}, [chosen](const std::vector<std::wstring>& paths) {
            chosen.Text(std::format(L"{} files", paths.size()));
        });
    });
    slipway::AddButton(card, L"Choose a folder", services.errors,
                       [&services, show] { services.chooser.ChooseFolder(show); });
    slipway::AddButton(card, L"Choose an image", services.errors,
                       [&services, show] { services.chooser.ChooseFile(slipway::ImageEndings(), show); });
    slipway::AddButton(card, L"Choose where to save", services.errors, [&services, show] {
        services.chooser.ChooseSavePath({.endings = {L".txt"}, .name = L"Notes.txt"}, show);
    });

    const auto system = slipway::AddCard(page, services.sections, L"This computer", L"example.system");
    slipway::AddHint(system, std::format(L"Windows build {}", services.platform.WindowsBuild()));
    constexpr uint64_t Size = 1'234'567'890;
    slipway::AddHint(system, std::format(L"{} bytes are {}.", Size, slipway::FormatSize(Size)));
}

} // namespace example
