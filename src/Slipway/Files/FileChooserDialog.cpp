#include "pch.h"
#include "Slipway/Files/FileChooserDialog.h"

#include "Slipway.Core/Domain/FileAddress.h"
#include "Slipway.Core/Domain/FileName.h"
#include "Slipway.Core/Domain/FileSize.h"
#include "Slipway.Core/Domain/FileTime.h"
#include "Slipway.Core/Domain/FolderPath.h"
#include "Slipway.Core/Domain/TypeAhead.h"
#include "Slipway.Core/FileSystem/DirectoryReader.h"
#include "Slipway.Core/FileSystem/DriveReader.h"
#include "Slipway.Core/Language/Language.h"
#include "Slipway.Core/Shell/LinkTarget.h"
#include "Slipway/Composition/BackgroundWork.h"
#include "Slipway/Controls/PanelFlyout.h"
#include "Slipway/Controls/StyledElements.h"
#include "Slipway/Files/SpecialFolders.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;
using winrt::Windows::Foundation::IInspectable;
using winrt::Windows::System::VirtualKey;

namespace
{

constexpr const wchar_t* ErrorContext = L"Choice of a file";
constexpr const wchar_t* ShortcutEnding = L".lnk";

// What a typed or suggested path leads to.
struct Place
{
    FolderPath folder;
    // Empty for a folder.
    std::wstring file;
};

// Blocks like DirectoryReader.
Result<Place> FindPlace(const std::wstring& text)
{
    const Result<FolderPath> path = FolderPath::Parse(text);
    if (!path.HasValue())
    {
        return path.Error();
    }
    const auto parent = path.Value().Parent();
    if (!parent)
    {
        return Place{path.Value(), {}};
    }
    const Result<FileItem> entry = DirectoryReader{}.ReadEntry(path.Value().Text());
    if (!entry.HasValue())
    {
        // Shares are no entries of their server.
        if (IsRoot(path.Value().Text()))
        {
            return Place{path.Value(), {}};
        }
        return entry.Error();
    }
    return entry.Value().isFolder ? Place{path.Value(), {}} : Place{*parent, path.Value().Name()};
}

// The same path for everything but shortcuts.
Result<Place> FollowShortcut(const std::wstring& path)
{
    const auto com = wil::CoInitializeEx(COINIT_MULTITHREADED);
    const Result<std::wstring> target = FindLinkTarget(path);
    return target.HasValue() ? FindPlace(target.Value()) : Result<Place>{target.Error()};
}

ColumnDefinition Column(GridLength const& width)
{
    ColumnDefinition column;
    column.Width(width);
    return column;
}

RowDefinition Row(GridLength const& height)
{
    RowDefinition row;
    row.Height(height);
    return row;
}

GridLength Remaining()
{
    return GridLengthHelper::FromValueAndType(1, GridUnitType::Star);
}

// The content of the dialog, which keeps it alive. Its elements do not.
class FileChooserDialog : public std::enable_shared_from_this<FileChooserDialog>
{
public:
    FileChooserDialog(FileQuestion question, FileChooserServices services)
        : m_question{std::move(question)}, m_services{std::move(services)}
    {
    }

    ContentDialog Build(FrameworkElement const& owner)
    {
        const Texts& texts = CurrentTexts();
        const auto dialog = BuildDialog(owner, Title(), nullptr);
        m_dialog = dialog;
        BuildContent();
        dialog.Content(m_content);
        dialog.PrimaryButtonText(AcceptText());
        dialog.CloseButtonText(texts.cancel());
        for (const auto& [limit, size] : {std::pair{L"ContentDialogMaxWidth", L"ChooserWidth"},
                                          {L"ContentDialogMaxHeight", L"ChooserHeight"}})
        {
            // The content has its own limits.
            dialog.Resources().Insert(winrt::box_value(limit),
                                      winrt::box_value(ThemeResource<double>(size) * 2));
        }
        dialog.PrimaryButtonClick(
            Guarded([](FileChooserDialog& self, auto&&, ContentDialogButtonClickEventArgs const& args) {
                // Accept closes the dialog once it has a path.
                args.Cancel(true);
                self.Accept();
            }));
        dialog.Opened(Guarded([](FileChooserDialog& self, auto&&, auto&&) { self.FocusStart(); }));
        const XamlRoot root = owner.XamlRoot();
        FitInto(root.Size());
        m_rootChanged =
            root.Changed(winrt::auto_revoke, Guarded([](FileChooserDialog& self, XamlRoot const& sender,
                                                        auto&&) { self.FitInto(sender.Size()); }));
        OpenStart();
        return dialog;
    }

