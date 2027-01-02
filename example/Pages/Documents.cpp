#include "pch.h"
#include "Pages/Pages.h"

#include "Slipway.Core/Domain/TabGroups.h"
#include "Slipway/Composition/UiThread.h"
#include "Slipway/Controls/SettingsCard.h"
#include "Slipway/Controls/StartPage.h"
#include "Slipway/Controls/StyledElements.h"
#include "Slipway/Controls/TabStrip.h"
#include "Slipway/Controls/UnsavedChanges.h"

namespace example
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

namespace
{

constexpr const wchar_t* ErrorContext = L"Documents";

// A tiny editor. Belongs to the handlers of its elements.
class Editor : public std::enable_shared_from_this<Editor>
{
public:
    explicit Editor(Services& services) : m_services{services} {}

    void AddTo(Panel const& card)
    {
        const std::weak_ptr weakSelf = weak_from_this();
        const auto withSelf = [weakSelf](auto action) {
            return [weakSelf, action](auto... values) {
                if (const auto self = weakSelf.lock())
                {
                    action(*self, values...);
                }
            };
        };
        if (m_services.documents.All().empty())
        {
            AddDocument();
            m_services.documents.Active()->isGrouped = true;
            AddDocument();
            m_services.documents.Active()->isGrouped = true;
            AddDocument();
        }
        m_strip = std::make_unique<slipway::TabStrip>(
            slipway::TabStrip::Actions{.activate = withSelf([](Editor& self, size_t tab) {
                                           self.m_services.documents.Activate(
                                               self.m_services.documents.All()[tab]);
                                           self.Show();
                                       }),
                                       .close = withSelf([](Editor& self, size_t tab) { self.Close(tab); }),
                                       .openNew = withSelf([](Editor& self) {
                                           self.AddDocument();
                                           self.Show();
                                       }),
                                       .move = withSelf([](Editor& self, size_t tab, size_t place) {
                                           self.m_services.documents.Move(tab, place);
                                           self.Show();
                                       }),
                                       .moved = withSelf([](Editor& self, size_t tab) { self.Settle(tab); }),
                                       .toggleGroup = withSelf([](Editor& self, size_t) {
                                           bool& isCollapsed = self.m_services.isGroupCollapsed;
                                           isCollapsed = !isCollapsed;
                                           self.Show();
                                       }),
                                       .showGroupMenu = [](size_t, auto&&, auto&&) {}},
            m_services.icons, m_services.errors);
        card.Children().Append(m_strip->Element());
        m_text = slipway::AddField(card, L"Text", {});
        m_text.TextChanged([self = shared_from_this()](auto&&, auto&&) {
            self->m_services.errors.Guard(ErrorContext, [&] { self->TakeText(); });
        });
        Show();
    }

private:
    void Settle(size_t tab)
    {
        const auto& documents = m_services.documents.All();
        std::vector<int> groups;
        for (const auto& document : documents)
        {
            groups.push_back(document->isGrouped ? 1 : slipway::TabGroup::None);
        }
        documents[tab]->isGrouped = slipway::GroupAfterDrag(groups, tab) != slipway::TabGroup::None;
        Show();
    }

    void AddDocument()
    {
        auto& documents = m_services.documents;
        const auto document =
            std::make_shared<Document>(std::format(L"Text {}", ++m_services.createdDocuments));
        documents.Add(document);
        documents.Activate(document);
    }

    void TakeText()
    {
        Document& document = *m_services.documents.Active();
        if (document.text != m_text.Text())
        {
            document.text = m_text.Text();
            document.isChanged = true;
            Show();
        }
    }

    void Close(size_t tab)
    {
        const auto document = m_services.documents.All()[tab];
        const auto remove = [self = shared_from_this(), document] {
            self->m_services.documents.Remove(document);
            if (self->m_services.documents.All().empty())
            {
                self->AddDocument();
            }
            self->Show();
        };
        if (document->isChanged)
        {
            slipway::AskAboutUnsavedChanges(m_text, document->name, remove, remove, m_services.dialogs);
        }
        else
        {
            remove();
        }
    }

    void Show()
    {
        const auto& documents = m_services.documents;
        std::vector<slipway::TabHeader> tabs;
        for (const auto& document : documents.All())
        {
            tabs.push_back({.name = document->name,
                            .toolTip = document->name,
                            .icon = m_services.icons.Get(Icon::Edit),
                            .state = document == documents.Active() ? slipway::TabState::Active
                                                                    : slipway::TabState::Inactive,
                            .hasUnsavedChanges = document->isChanged,
                            .group = document->isGrouped ? std::optional<size_t>{0} : std::nullopt});
        }
        std::vector<slipway::TabGroupHeader> groups;
        if (std::ranges::any_of(documents.All(), [](const auto& document) { return document->isGrouped; }))
        {
            groups.push_back(
                {.name = L"Group", .color = 0x9A6BF5, .isCollapsed = m_services.isGroupCollapsed});
        }
        m_strip->Show(tabs, groups);
        if (m_text.Text() != documents.Active()->text)
        {
            m_text.Text(documents.Active()->text);
        }
    }

    Services& m_services;
    std::unique_ptr<slipway::TabStrip> m_strip;
    TextBox m_text{nullptr};
};

void ShowRecentFiles(StackPanel const& list, Services& services)
{
    list.Children().Clear();
    for (const std::wstring& path : services.recentFiles.All())
    {
        list.Children().Append(slipway::CreateText(path, L"SettingsTextStyle"));
    }
    if (services.recentFiles.All().empty())
    {
        list.Children().Append(slipway::CreateText(L"No files yet", L"SettingsTextStyle"));
    }
}

void AddRecentFiles(Panel const& page, Services& services)
{
    const auto card = slipway::AddCard(page, services.sections, L"Recent files", L"example.recent");
    const StackPanel list;
    ShowRecentFiles(list, services);
    card.Children().Append(list);
    slipway::AddButton(card, L"Choose an image", services.errors, [list = winrt::make_weak(list), &services] {
        services.chooser.ChooseFile(slipway::ImageEndings(), [list, &services](const std::wstring& path) {
            services.recentFiles.Add(path);
            if (const auto open = list.get())
            {
                ShowRecentFiles(open, services);
            }
        });
    });
    slipway::AddButton(card, L"Clear the list", services.errors, [list = winrt::make_weak(list), &services] {
        services.recentFiles.Clear();
        if (const auto open = list.get())
        {
            ShowRecentFiles(open, services);
        }
    });
}

} // namespace

void ShowDocuments(Panel const& page, Services& services)
{
    const auto card = slipway::AddCard(page, services.sections, L"Tabs", L"example.tabs");
    slipway::AddHint(card,
                     L"Write something: a dot marks the tab. Closing it, or the whole window, then asks "
                     L"whether to save. Nothing is really saved here. A click on the group hides its tabs.");
    std::make_shared<Editor>(services)->AddTo(card);
    AddRecentFiles(page, services);
    const auto start = slipway::AddCard(page, services.sections, L"Start page", L"example.start");
    start.Children().Append(slipway::CreateStartPage(
        {.logo = Icon::Slipway,
         .title = L"Nothing open yet",
         .hint = L"What a window shows while no file is open.",
         .actions = {{L"Open", [&services] { services.notices.Show(L"Open"); }}},
         .recentTitle = L"Recently used",
         .fileIcon = Icon::Files,
         .recentFiles = {L"C:\\Example\\Notes.txt", L"C:\\Example\\List.txt"},
         .openRecent = [&services](const std::wstring& path) { services.notices.Show(path); }},
        services.icons, services.errors));
}

} // namespace example
