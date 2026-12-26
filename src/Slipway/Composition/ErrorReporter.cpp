#include "pch.h"
#include "Slipway/Composition/ErrorReporter.h"

#include "Slipway.Core/Language/Language.h"

namespace slipway
{

std::wstring DescribeCurrentException()
{
    try
    {
        throw;
    }
    catch (const winrt::hresult_error& error)
    {
        return std::format(L"{} (0x{:08X})", std::wstring_view{error.message()},
                           static_cast<uint32_t>(error.code().value));
    }
    catch (const std::exception& error)
    {
        // Also covers wil::ResultException, whose text contains the error code and the source location.
        return std::wstring{winrt::to_hstring(error.what())};
    }
    catch (...)
    {
        return CurrentTexts().unknownError();
    }
}

ErrorReporter::ErrorReporter(Logger& logger, const ProgramIdentity& program) noexcept
    : m_logger{logger}, m_program{program}
{
}

void ErrorReporter::Report(std::wstring_view context, std::wstring_view description) noexcept
{
    // noexcept on purpose: if even reporting fails, ending the program is better than hiding the error.
    std::wstring message{description};
    try
    {
        m_logger.Write(LogLevel::Error, context, description);
        message += L"\n\n" + CurrentTexts().logFile(m_logger.FilePath().wstring());
    }
    catch (const wil::ResultException& error)
    {
        message += L"\n\n" + CurrentTexts().logFailed(
                                 std::format(L"0x{:08X}", static_cast<uint32_t>(error.GetErrorCode())));
    }

    // While the message is open, other threads may fail as well. Those errors are only logged, otherwise
    // messages would pile up endlessly.
    if (!m_isShowingMessage.test_and_set())
    {
        const auto reset = wil::scope_exit([this] { m_isShowingMessage.clear(); });
        ShowMessage(m_program, context, message);
    }
}

void ErrorReporter::Log(std::wstring_view context, std::wstring_view description)
{
    m_logger.Write(LogLevel::Error, context, description);
}

void ErrorReporter::ReportCurrentException(std::wstring_view context) noexcept
{
    Report(context, DescribeCurrentException());
}

void ErrorReporter::ShowMessage(const ProgramIdentity& program, std::wstring_view context,
                                std::wstring_view description)
{
    const std::wstring text = std::format(L"{}\n\n{}", CurrentTexts().errorOccurred(context), description);
    // On a thread of its own, because a message handles window messages while it is open. Errors also happen
    // in the middle of a layout, where XAML must not be entered again.
    std::jthread{[&text, &program] {
        THROW_LAST_ERROR_IF(
            MessageBoxW(nullptr, text.c_str(), program.name, MB_OK | MB_ICONERROR | MB_SETFOREGROUND) == 0);
    }}.join();
}

} // namespace slipway