    // Empty if the user has cancelled.
    [[nodiscard]] const std::vector<std::wstring>& Chosen() const noexcept
    {
        return m_chosen;
    }

private:
    using Kind = FileQuestion::Kind;

    template <typename Function> [[nodiscard]] auto Guarded(Function function)
    {
        return [weakSelf = weak_from_this(), function](auto const& sender, auto const& args) {
            if (const auto self = weakSelf.lock())
            {
                self->m_services.errors.Guard(ErrorContext, [&] { function(*self, sender, args); });
            }
        };
    }

    template <typename Work, typename Done> void InBackground(Work work, Done done)
    {
        m_reading.request_stop();
        m_reading = {};
        RunInBackground(m_services.errors, ErrorContext, m_reading.get_token(), std::move(work),
                        [weakSelf = weak_from_this(), done = std::move(done)](const auto& result) {
                            if (const auto self = weakSelf.lock())
                            {
                                done(*self, result);
                            }
                        });
    }

    [[nodiscard]] const wchar_t* Title() const
    {
        const Texts& texts = CurrentTexts();
        switch (m_question.kind)
        {
        case Kind::File:
            return texts.chooseFile();
        case Kind::Files:
            return texts.chooseFiles();
        case Kind::Folder:
            return texts.chooseFolder();
        case Kind::Save:
            return texts.saveAs();
        }
        FAIL_FAST();
    }

    [[nodiscard]] const wchar_t* AcceptText() const
    {
        const Texts& texts = CurrentTexts();
        return m_question.kind == Kind::Save     ? m_isReplacing ? texts.replaceFile() : texts.save()
               : m_question.kind == Kind::Folder ? texts.useFolder()
                                                 : texts.open();
    }

    void BuildContent()
    {
        m_content.ColumnSpacing(ThemeResource<double>(L"MenuColumnSpacing"));
        m_content.RowSpacing(ThemeResource<double>(L"LookSpacing"));
        m_content.ColumnDefinitions().ReplaceAll(
            {Column(GridLengthHelper::Auto()), Column(Remaining()), Column(GridLengthHelper::Auto())});
        m_content.RowDefinitions().ReplaceAll({Row(GridLengthHelper::Auto()), Row(GridLengthHelper::Auto()),
                                               Row(Remaining()), Row(GridLengthHelper::Auto()),
                                               Row(GridLengthHelper::Auto())});
        const auto add = [&](FrameworkElement const& element, int row, int column, int columns) {
            Grid::SetRow(element, row);
            Grid::SetColumn(element, column);
            Grid::SetColumnSpan(element, columns);
            m_content.Children().Append(element);
        };
        add(CreateBar(), 0, 0, 3);
        add(CreatePlaces(), 1, 0, 1);
        Grid::SetRowSpan(m_places, 2);
        add(CreateHeadings(), 1, 1, 1);
        BuildList();
        add(m_list, 2, 1, 1);
        m_state.Style(ThemeResource<Style>(L"FormTextStyle"));
        m_state.VerticalAlignment(VerticalAlignment::Center);
        add(m_state, 2, 1, 1);
        m_preview.Width(ThemeResource<double>(L"ChooserPreviewSize"));
        m_preview.VerticalAlignment(VerticalAlignment::Center);
        m_preview.Visibility(ShowsImages() ? Visibility::Visible : Visibility::Collapsed);
        add(m_preview, 2, 2, 1);
        if (m_question.kind == Kind::Save)
        {
            add(CreateNameRow(), 3, 0, 3);
        }
        // Also tells which files are missing in the list.
        m_hint.Style(ThemeResource<Style>(L"ProblemTextStyle"));
        add(m_hint, 4, 0, 3);
        ShowHint({});
    }

