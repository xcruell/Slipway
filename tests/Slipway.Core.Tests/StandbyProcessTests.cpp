#include <format>
#include <future>
#include <string>

#include <Windows.h>
#include <CppUnitTest.h>

#include "Slipway.Core/Platform/StandbyProcess.h"
#include "Slipway.Core/Updates/StartOptions.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace slipway::tests
{

namespace
{

void PumpUntilReady(const std::future<bool>& result)
{
    while (result.wait_for(std::chrono::seconds{0}) != std::future_status::ready)
    {
        MSG message{};
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
        {
            DispatchMessageW(&message);
        }
        MsgWaitForMultipleObjects(0, nullptr, FALSE, 10, QS_ALLINPUT);
    }
}

} // namespace

TEST_CLASS(StandbyProcessTests)
{
public:
    TEST_METHOD(TheNextStartGetsTheWindow)
    {
        const std::wstring name = std::format(L"Slipway.Standby.{}", GetCurrentProcessId());
        const ProgramIdentity program{name.c_str(), L""};
        Assert::IsFalse(StandbyProcess::TakesOver(program));

        StandbyProcess standby{program, L"C:\\there is no such file"};
        int shown = 0;
        int ended = 0;
        Assert::IsTrue(standby.IsOnly());
        standby.Wait([&] { ++shown; }, [&] { ++ended; }, [] { Assert::Fail(L"Unexpected error"); });
        const StandbyProcess other{program, L"C:\\there is no such file"};
        Assert::IsFalse(other.IsOnly());

        const auto start = std::async(std::launch::async, [&] { return StandbyProcess::TakesOver(program); });
        PumpUntilReady(start);
        Assert::AreEqual(1, shown);
        Assert::AreEqual(0, ended);
    }

    TEST_METHOD(ItsOptionsSurviveTheCommandLine)
    {
        for (const StartOptions& options :
             {StartOptions{.isStandby = true}, StartOptions{.skipsStandby = true}})
        {
            const std::wstring line = L"\"C:\\Skerry.exe\" " + options.Arguments();
            const StartOptions parsed = StartOptions::Parse(line.c_str());
            Assert::AreEqual(options.isStandby, parsed.isStandby);
            Assert::AreEqual(options.skipsStandby, parsed.skipsStandby);
            Assert::IsTrue(parsed.opensWindow);
            Assert::IsFalse(parsed.BelongsToUpdate());
        }
        Assert::IsFalse(StartOptions::Parse(L"Skerry.exe").isStandby);
    }
};

} // namespace slipway::tests
