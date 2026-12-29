#include "pch.h"
#include "Slipway/Files/SpecialFolders.h"

#include "Slipway.Core/Language/Language.h"

namespace slipway
{

std::wstring NameOf(SpecialFolder folder)
{
    const Texts& texts = CurrentTexts();
    switch (folder)
    {
    case SpecialFolder::Home:
        return UserDirectory().filename();
    case SpecialFolder::Desktop:
        return texts.desktop();
    case SpecialFolder::Documents:
        return texts.documents();
    case SpecialFolder::Downloads:
        return texts.downloads();
    case SpecialFolder::Music:
        return texts.music();
    case SpecialFolder::Pictures:
        return texts.pictures();
    case SpecialFolder::Videos:
        return texts.videos();
    }
    FAIL_FAST();
}

IconName IconOf(SpecialFolder folder)
{
    switch (folder)
    {
    case SpecialFolder::Home:
        return Icon::Home;
    case SpecialFolder::Desktop:
        return Icon::Desktop;
    case SpecialFolder::Documents:
        return Icon::Documents;
    case SpecialFolder::Downloads:
        return Icon::Downloads;
    case SpecialFolder::Music:
        return Icon::Music;
    case SpecialFolder::Pictures:
        return Icon::Pictures;
    case SpecialFolder::Videos:
        return Icon::Videos;
    }
    FAIL_FAST();
}

} // namespace slipway