    Grid CreateBar()
    {
        const Texts& texts = CurrentTexts();
        m_up.Style(ThemeResource<Style>(L"ToolbarButtonStyle"));
        m_up.Content(CreateIcon(m_services.icons.Get(Icon::Up), L"ToolbarIconSize"));
        Describe(m_up, texts.up());
        m_up.Click(Guarded([](FileChooserDialog& self, auto&&, auto&&) { self.GoUp(); }));

        m_address.Style(ThemeResource<Style>(L"DialogFieldStyle"));
        m_address.VerticalAlignment(VerticalAlignment::Center);
        Automation::AutomationProperties::SetName(m_address, texts.address());
        m_address.KeyDown(Guarded([](FileChooserDialog& self, auto&&, Input::KeyRoutedEventArgs const& args) {
            if (args.Key() == VirtualKey::Enter)
            {
                args.Handled(true);
                self.OpenTyped(std::wstring{self.m_address.Text()});
            }
        }));

        const auto newFolder =
            CreatePanelButton(texts.newFolder(), m_services.icons.Get(Icon::NewFolder), L"ToolbarButtonStyle",
                              CreatePanelFlyout(
                                  [weakSelf = weak_from_this()](Flyout const& panel) {
                                      if (const auto self = weakSelf.lock())
                                      {
                                          self->FillNewFolder(panel);
                                      }
                                  },
                                  ErrorContext, m_services.errors));

        Grid bar;
        bar.ColumnSpacing(ThemeResource<double>(L"LookSpacing"));
        bar.ColumnDefinitions().ReplaceAll(
            {Column(GridLengthHelper::Auto()), Column(Remaining()), Column(GridLengthHelper::Auto())});
        Grid::SetColumn(m_address, 1);
        Grid::SetColumn(newFolder, 2);
        bar.Children().ReplaceAll({m_up, m_address, newFolder});
        return bar;
    }

    static void Describe(FrameworkElement const& element, const wchar_t* name)
    {
        Automation::AutomationProperties::SetName(element, name);
        ToolTipService::SetToolTip(element, winrt::box_value(winrt::hstring{name}));
    }

    ScrollViewer CreatePlaces()
    {
        StackPanel places;
        const std::wstring home = UserDirectory();
        AddPlace(places, NameOf(SpecialFolder::Home), Icon::Home, home);
        for (const auto& [folder, path] : ComputerFolders())
        {
            AddPlace(places, NameOf(folder), slipway::IconOf(folder), path);
        }
        const DriveList list = ListDrives(true);
        if (list.error)
        {
            m_services.errors.Log(ErrorContext, list.error->Message());
        }
        for (const Drive& drive : list.drives)
        {
            // Not the label, which would mean waiting for the drive.
            const std::wstring name =
                drive.name.empty() ? drive.root.substr(0, drive.root.size() - 1) : drive.name;
            AddPlace(places, name, drive.kind == DriveKind::Network ? Icon::NetworkDrive : Icon::LocalDrive,
                     drive.root);
        }
        m_places.Width(ThemeResource<double>(L"ChooserPlacesWidth"));
        m_places.Content(places);
        return m_places;
    }

    void AddPlace(StackPanel const& places, const std::wstring& name, IconName icon, const std::wstring& path)
    {
        const Result<FolderPath> folder = FolderPath::Parse(path);
        if (!folder.HasValue())
        {
            // Windows can lead a folder of the user to something that is no folder, such as a device.
            m_services.errors.Log(ErrorContext, folder.Error().Message());
            return;
        }
        StackPanel content;
        content.Orientation(Orientation::Horizontal);
        content.Spacing(ThemeResource<double>(L"MenuColumnSpacing"));
        content.Children().Append(CreateIcon(m_services.icons.Get(icon), L"RowIconSize"));
        content.Children().Append(CreateText(name, L"TopicNameStyle"));
        RadioButton button;
        button.Style(ThemeResource<Style>(L"TopicStyle"));
        button.Content(content);
        Automation::AutomationProperties::SetName(button, name);
        button.Click(Guarded(
            [folder = folder.Value()](FileChooserDialog& self, auto&&, auto&&) { self.Open(folder); }));
        places.Children().Append(button);
        m_placeButtons.emplace_back(folder.Value().Text(), button);
    }

