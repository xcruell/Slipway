#include <exception>
#include <filesystem>
#include <format>
#include <string>

#include <Windows.h>
#include <wil/result.h>

#include "Slipway.Core/Language/Language.h"
#include "Slipway.Core/Platform/EmbeddedProgram.h"
#include "Slipway.Core/Platform/ProgramFolders.h"
#include "Slipway.Core/Platform/ProgramStart.h"

// Turns the name that the project defines into a text.
#define SLIPWAY_WIDE_TEXT(name) L"" #name
#define SLIPWAY_WIDE_VALUE(name) SLIPWAY_WIDE_TEXT(name)

namespace
{

// The launcher never asks for updates, so it does not need the repository.
constexpr slipway::ProgramIdentity Identity{SLIPWAY_WIDE_VALUE(SLIPWAY_PROGRAM_NAME), L""};

// The old version has to end before the new one can replace it.
bool MayCloseOldVersion()
{
    return MessageBoxW(nullptr, slipway::CurrentTexts().closeForUpdate(Identity.name).c_str(), Identity.name,
                       MB_YESNO | MB_ICONQUESTION | MB_SETFOREGROUND) == IDYES;
}

// Empty if the program has been started, or the user does not want that any more.
std::wstring StartRealProgram(const std::wstring& arguments)
{
    using namespace slipway;

    UseLanguage(ChooseLanguage({}, WindowsLanguages()));
    if (const auto embedded = FindEmbeddedProgram())
    {
        const auto error = StartEmbeddedProgram(Identity, *embedded, arguments, MayCloseOldVersion);
        if (!error)
        {
            return {};
        }
        return error->kind == FileErrorKind::InUse ? CurrentTexts().updateBlocked(Identity.name)
                                                   : std::format(L"{}\n\n{}", error->Message(), error->path);
    }
    const auto program = ProgramDirectory() / AppFolderName / ProgramFileName(Identity);
    // Relative paths in the arguments belong to the folder in which the user started this one.
    const auto error = StartProgram(program, arguments, StartFolder::Current);
    if (!error)
    {
        return {};
    }
    // Usually because somebody started this program from within the zip file.
    return error->kind == FileErrorKind::NotFound
               ? CurrentTexts().programMissing(Identity.name, program.wstring(), ProgramFileName(Identity))
               : error->Message();
}

int ShowError(const std::wstring& message)
{
    // If not even this works, nothing is left to try.
    static_cast<void>(MessageBoxW(nullptr, message.c_str(), Identity.name, MB_OK | MB_ICONERROR));
    return EXIT_FAILURE;
}

} // namespace

// Lies next to the folder app and starts the real program in there. As a single program, it contains that
// folder and installs it before the first start.
int WINAPI wWinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ PWSTR arguments, _In_ int)
{
    try
    {
        const std::wstring message = StartRealProgram(arguments);
        return message.empty() ? EXIT_SUCCESS : ShowError(message);
    }
    catch (const wil::ResultException& error)
    {
        return ShowError(slipway::CurrentTexts().windowsError(
            std::format(L"0x{:08X}", static_cast<uint32_t>(error.GetErrorCode()))));
    }
    catch (const std::exception&)
    {
        return ShowError(slipway::CurrentTexts().unknownError());
    }
}
