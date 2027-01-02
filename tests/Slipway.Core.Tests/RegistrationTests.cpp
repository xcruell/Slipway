#include <format>
#include <fstream>

#include <Windows.h>
#include <CppUnitTest.h>

#include <wil/registry.h>
#include <wil/resource.h>
#include <wil/stl.h>
#include <wil/win32_helpers.h>

#include "Slipway.Core/Platform/FileManager.h"
#include "Slipway.Core/Platform/FileTypeRegistration.h"
#include "Slipway.Core/Platform/ProgramRegistration.h"
#include "TestFolder.h"

using Microsoft::VisualStudio::CppUnitTestFramework::Assert;

namespace slipway::tests
{

namespace
{

// Nobody looks there, so that Windows never notices the types.
class TestRoot
{
public:
    TestRoot()
    {
        Clear();
    }
    ~TestRoot()
    {
        Clear();
    }
    TestRoot(const TestRoot&) = delete;
    TestRoot& operator=(const TestRoot&) = delete;

    [[nodiscard]] const std::wstring& Path() const
    {
        return m_path;
    }
    [[nodiscard]] std::optional<std::wstring> Text(const std::wstring& key,
                                                   const wchar_t* name = nullptr) const
    {
        return wil::reg::try_get_value_string(HKEY_CURRENT_USER, (m_path + L"\\" + key).c_str(), name);
    }
    void Set(const std::wstring& key, const wchar_t* name, const wchar_t* text) const
    {
        wil::reg::set_value_string(HKEY_CURRENT_USER, (m_path + L"\\" + key).c_str(), name, text);
    }
    [[nodiscard]] bool Has(const std::wstring& key) const
    {
        wil::unique_hkey handle;
        return RegOpenKeyExW(HKEY_CURRENT_USER, (m_path + L"\\" + key).c_str(), 0, KEY_READ, &handle) ==
               ERROR_SUCCESS;
    }

private:
    void Clear() const
    {
        RegDeleteTreeW(HKEY_CURRENT_USER, m_path.c_str());
    }

    std::wstring m_path{std::format(L"Software\\SlipwayTest-{}", GetCurrentProcessId())};
};

constexpr ProgramIdentity Editor{L"Editor", L""};
const std::filesystem::path EditorFile{LR"(C:\With space\Editor.exe)"};

std::vector<FileType> SomeTypes()
{
    return {{L"text", L"Text", LR"(C:\icons\text.ico)", {L"txt", L"text"}},
            {L"notes", L"Notes", LR"(C:\icons\notes.ico)", {L"md"}}};
}

} // namespace

TEST_CLASS(FileTypeRegistrationTests)
{
public:
    TEST_METHOD(WindowsLearnsEverythingAndForgetsItAgain)
    {
        const TestRoot root;
        // Of another program, and must survive.
        root.Set(LR"(Classes\.md\OpenWithProgids)", L"Other.md", L"");
        const FileTypeRegistration registration{Editor, EditorFile, root.Path()};
        Assert::IsFalse(registration.IsOn());

        registration.TurnOn(SomeTypes());
        Assert::IsTrue(registration.IsOn());
        Assert::AreEqual(std::wstring{LR"("C:\With space\Editor.exe" "%1")"},
                         root.Text(LR"(Classes\Editor.text\shell\open\command)").value());
        Assert::AreEqual(std::wstring{LR"(C:\icons\notes.ico)"},
                         root.Text(LR"(Classes\Editor.notes\DefaultIcon)").value());
        Assert::IsTrue(root.Text(LR"(Classes\.txt\OpenWithProgids)", L"Editor.text").has_value());
        Assert::AreEqual(std::wstring{L"Editor.notes"},
                         root.Text(LR"(Editor\Capabilities\FileAssociations)", L".md").value());
        Assert::AreEqual(root.Path() + LR"(\Editor\Capabilities)",
                         root.Text(L"RegisteredApplications", L"Editor").value());

        registration.TurnOff();
        Assert::IsFalse(registration.IsOn());
        for (const wchar_t* key : {LR"(Classes\.txt)", LR"(Classes\Editor.text)", LR"(Classes\Editor.notes)",
                                   LR"(Classes\Applications\Editor.exe)", L"Editor"})
        {
            Assert::IsFalse(root.Has(key), key);
        }
        Assert::IsTrue(root.Text(LR"(Classes\.md\OpenWithProgids)", L"Other.md").has_value());
        // There is nothing left to remove.
        registration.TurnOff();
    }

    TEST_METHOD(ANewVersionRenewsOnlyItsOwnRegistration)
    {
        const TestRoot root;
        const FileTypeRegistration registration{Editor, EditorFile, root.Path()};
        auto types = SomeTypes();
        // The user never turned it on.
        registration.Renew(types);
        Assert::IsFalse(registration.IsOn());

        registration.TurnOn(types);
        types.pop_back();
        types.front().extensions = {L"txt", L"log"};
        registration.Renew(types);
        Assert::IsTrue(root.Text(LR"(Classes\.log\OpenWithProgids)", L"Editor.text").has_value());
        Assert::IsFalse(root.Has(LR"(Classes\.text)"));
        Assert::IsFalse(root.Has(LR"(Classes\.md)"));
        Assert::IsFalse(root.Has(LR"(Classes\Editor.notes)"));

        // The registered copy does not exist any more, so this one takes its place.
        const FileTypeRegistration moved{Editor, LR"(D:\Editor.exe)", root.Path()};
        Assert::IsFalse(moved.IsOn());
        moved.Renew(types);
        Assert::IsTrue(moved.IsOn());
        Assert::IsFalse(registration.IsOn());
    }

    TEST_METHOD(AnotherCopyThatStillExistsKeepsItsRegistration)
    {
        const TestRoot root;
        const std::filesystem::path existing = wil::GetModuleFileNameW<std::wstring>();
        const FileTypeRegistration registration{Editor, existing, root.Path()};
        registration.TurnOn(SomeTypes());
        const FileTypeRegistration other{Editor, EditorFile, root.Path()};
        other.Renew(SomeTypes());
        Assert::IsTrue(registration.IsOn());
    }
};

TEST_CLASS(RegistrationTests)
{
public:
    TEST_METHOD(AProgramIsFoundOnlyWhileItsFileExists)
    {
        const TestFolder test;
        // A name that no real program has.
        constexpr ProgramIdentity Program{L"SlipwayTest-Sibling", L""};
        const auto cleanUp = wil::scope_exit([&] { Unregister(Program); });
        Assert::IsFalse(FindInstalled(Program).has_value());
        const auto file = test.Path() / L"SlipwayTest-Sibling.exe";
        Register(Program, file);
        Assert::IsFalse(FindInstalled(Program).has_value());
        std::ofstream{file} << "program";
        Assert::IsTrue(FindInstalled(Program) == file);
    }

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

TEST_CLASS(FileManagerTests)
{
public:
    TEST_METHOD(WithoutTheProgramWindowsShowsFolders)
    {
        const std::wstring name = std::format(L"SlipwayTest-{}", GetCurrentProcessId());
        const ProgramIdentity program{name.c_str(), L""};
        const FileManager manager{program};
        Assert::AreEqual(std::wstring{L"Windows Explorer"}, manager.Name());
        Assert::IsFalse(IsRegistered(program, wil::GetModuleFileNameW<std::wstring>()));

        const auto forget = wil::scope_exit([&] { Unregister(program); });
        Register(program, wil::GetModuleFileNameW<std::wstring>());
        Assert::AreEqual(name, manager.Name());
    }
};

} // namespace slipway::tests