    Grid CreateHeadings()
    {
        const Texts& texts = CurrentTexts();
        Grid headings;
        headings.Padding(ThemeResource<Thickness>(L"ChooserRowPadding"));
        headings.ColumnSpacing(ThemeResource<double>(L"MenuColumnSpacing"));
        headings.ColumnDefinitions().ReplaceAll({Column(Remaining()),
                                                 Column(ThemeResource<GridLength>(L"ChooserModifiedWidth")),
                                                 Column(ThemeResource<GridLength>(L"ChooserSizeWidth"))});
        int column = 0;
        for (const auto& [key, name] : {std::pair{SortKey::Name, texts.name()},
                                        {SortKey::Modified, texts.modified()},
                                        {SortKey::Size, texts.size()}})
        {
            Button heading;
            heading.Style(ThemeResource<Style>(L"ChooserHeadingStyle"));
            heading.Click(Guarded([key](FileChooserDialog& self, auto&&, auto&&) { self.SortBy(key); }));
            heading.HorizontalAlignment(key == SortKey::Size ? HorizontalAlignment::Right
                                                             : HorizontalAlignment::Left);
            Grid::SetColumn(heading, column++);
            headings.Children().Append(heading);
            m_headings.push_back({key, name, heading});
        }
        ShowOrder();
        return headings;
    }

    void BuildList()
    {
        m_list.SelectionMode(m_question.kind == Kind::Files ? ListViewSelectionMode::Extended
                                                            : ListViewSelectionMode::Single);
        m_list.ItemTemplate(ThemeResource<DataTemplate>(L"ChooserRowTemplate"));
        m_list.ItemContainerStyle(ThemeResource<Style>(L"ChooserRowStyle"));
        m_list.ItemContainerTransitions(Media::Animation::TransitionCollection{});
        Automation::AutomationProperties::SetName(m_list, Title());
        m_list.ContainerContentChanging(Guarded([](FileChooserDialog& self, auto&&,
                                                   ContainerContentChangingEventArgs const& args) {
            if (!args.InRecycleQueue())
            {
                self.FillRow(args.ItemContainer(), self.m_shown.at(static_cast<size_t>(args.ItemIndex())));
                args.Handled(true);
            }
        }));
        m_list.SelectionChanged(
            Guarded([](FileChooserDialog& self, auto&&, auto&&) { self.OnSelectionChanged(); }));
        m_list.DoubleTapped(
            Guarded([](FileChooserDialog& self, auto&&, Input::DoubleTappedRoutedEventArgs const& args) {
                // Outside of the rows, there is no entry.
                const auto source = args.OriginalSource().try_as<FrameworkElement>();
                if (source && source.DataContext())
                {
                    self.Activate();
                }
            }));
        m_list.PreviewKeyDown(
            Guarded([](FileChooserDialog& self, auto&&, Input::KeyRoutedEventArgs const& args) {
                if (args.Key() == VirtualKey::Enter)
                {
                    args.Handled(true);
                    self.Activate();
                }
                else if (args.Key() == VirtualKey::Back)
                {
                    args.Handled(true);
                    self.m_returnsToList = true;
                    self.GoUp();
                }
            }));
        m_list.CharacterReceived(
            Guarded([](FileChooserDialog& self, auto&&, Input::CharacterReceivedRoutedEventArgs const& args) {
                if (std::iswprint(args.Character()) && args.Character() != L' ')
                {
                    args.Handled(true);
                    self.FindTyped(args.Character());
                }
            }));
    }

    void FillRow(Primitives::SelectorItem const& container, const FileItem& item) const
    {
        const auto parts = container.ContentTemplateRoot().as<Grid>().Children();
        parts.GetAt(0).as<Image>().Source(m_services.iconOf(item));
        parts.GetAt(1).as<TextBlock>().Text(item.name);
        parts.GetAt(2).as<TextBlock>().Text(FormatTime(item.modified));
        parts.GetAt(3).as<TextBlock>().Text(item.isFolder ? std::wstring{} : FormatSize(item.size));
        Automation::AutomationProperties::SetName(container, item.name);
    }

