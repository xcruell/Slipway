#pragma once

#include "Slipway.Core/Platform/FileTypeRegistration.h"
#include "Slipway.Core/Platform/ProgramFolders.h"
#include "Slipway/Composition/UserSettings.h"
#include "Slipway/Controls/CollapsibleSections.h"
#include "Slipway/Controls/Dialog.h"
#include "Slipway/Controls/WheelScrolling.h"
#include "Slipway/Controls/Slipway.TopicsPage.xaml.h"
#include "Slipway/Themes/IconProvider.h"
#include "Slipway/Updates/UpdateViewModel.h"

namespace slipway
{

using TopicsPage = winrt::Slipway::implementation::TopicsPage;

// changed runs after the user has chosen another language.
void AddLanguageCard(TopicsPage& page, CollapsibleSections& sections, UserSettings& settings,
                     IconProvider& icons, ErrorReporter& errors, std::function<void()> changed);

void AddScrollingCard(TopicsPage& page, CollapsibleSections& sections, WheelScrolling& scrolling,
                      ErrorReporter& errors);

struct AboutProgram
{
    ProgramIdentity program;
    std::wstring version;
    const wchar_t* author;
    IconName logo;
    // Whose icons and other works the program contains.
    const wchar_t* credits;
    std::function<void()> openLicenses;
};
void AddAboutCard(TopicsPage& page, CollapsibleSections& sections, const AboutProgram& about,
                  IconProvider& icons, ErrorReporter& errors);

// Lets the user decide whether other programs can offer to open files with this one.
void AddOtherProgramsCard(TopicsPage& page, CollapsibleSections& sections, const ProgramIdentity& program,
                          ErrorReporter& errors);

// Lets the user decide whether Windows offers the program for its files.
void AddFileTypesCard(TopicsPage& page, CollapsibleSections& sections, const ProgramIdentity& program,
                      std::vector<FileType> types, ErrorReporter& errors);

// Whether the program keeps a process for the next start. The program has to provide it, see StandbyProcess.
void AddStandbySwitch(winrt::Microsoft::UI::Xaml::Controls::StackPanel const& card,
                      const ProgramIdentity& program, UserSettings& settings, ErrorReporter& errors);

// Also leads to what is new in this version. closeProgram runs when a new version waits for this one to end.
void AddUpdateCard(TopicsPage& page, CollapsibleSections& sections, UpdateViewModel& updates,
                   DialogQueue& dialogs, WheelScrolling& scrolling, ErrorReporter& errors,
                   std::function<void()> closeProgram);

} // namespace slipway
