#include "Slipway.Core/Language/Language.h"

#include <algorithm>
#include <atomic>

#include <Windows.h>
#include <wil/result.h>

namespace slipway
{

namespace
{

// The first one applies until UseLanguage is called.
constexpr Language Languages[]{
    {LanguageId::English, L"en-US", L"English", &English},
    {LanguageId::Indonesian, L"id-ID", L"Bahasa Indonesia", &Indonesian},
    {LanguageId::Czech, L"cs-CZ", L"Čeština", &Czech},
    {LanguageId::German, L"de-DE", L"Deutsch", &German},
    {LanguageId::Spanish, L"es-ES", L"Español", &Spanish},
    {LanguageId::French, L"fr-FR", L"Français", &French},
    {LanguageId::Italian, L"it-IT", L"Italiano", &Italian},
    {LanguageId::Hungarian, L"hu-HU", L"Magyar", &Hungarian},
    {LanguageId::Dutch, L"nl-NL", L"Nederlands", &Dutch},
    {LanguageId::Norwegian, L"nb-NO", L"Norsk", &Norwegian},
    {LanguageId::Polish, L"pl-PL", L"Polski", &Polish},
    {LanguageId::Portuguese, L"pt-BR", L"Português (Brasil)", &Portuguese},
    {LanguageId::Romanian, L"ro-RO", L"Română", &Romanian},
    {LanguageId::Finnish, L"fi-FI", L"Suomi", &Finnish},
    {LanguageId::Swedish, L"sv-SE", L"Svenska", &Swedish},
    {LanguageId::Vietnamese, L"vi-VN", L"Tiếng Việt", &Vietnamese},
    {LanguageId::Turkish, L"tr-TR", L"Türkçe", &Turkish},
    {LanguageId::Russian, L"ru-RU", L"Русский", &Russian},
    {LanguageId::Ukrainian, L"uk-UA", L"Українська", &Ukrainian},
    {LanguageId::Chinese, L"zh-CN", L"简体中文", &Chinese},
    {LanguageId::Japanese, L"ja-JP", L"日本語", &Japanese},
    {LanguageId::Korean, L"ko-KR", L"한국어", &Korean},
};

// Global on purpose: the language belongs to the whole process, and nearly every class shows texts.
std::atomic<const Language*> g_current{&Languages[0]};

// Ignores the region: de-CH also gets German.
std::wstring_view WithoutRegion(std::wstring_view tag)
{
    return tag.substr(0, tag.find(L'-'));
}

} // namespace

std::span<const Language> AllLanguages() noexcept
{
    return Languages;
}

std::vector<std::wstring> WindowsLanguages()
{
    ULONG count = 0;
    ULONG length = 0;
    THROW_IF_WIN32_BOOL_FALSE(GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, nullptr, &length));
    std::wstring names(length, L'\0');
    THROW_IF_WIN32_BOOL_FALSE(GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, names.data(), &length));

    // One name after the other, each with a null character at the end.
    std::vector<std::wstring> languages;
    for (const wchar_t* name = names.c_str(); *name != L'\0'; name += languages.back().size() + 1)
    {
        languages.emplace_back(name);
    }
    return languages;
}

const Language& ChooseLanguage(std::wstring_view chosen, const std::vector<std::wstring>& preferred) noexcept
{
    if (const auto found = std::ranges::find(Languages, chosen, &Language::tag); found != std::end(Languages))
    {
        return *found;
    }
    const auto find = [](std::wstring_view tag) {
        return std::ranges::find_if(Languages, [&](const Language& language) {
            return WithoutRegion(language.tag) == WithoutRegion(tag);
        });
    };
    for (const std::wstring& tag : preferred)
    {
        if (const auto found = find(tag); found != std::end(Languages))
        {
            return *found;
        }
    }
    return *find(L"en");
}

void UseLanguage(const Language& language)
{
    // Windows expects a list that ends with an empty name.
    std::wstring list{language.tag};
    list.push_back(L'\0');
    THROW_IF_WIN32_BOOL_FALSE(SetProcessPreferredUILanguages(MUI_LANGUAGE_NAME, list.c_str(), nullptr));
    g_current = &language;
}

const Language& CurrentLanguage() noexcept
{
    return *g_current;
}

const Texts& CurrentTexts() noexcept
{
    return *CurrentLanguage().texts;
}

} // namespace slipway