    Grid CreateNameRow()
    {
        const Texts& texts = CurrentTexts();
        const auto label = CreateText(texts.fileName(), L"SettingNameStyle");
        label.VerticalAlignment(VerticalAlignment::Center);
        m_name.Style(ThemeResource<Style>(L"DialogFieldStyle"));
        m_name.Text(m_question.name);
        Automation::AutomationProperties::SetName(m_name, texts.fileName());
        m_name.TextChanged(Guarded([](FileChooserDialog& self, auto&&, auto&&) {
            self.ShowHint({});
            self.UpdateAccept();
        }));
        m_name.KeyDown(Guarded([](FileChooserDialog& self, auto&&, Input::KeyRoutedEventArgs const& args) {
            if (args.Key() == VirtualKey::Enter)
            {
                args.Handled(true);
                self.Accept();
            }
        }));
        Grid row;
        row.ColumnSpacing(ThemeResource<double>(L"MenuColumnSpacing"));
        row.ColumnDefinitions().ReplaceAll({Column(GridLengthHelper::Auto()), Column(Remaining())});
        Grid::SetColumn(m_name, 1);
        row.Children().ReplaceAll({label, m_name});
        return row;
    }

    void FitInto(winrt::Windows::Foundation::Size window)
    {
        const auto limit = [](const wchar_t* size, double available, const wchar_t* space) {
            return std::max(0.0,
                            std::min(ThemeResource<double>(size), available - ThemeResource<double>(space)));
        };
        const double width = limit(L"ChooserWidth", window.Width, L"ChooserSideSpace");
        m_content.Width(width);
        m_content.Height(limit(L"ChooserHeight", window.Height, L"ChooserUpperSpace"));
        const bool isWide = width >= ThemeResource<double>(L"ChooserPlacesMinWidth");
        m_places.Visibility(isWide ? Visibility::Visible : Visibility::Collapsed);
        m_preview.Visibility(isWide && ShowsImages() ? Visibility::Visible : Visibility::Collapsed);
    }

    [[nodiscard]] bool ShowsImages() const
    {
        return !m_question.endings.empty() && std::ranges::all_of(m_question.endings, [](const auto& ending) {
            return HasEnding(ending, ImageEndings());
        });
    }

    void FocusStart()
    {
        if (m_question.kind == Kind::Save)
        {
            m_name.Focus(FocusState::Programmatic);
            m_name.Select(0, static_cast<int32_t>(LengthWithoutExtension(m_name.Text(), false)));
        }
        else
        {
            m_list.Focus(FocusState::Programmatic);
        }
    }

    void OpenStart()
    {
        const std::wstring& last = m_services.settings.Current().chooserFolder;
        const Result<FolderPath> start =
            FolderPath::Parse(m_question.folder.empty() ? last : m_question.folder);
        m_isStarting = start.HasValue();
        Open(start.HasValue() ? start.Value() : Home());
    }

    [[nodiscard]] static FolderPath Home()
    {
        return FolderPath::Parse(UserDirectory().wstring()).Value();
    }

    void Open(const FolderPath& folder, const std::wstring& selected = {})
    {
        m_folder = folder;
        m_items.reset();
        m_shown.clear();
        m_list.ItemsSource(nullptr);
        m_address.Text(folder.Text());
        m_up.IsEnabled(folder.Parent().has_value());
        for (const auto& [path, button] : m_placeButtons)
        {
            button.IsChecked(IsSamePath(path, folder.Text()));
        }
        ShowHint({});
        ShowState(CurrentTexts().loading());
        UpdateAccept();
        InBackground(
            [folder] { return DirectoryReader{}.Read(folder, {}); },
            [selected](FileChooserDialog& self, const std::optional<Result<std::vector<FileItem>>>& items) {
                self.Show(*items, selected);
            });
    }

    void Show(const Result<std::vector<FileItem>>& items, const std::wstring& selected)
    {
        const bool wasStarting = std::exchange(m_isStarting, false);
        if (!items.HasValue())
        {
            // The last folder may be gone by now. Nobody has asked for it this time.
            if (wasStarting && !IsSamePath(m_folder->Text(), Home().Text()))
            {
                Open(Home());
                return;
            }
            ShowState(items.Error().Message());
            return;
        }
        m_items = items.Value();
        ShowItems(selected);
    }

