#pragma once

#include "Slipway/Composition/ErrorReporter.h"
#include "Slipway/Composition/UserSettings.h"

namespace slipway
{

// A cell of a grid with so many rows and columns.
struct GridCell
{
    int row{};
    int column{};
    int rows{1};
    int columns{1};
};

// The image that the user has chosen for the window. Remembers it in the settings. Lies over the surfaces and
// below the texts, so that the color style remains visible through it. Use it only on the UI thread.
class BackgroundImage : public winrt::implements<BackgroundImage, winrt::Windows::Foundation::IInspectable>
{
public:
    using ChangedHandler = winrt::delegate<>;
    static constexpr double StandardOpacity = 0.25;
    static constexpr double LowestOpacity = 0.05;

    BackgroundImage(UserSettings& settings, ErrorReporter& errors);

    // Shows the image in layer, which lies in the grid of the window. content is the cell without header and
    // sidebar.
    void Connect(winrt::Microsoft::UI::Xaml::Controls::Border const& layer, const GridCell& content);

    [[nodiscard]] const std::wstring& Path() const noexcept;
    // An empty path removes the image.
    void Path(std::wstring path);
    [[nodiscard]] ImageArea Area() const noexcept;
    void Area(ImageArea area);
    [[nodiscard]] double Opacity() const;
    void Opacity(double opacity);
    void ResetOpacity();
    // Why the image cannot be shown. Empty if everything is fine.
    [[nodiscard]] const std::wstring& Problem() const noexcept;

    winrt::event_token Changed(ChangedHandler const& handler);
    void Changed(winrt::event_token const& token) noexcept;

private:
    void Arrange() const;
    winrt::fire_and_forget Load();

    UserSettings& m_settings;
    ErrorReporter& m_errors;
    winrt::Microsoft::UI::Xaml::Controls::Border m_layer{nullptr};
    GridCell m_content;
    std::wstring m_problem;
    // Goes up with every image. Older ones that arrive late are outdated.
    uint64_t m_version{};
    winrt::event<ChangedHandler> m_changed;
};

} // namespace slipway
