#include "pch.h"
#include "Slipway/Controls/DragPicture.h"

#include <winrt/Microsoft.UI.Xaml.Hosting.h>

#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using winrt::Microsoft::UI::Xaml::Hosting::ElementCompositionPreview;
using winrt::Windows::Foundation::Point;

namespace
{

constexpr const wchar_t* ErrorContext = L"Drag picture";

} // namespace

DragPicture::DragPicture(UIElement const& entry, Point mouse, ErrorReporter& errors)
    : m_errors{errors}, m_window{entry.XamlRoot().Content()},
      m_grip{m_window.TransformToVisual(entry).TransformPoint(mouse)}
{
    CreatePicture(entry);
    Follow(mouse);
    ObserveMouse(entry);
}

DragPicture::~DragPicture()
{
    Remove();
}

void DragPicture::CreatePicture(UIElement const& entry)
{
    const auto source = ElementCompositionPreview::GetElementVisual(entry);
    const auto compositor = source.Compositor();
    const auto surface = compositor.CreateVisualSurface();
    surface.SourceVisual(source);
    surface.SourceSize(entry.ActualSize());
    m_picture = compositor.CreateSpriteVisual();
    m_picture.Size(entry.ActualSize());
    m_picture.Brush(compositor.CreateSurfaceBrush(surface));
    m_picture.Opacity(static_cast<float>(ThemeResource<double>(L"DragPictureOpacity")));
    ElementCompositionPreview::SetElementChildVisual(m_window, m_picture);
}

void DragPicture::ObserveMouse(UIElement const& entry)
{
    // Until WinUI has taken over the drag, the mouse still arrives in the usual way.
    m_moved = winrt::box_value(Input::PointerEventHandler{[this](auto&&, auto&& args) {
        m_errors.Guard(ErrorContext, [&] {
            const auto point = args.GetCurrentPoint(m_window);
            point.Properties().IsLeftButtonPressed() ? Follow(point.Position()) : Remove();
        });
    }});
    m_released = winrt::box_value(Input::PointerEventHandler{
        [this](auto&&, auto&&) { m_errors.Guard(ErrorContext, [&] { Remove(); }); }});
    // Also raised when the mouse only goes from one element to the next.
    m_left = winrt::box_value(Input::PointerEventHandler{[this](auto&&, auto&& args) {
        m_errors.Guard(ErrorContext, [&] {
            const Point mouse = args.GetCurrentPoint(m_window).Position();
            const auto size = m_window.ActualSize();
            if (mouse.X < 0 || mouse.Y < 0 || mouse.X >= size.x || mouse.Y >= size.y)
            {
                Remove();
            }
        });
    }});
    // From now on, WinUI shows its own picture.
    m_dragged = winrt::box_value(
        DragEventHandler{[this](auto&&, auto&&) { m_errors.Guard(ErrorContext, [&] { Remove(); }); }});
    m_window.AddHandler(UIElement::PointerMovedEvent(), m_moved, true);
    m_window.AddHandler(UIElement::PointerReleasedEvent(), m_released, true);
    m_window.AddHandler(UIElement::PointerExitedEvent(), m_left, true);
    m_window.AddHandler(UIElement::DragEnterEvent(), m_dragged, true);
    m_window.AddHandler(UIElement::DragOverEvent(), m_dragged, true);
    m_completed = entry.DropCompleted(
        winrt::auto_revoke, [this](auto&&, auto&&) { m_errors.Guard(ErrorContext, [&] { Remove(); }); });
}

void DragPicture::Follow(Point mouse)
{
    m_picture.Offset({mouse.X - m_grip.X, mouse.Y - m_grip.Y, 0});
}

void DragPicture::Remove()
{
    if (!m_picture)
    {
        return;
    }
    // XAML may keep drawing a visual that was taken away from it, until something else changes.
    m_picture.IsVisible(false);
    m_picture = nullptr;
    ElementCompositionPreview::SetElementChildVisual(m_window, nullptr);
    m_window.RemoveHandler(UIElement::PointerMovedEvent(), m_moved);
    m_window.RemoveHandler(UIElement::PointerReleasedEvent(), m_released);
    m_window.RemoveHandler(UIElement::PointerExitedEvent(), m_left);
    m_window.RemoveHandler(UIElement::DragEnterEvent(), m_dragged);
    m_window.RemoveHandler(UIElement::DragOverEvent(), m_dragged);
    m_completed.revoke();
}

} // namespace slipway
