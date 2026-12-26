#pragma once

#include <winrt/Microsoft.UI.Composition.h>

#include "Slipway/Composition/ErrorReporter.h"

namespace slipway
{

// Shows an entry at the mouse until WinUI has its own picture ready, which takes a noticeable moment.
class DragPicture
{
public:
    // mouse is where the last mouse event has reported it, measured from the window.
    DragPicture(winrt::Microsoft::UI::Xaml::UIElement const& entry, winrt::Windows::Foundation::Point mouse,
                ErrorReporter& errors);
    ~DragPicture();
    DragPicture(const DragPicture&) = delete;
    DragPicture& operator=(const DragPicture&) = delete;

    // Runs by itself. Only needed if the drag is canceled before it has begun.
    void Remove();

private:
    void CreatePicture(winrt::Microsoft::UI::Xaml::UIElement const& entry);
    void ObserveMouse(winrt::Microsoft::UI::Xaml::UIElement const& entry);
    void Follow(winrt::Windows::Foundation::Point mouse);

    ErrorReporter& m_errors;
    winrt::Microsoft::UI::Xaml::UIElement m_window{nullptr};
    winrt::Windows::Foundation::Point m_grip;
    winrt::Microsoft::UI::Composition::SpriteVisual m_picture{nullptr};
    winrt::Microsoft::UI::Xaml::UIElement::DropCompleted_revoker m_completed;
    // The entries mark most of these events as handled, which only AddHandler gets past.
    winrt::Windows::Foundation::IInspectable m_moved{nullptr};
    winrt::Windows::Foundation::IInspectable m_released{nullptr};
    winrt::Windows::Foundation::IInspectable m_left{nullptr};
    winrt::Windows::Foundation::IInspectable m_dragged{nullptr};
};

} // namespace slipway
