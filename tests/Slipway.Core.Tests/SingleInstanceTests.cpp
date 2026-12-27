#include <format>
#include <future>
#include <string>
#include <vector>

#include <Windows.h>
#include <CppUnitTest.h>

#include "Slipway.Core/Platform/SingleInstance.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace slipway::tests
{

namespace
{

// Runs the message loop of this thread until isDone.
template <typename Condition> void PumpUntil(Condition isDone)
{
    while (!isDone())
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

TEST_CLASS(SingleInstanceTests)
{
public:
    TEST_METHOD(HandsOverToTheFirstInstance)
    {
        const std::wstring name = std::format(L"Slipway.Test.{}", GetCurrentProcessId());
        const std::vector<std::wstring> sent{L"0", L"C:\\Größe.txt", L"", L"two\nlines"};
        SingleInstance first{name};
        Assert::IsFalse(first.HandOver(std::vector<std::wstring>{L"to itself"}));
        // Starts before the first one can receive, and has to wait.
        auto second = std::async(std::launch::async, [&] { return SingleInstance{name}.HandOver(sent); });
        std::vector<std::wstring> received;
        first.Receive([&](std::vector<std::wstring> message) { received = std::move(message); },
                      [] { Assert::Fail(L"Unexpected error"); });
        PumpUntil([&] { return second.wait_for(std::chrono::seconds{0}) == std::future_status::ready; });
        Assert::IsTrue(second.get());
        Assert::IsTrue(sent == received);
    }

    TEST_METHOD(ReportsAFailedHandOver)
    {
        const std::wstring name = std::format(L"Slipway.Failing.{}", GetCurrentProcessId());
        SingleInstance first{name};
        bool isReported = false;
        first.Receive([](const std::vector<std::wstring>&) { throw std::exception{"failed"}; },
                      [&] { isReported = true; });
        auto second = std::async(std::launch::async, [&] {
            return SingleInstance{name}.HandOver(std::vector<std::wstring>{L"0"});
        });
        PumpUntil([&] { return second.wait_for(std::chrono::seconds{0}) == std::future_status::ready; });
        Assert::IsFalse(second.get());
        Assert::IsTrue(isReported);
    }
};

} // namespace slipway::tests
