#include <CppUnitTest.h>

#include <wil/resource.h>

#include "Slipway.Core/Platform/ProgramRegistration.h"

using Microsoft::VisualStudio::CppUnitTestFramework::Assert;

namespace slipway::tests
{

TEST_CLASS(RegistrationTests)
{
public:
    TEST_METHOD(IsFoundOnlyWhileTheUserWantsIt)
    {
        // A name that no real program has.
        constexpr ProgramIdentity Program{L"SlipwayTest-Registration", L""};
        const auto cleanUp = wil::scope_exit([&] { Unregister(Program); });
        const std::filesystem::path file{LR"(C:\Prögramme mit Leerzeichen\SlipwayTest-Registration.exe)"};
        Assert::IsFalse(IsRegistered(Program, file));
        Assert::IsFalse(FindRegistered(Program).has_value());
        Register(Program, file);
        Assert::IsTrue(FindRegistered(Program) == file);
        Assert::IsTrue(IsRegistered(Program, file));
        // Another copy of the program takes its place.
        const std::filesystem::path other{LR"(D:\SlipwayTest-Registration.exe)"};
        Assert::IsFalse(IsRegistered(Program, other));
        Register(Program, other);
        Assert::IsTrue(IsRegistered(Program, other));
        Unregister(Program);
        Assert::IsFalse(IsRegistered(Program, other));
        // There is nothing left to remove.
        Unregister(Program);
    }
};

} // namespace slipway::tests
