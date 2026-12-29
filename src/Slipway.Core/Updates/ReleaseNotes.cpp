#include "Slipway.Core/Updates/ReleaseNotes.h"

#include <fstream>
#include <iterator>

#include <wil/result.h>

#include "Slipway.Core/Platform/ProgramFolders.h"
#include "Slipway.Core/Platform/Utf8.h"

namespace slipway
{

namespace
{

constexpr std::wstring_view VersionMark = L"# ";
constexpr std::wstring_view ChangeMark = L"- ";
constexpr std::wstring_view ContinuationMark = L"  ";

void AddLine(std::vector<ReleaseNotes>& notes, std::wstring_view line)
{
    if (line.empty())
    {
        return;
    }
    if (line.starts_with(VersionMark))
    {
        const auto version = VersionNumber::Parse(line.substr(VersionMark.size()));
        THROW_HR_IF(E_INVALIDARG, !version);
        notes.push_back({*version, {}});
        return;
    }
    THROW_HR_IF(E_INVALIDARG, notes.empty());
    auto& changes = notes.back().changes;
    if (line.starts_with(ChangeMark))
    {
        changes.emplace_back(line.substr(ChangeMark.size()));
        return;
    }
    THROW_HR_IF(E_INVALIDARG, !line.starts_with(ContinuationMark) || changes.empty());
    changes.back() += L' ';
    changes.back() += line.substr(ContinuationMark.size());
}

} // namespace

std::vector<ReleaseNotes> ParseReleaseNotes(std::wstring_view text)
{
    std::vector<ReleaseNotes> notes;
    while (!text.empty())
    {
        const size_t end = std::min(text.find(L'\n'), text.size());
        std::wstring_view line = text.substr(0, end);
        if (line.ends_with(L'\r'))
        {
            line.remove_suffix(1);
        }
        AddLine(notes, line);
        text.remove_prefix(std::min(end + 1, text.size()));
    }
    return notes;
}

std::vector<ReleaseNotes> ReadReleaseNotes(const std::filesystem::path& folder, std::wstring_view languageTag)
{
    const auto fileFor = [&folder](std::wstring_view tag) {
        return folder / (std::wstring{tag.substr(0, tag.find(L'-'))} + L".md");
    };
    std::filesystem::path path = fileFor(languageTag);
    if (!std::filesystem::exists(path))
    {
        path = fileFor(L"en");
    }
    if (!std::filesystem::exists(path))
    {
        return {};
    }
    std::ifstream file{path, std::ios::binary};
    const std::string bytes{std::istreambuf_iterator<char>{file}, {}};
    THROW_HR_IF(E_FAIL, !file.good() && !file.eof());
    const auto text = FromUtf8(bytes);
    THROW_HR_IF(E_INVALIDARG, !text);
    return ParseReleaseNotes(*text);
}

std::filesystem::path ReleaseNotesDirectory()
{
    return ProgramDirectory() / L"assets" / L"whats-new";
}

bool IsNewToUser(std::wstring_view seen, std::wstring_view current, bool isFirstStart)
{
    const auto now = VersionNumber::Parse(current);
    THROW_HR_IF(E_INVALIDARG, !now);
    const auto before = VersionNumber::Parse(seen);
    return !isFirstStart && (!before || *before < *now);
}

} // namespace slipway