    void ShowItems(const std::wstring& selected)
    {
        const Texts& texts = CurrentTexts();
        m_shown = ListChoices(*m_items, m_question.kind != Kind::Folder, m_question.endings, m_order);
        std::vector<IInspectable> names;
        names.reserve(m_shown.size());
        std::optional<int32_t> found;
        for (const FileItem& item : m_shown)
        {
            if (!selected.empty() && IsSamePath(item.name, selected))
            {
                found = static_cast<int32_t>(names.size());
            }
            names.push_back(winrt::box_value(winrt::hstring{item.name}));
        }
        m_list.ItemsSource(winrt::single_threaded_vector(std::move(names)));
        const bool hidesFiles =
            std::ranges::any_of(*m_items, [](const FileItem& item) { return !item.isFolder; });
        ShowState(!m_shown.empty()                                ? L""
                  : hidesFiles && m_question.kind != Kind::Folder ? texts.noMatchingFiles()
                                                                  : texts.emptyFolder());
        if (found)
        {
            m_list.SelectedIndex(*found);
            m_list.ScrollIntoView(m_list.SelectedItem());
        }
        if (std::exchange(m_returnsToList, false))
        {
            m_list.Focus(FocusState::Keyboard);
        }
        UpdateAccept();
    }

    void ShowState(std::wstring_view state)
    {
        m_state.Text(state);
        m_state.Visibility(state.empty() ? Visibility::Collapsed : Visibility::Visible);
    }

    // Without a problem, the line says which files are shown.
    void ShowHint(const std::wstring& problem)
    {
        m_isReplacing = false;
        std::wstring kinds;
        for (const std::wstring& ending : m_question.endings)
        {
            kinds += (kinds.empty() ? L"" : L" ") + ending;
        }
        m_hint.Style(ThemeResource<Style>(problem.empty() ? L"FormHintStyle" : L"ProblemTextStyle"));
        m_hint.Text(!problem.empty() ? problem : kinds.empty() ? kinds : CurrentTexts().shownKinds(kinds));
        if (const auto dialog = m_dialog.get())
        {
            dialog.PrimaryButtonText(AcceptText());
        }
    }

    void SortBy(SortKey key)
    {
        m_order = {key, m_order.key == key && !m_order.isDescending};
        ShowOrder();
        if (m_items)
        {
            const auto selected = SelectedItems();
            ShowItems(selected.empty() ? std::wstring{} : selected.front().name);
        }
    }

    void ShowOrder()
    {
        for (const Heading& heading : m_headings)
        {
            const wchar_t* const direction = heading.key != m_order.key ? L""
                                             : m_order.isDescending     ? L" ↓"
                                                                        : L" ↑";
            heading.button.Content(winrt::box_value(winrt::hstring{heading.name + std::wstring{direction}}));
        }
    }

    void GoUp()
    {
        if (const auto parent = m_folder->Parent())
        {
            const std::wstring child = m_folder->Name();
            Open(*parent, child);
        }
    }

    void OpenTyped(const std::wstring& text)
    {
        InBackground([text] { return FindPlace(text); },
                     [](FileChooserDialog& self, const Result<Place>& place) { self.Open(place); });
        // The folder may still have been read.
        m_items.reset();
        UpdateAccept();
    }

    void Open(const Result<Place>& place)
    {
        if (place.HasValue())
        {
            m_returnsToList = true;
            Open(place.Value().folder, place.Value().file);
        }
        else
        {
            const std::wstring typed{m_address.Text()};
            Open(FolderPath{*m_folder});
            m_address.Text(typed);
            ShowHint(place.Error().Message());
        }
    }

    void FindTyped(wchar_t letter)
    {
        const auto found = m_typing.Find(letter, std::chrono::steady_clock::now(), m_list.SelectedIndex(),
                                         static_cast<int>(m_shown.size()),
                                         [&](int index) { return m_shown[static_cast<size_t>(index)].name; });
        if (found)
        {
            m_list.SelectedIndex(*found);
            m_list.ScrollIntoView(m_list.SelectedItem(), ScrollIntoViewAlignment::Default);
            if (const auto row = m_list.ContainerFromIndex(*found).try_as<Control>())
            {
                row.Focus(FocusState::Keyboard);
            }
        }
    }

    [[nodiscard]] std::vector<FileItem> SelectedItems() const
    {
        std::vector<FileItem> items;
        for (const auto& range : m_list.SelectedRanges())
        {
            for (int32_t index = range.FirstIndex(); index <= range.LastIndex(); ++index)
            {
                items.push_back(m_shown.at(static_cast<size_t>(index)));
            }
        }
        return items;
    }

