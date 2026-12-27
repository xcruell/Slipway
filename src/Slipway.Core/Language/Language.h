#pragma once

#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "Slipway.Core/Language/Texts.h"

namespace slipway
{

enum class LanguageId
{
    English,
    German,
    Spanish,
    French,
    Italian,
    Portuguese,
    Russian,
    Chinese,
    Japanese,
    Korean,
    Polish,
    Dutch,
    Turkish,
    Ukrainian,
    Swedish,
    Czech,
    Norwegian,
    Finnish,
    Romanian,
    Indonesian,
    Vietnamese,
    Hungarian,
};

struct Language
{
    // For the texts of the program itself.
    LanguageId id;
    // As Windows names it, for example "de-DE". Also stands in the settings file, and names its flag.
    const wchar_t* tag;
    // In the language itself.
    const wchar_t* name;
    const Texts* texts;
};

// English first, then sorted by the names, those in other scripts last.
[[nodiscard]] std::span<const Language> AllLanguages() noexcept;

// The languages of the Windows user interface, most preferred first.
[[nodiscard]] std::vector<std::wstring> WindowsLanguages();

// The language with the tag chosen. If there is none, the first of preferred that Slipway speaks, or English.
[[nodiscard]] const Language& ChooseLanguage(std::wstring_view chosen,
                                             const std::vector<std::wstring>& preferred) noexcept;

// Applies to the whole process, also to dialogs of Windows and WinUI. Texts that are already on
// the screen do not change.
void UseLanguage(const Language& language);

// The language of UseLanguage, before that English.
[[nodiscard]] const Language& CurrentLanguage() noexcept;

// The texts of Slipway. A program has its own ones besides.
[[nodiscard]] const Texts& CurrentTexts() noexcept;

} // namespace slipway