    void OnSelectionChanged()
    {
        const auto items = SelectedItems();
        const bool isFile = items.size() == 1 && !items.front().isFolder;
        if (isFile && m_question.kind == Kind::Save)
        {
            m_name.Text(items.front().name);
        }
        if (ShowsImages())
        {
            m_preview.Source(isFile && items.front().isContentLocal ? PreviewOf(items.front()) : nullptr);
        }
        UpdateAccept();
    }

    [[nodiscard]] Media::ImageSource PreviewOf(const FileItem& item) const
    {
        Media::Imaging::BitmapImage image;
        image.DecodePixelType(Media::Imaging::DecodePixelType::Logical);
        image.DecodePixelWidth(static_cast<int32_t>(ThemeResource<double>(L"ChooserPreviewSize")));
        image.UriSource(winrt::Windows::Foundation::Uri{FileAddress(m_folder->PathOf(item.name))});
        return image;
    }

    void UpdateAccept()
    {
        if (const auto dialog = m_dialog.get())
        {
            dialog.IsPrimaryButtonEnabled(
                m_items && (m_question.kind == Kind::Folder ||
                            (m_question.kind == Kind::Save ? !m_name.Text().empty()
                                                           : m_list.SelectedRanges().Size() > 0)));
        }
    }

    // Opens a folder, takes a file.
    void Activate()
    {
        const auto items = SelectedItems();
        if (items.size() == 1 && items.front().isFolder)
        {
            m_returnsToList = true;
            Open(m_folder->Child(items.front().name));
        }
        else if (!items.empty())
        {
            Accept();
        }
    }

    void Accept()
    {
        if (!m_items)
        {
            return;
        }
        if (m_question.kind == Kind::Save)
        {
            AcceptName();
            return;
        }
        const auto items = SelectedItems();
        if (m_question.kind == Kind::Folder)
        {
            Finish({items.empty() ? m_folder->Text() : m_folder->Child(items.front().name).Text()});
            return;
        }
        std::vector<std::wstring> paths;
        for (const FileItem& item : items)
        {
            if (!item.isFolder)
            {
                paths.push_back(m_folder->PathOf(item.name));
            }
        }
        if (paths.empty())
        {
            Activate();
        }
        else if (paths.size() == 1 && m_question.shortcuts == ShortcutChoice::Target &&
                 HasEnding(paths.front(), std::vector<std::wstring>{ShortcutEnding}))
        {
            Follow(paths.front());
        }
        else
        {
            Finish(std::move(paths));
        }
    }

    void Follow(const std::wstring& shortcut)
    {
        InBackground([shortcut] { return FollowShortcut(shortcut); },
                     [](FileChooserDialog& self, const Result<Place>& place) {
                         if (!place.HasValue())
                         {
                             self.ShowHint(place.Error().Message());
                         }
                         else if (place.Value().file.empty())
                         {
                             self.Open(place);
                         }
                         else
                         {
                             self.Finish({place.Value().folder.PathOf(place.Value().file)});
                         }
                     });
    }

    void AcceptName()
    {
        const std::wstring typed{m_name.Text()};
        // Somebody may type or paste a whole path.
        if (const Result<FolderPath> path = FolderPath::Parse(typed);
            path.HasValue() && path.Value().Parent())
        {
            m_name.Text(path.Value().Name());
            Open(*path.Value().Parent());
            return;
        }
        const std::wstring name = WithEnding(typed, m_question.endings);
        if (!IsValidFileName(name))
        {
            ShowHint(CurrentTexts().invalidName());
            return;
        }
        const auto existing =
            std::ranges::find_if(*m_items, [&](const FileItem& item) { return IsSamePath(item.name, name); });
        if (existing != m_items->end() && existing->isFolder)
        {
            ShowHint(CurrentTexts().alreadyExists());
        }
        else if (existing != m_items->end() && !m_isReplacing)
        {
            ShowHint(CurrentTexts().nameIsTaken(name));
            m_isReplacing = true;
            if (const auto dialog = m_dialog.get())
            {
                dialog.PrimaryButtonText(AcceptText());
            }
        }
        else
        {
            Finish({m_folder->PathOf(name)});
        }
    }

    void Finish(std::vector<std::wstring> paths)
    {
        m_chosen = std::move(paths);
        m_services.settings.Change([&](Settings& settings) { settings.chooserFolder = m_folder->Text(); });
        if (const auto dialog = m_dialog.get())
        {
            dialog.Hide();
        }
    }

    void FillNewFolder(Flyout const& panel)
    {
        const Texts& texts = CurrentTexts();
        StackPanel content;
        content.Spacing(ThemeResource<double>(L"LookSpacing"));
        const TextBox field = AddField(content, texts.newFolder(), texts.newFolder());
        Button create;
        create.Style(ThemeResource<Style>(L"DialogButtonStyle"));
        create.Content(winrt::box_value(texts.create()));
        content.Children().Append(create);
        const auto accept = [weakPanel = winrt::make_weak(panel),
                             weakField = winrt::make_weak(field)](FileChooserDialog& self) {
            const auto open = weakPanel.get();
            const auto name = weakField.get();
            if (open && name)
            {
                open.Hide();
                self.CreateFolder(std::wstring{name.Text()});
            }
        };
        create.Click(Guarded([accept](FileChooserDialog& self, auto&&, auto&&) { accept(self); }));
        field.KeyDown(
            Guarded([accept](FileChooserDialog& self, auto&&, Input::KeyRoutedEventArgs const& args) {
                if (args.Key() == VirtualKey::Enter)
                {
                    args.Handled(true);
                    accept(self);
                }
            }));
        panel.Content(content);
    }

    void CreateFolder(const std::wstring& name)
    {
        if (!IsValidFileName(name))
        {
            ShowHint(CurrentTexts().invalidName());
            return;
        }
        const auto dispatcher = winrt::Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread();
        m_services.files.CreateFolder(
            m_folder->Text(), name,
            [weakSelf = weak_from_this(), dispatcher, folder = *m_folder](FileOperationOutcome outcome) {
                PostToUiThread(dispatcher, [weakSelf, folder, outcome = std::move(outcome)] {
                    if (const auto self = weakSelf.lock())
                    {
                        self->m_services.errors.Guard(ErrorContext,
                                                      [&] { self->ShowCreated(folder, outcome); });
                    }
                });
            });
    }

    void ShowCreated(const FolderPath& folder, const FileOperationOutcome& outcome)
    {
        if (outcome.error)
        {
            ShowHint(outcome.error->Message());
        }
        else if (!outcome.created.empty() && folder == *m_folder)
        {
            m_returnsToList = true;
            Open(folder, NameIn(outcome.created.front()));
        }
    }

    struct Heading
    {
        SortKey key;
        const wchar_t* name;
        Button button;
    };

    const FileQuestion m_question;
    const FileChooserServices m_services;
    winrt::weak_ref<ContentDialog> m_dialog;
    XamlRoot::Changed_revoker m_rootChanged;
    Grid m_content;
    Button m_up;
    TextBox m_address;
    ScrollViewer m_places;
    std::vector<std::pair<std::wstring, RadioButton>> m_placeButtons;
    std::vector<Heading> m_headings;
    ListView m_list;
    TextBlock m_state;
    Image m_preview;
    TextBox m_name;
    TextBlock m_hint;

    // Set as soon as the first folder is opened.
    std::optional<FolderPath> m_folder;
    // Everything in it. Empty while it is being read, or if that failed.
    std::optional<std::vector<FileItem>> m_items;
    // In the order of the list.
    std::vector<FileItem> m_shown;
    SortOrder m_order;
    TypeAhead m_typing;
    std::stop_source m_reading;
    bool m_isStarting{};
    // Whether the list gets the focus once it shows another folder.
    bool m_returnsToList{};
    // Whether the next click replaces a file.
    bool m_isReplacing{};
    std::vector<std::wstring> m_chosen;
};

} // namespace

void ShowFileChooser(FrameworkElement const& owner, FileQuestion question, FileChooserServices services,
                     FileChooser::PathsChosen chosen)
{
    DialogQueue& dialogs = services.dialogs;
    const auto chooser = std::make_shared<FileChooserDialog>(std::move(question), std::move(services));
    dialogs.ShowInFront(chooser->Build(owner), [chooser, chosen = std::move(chosen)](ContentDialogResult) {
        if (!chooser->Chosen().empty())
        {
            chosen(chooser->Chosen());
        }
    });
}

} // namespace slipway
