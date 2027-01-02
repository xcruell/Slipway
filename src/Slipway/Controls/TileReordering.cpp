#include "pch.h"
#include "Slipway/Controls/TileReordering.h"

#include "Slipway/Controls/Motion.h"
#include "Slipway/Controls/PointerDrag.h"
#include "Slipway/Controls/RepeaterElements.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;
using winrt::Windows::Foundation::IInspectable;
using winrt::Windows::Foundation::Point;
using winrt::Windows::System::VirtualKey;

namespace
{

constexpr const wchar_t* ErrorContext = L"Reorder folders";
constexpr int32_t None = -1;

// The state of one repeater, shared by its event handlers.
class TileDrag
{
public:
    TileDrag(std::function<void(int32_t, int32_t)> move, std::function<void()> finished,
             std::function<bool(UIElement const&)> isBlocked)
        : m_move{std::move(move)}, m_finished{std::move(finished)}, m_isBlocked{std::move(isBlocked)}
    {
    }

    bool Press(ItemsRepeater const& tiles, Point position, DependencyObject const& source)
    {
        m_index = NeedsMouseItself(tiles, source) ? None : FindIndexAt(tiles, position);
        return m_index != None;
    }

    bool Begin(ItemsRepeater const& tiles)
    {
        // The list may have changed since the mouse button was pressed.
        m_isDragging = tiles.TryGetElement(m_index) != nullptr;
        Highlight(tiles, m_isDragging);
        return m_isDragging;
    }

    void Drag(ItemsRepeater const& tiles, Point position)
    {
        if (const int32_t target = FindIndexAt(tiles, position);
            target != None && target != m_index && HasPassedMiddle(tiles, position, target))
        {
            MoveTo(tiles, target);
            Highlight(tiles, true);
        }
    }

    void End(ItemsRepeater const& tiles)
    {
        m_isDragging = false;
        Highlight(tiles, false);
        m_finished();
        m_index = None;
    }

    [[nodiscard]] bool IsDragging() const noexcept
    {
        return m_isDragging;
    }

    void MoveByKey(ItemsRepeater const& tiles, UIElement const& tile, int32_t distance)
    {
        m_index = IsBlocked(tile) ? None : tiles.GetElementIndex(tile);
        const int32_t target = m_index + distance;
        if (m_index != None && target >= 0 && target < tiles.ItemsSourceView().Count())
        {
            MoveTo(tiles, target);
            // It may lie outside of the visible area, where elements do not exist yet.
            const auto moved = tiles.GetOrCreateElement(target);
            const auto first = Input::FocusManager::FindFirstFocusableElement(moved).try_as<UIElement>();
            (first && !moved.try_as<Control>() ? first : moved).Focus(FocusState::Keyboard);
            m_finished();
        }
        m_index = None;
    }

private:
    // Only from there on, both change places. On the way back, the middle lies elsewhere by then, so a hand
    // that trembles does not make them change back and forth.
    [[nodiscard]] bool HasPassedMiddle(ItemsRepeater const& tiles, Point position, int32_t target) const
    {
        const auto dragged = tiles.TryGetElement(m_index);
        const auto other = tiles.TryGetElement(target);
        if (!dragged || !other)
        {
            return true;
        }
        const auto from = dragged.ActualOffset();
        const auto to = other.ActualOffset();
        const auto size = other.ActualSize();
        const bool areBeside = to.y < from.y + dragged.ActualSize().y && from.y < to.y + size.y;
        const float past = areBeside ? position.X - (to.x + size.x / 2) : position.Y - (to.y + size.y / 2);
        return target > m_index ? past >= 0 : past <= 0;
    }

    [[nodiscard]] bool IsBlocked(UIElement const& element) const
    {
        return m_isBlocked && m_isBlocked(element);
    }

    // Text can be selected with the mouse, and scroll bars can be dragged.
    [[nodiscard]] bool NeedsMouseItself(ItemsRepeater const& tiles, DependencyObject const& source) const
    {
        bool needsMouse = false;
        for (auto current = source; current && current != tiles && !needsMouse;
             current = Media::VisualTreeHelper::GetParent(current))
        {
            const auto element = current.try_as<UIElement>();
            needsMouse = element && (element.try_as<TextBox>() || element.try_as<Primitives::ScrollBar>() ||
                                     IsBlocked(element));
        }
        return needsMouse;
    }

    void MoveTo(ItemsRepeater const& tiles, int32_t target)
    {
        // The repeater reuses the element for another tile.
        Highlight(tiles, false);
        const int32_t first = std::min(m_index, target);
        const int32_t last = std::max(m_index, target);
        PlacesBefore places{tiles};
        const auto forEachAffected = [&](auto action) {
            for (int32_t index = first; index <= last; ++index)
            {
                if (const auto tile = tiles.TryGetElement(index))
                {
                    action(index, tile);
                }
            }
        };
        forEachAffected([&](int32_t index, UIElement const& tile) { places.Remember(index, tile); });
        m_move(m_index, target);
        tiles.UpdateLayout();
        // All others make room by one place.
        const int32_t step = target > m_index ? 1 : -1;
        forEachAffected([&](int32_t index, UIElement const& tile) {
            places.GlideFrom(index == target ? m_index : index + step, tile);
        });
        m_index = target;
    }

    void Highlight(ItemsRepeater const& tiles, bool isDragged) const
    {
        if (const auto tile = tiles.TryGetElement(m_index))
        {
            tile.Opacity(isDragged ? ThemeResource<double>(L"DraggedOpacity") : 1.0);
        }
    }

    std::function<void(int32_t, int32_t)> m_move;
    std::function<void()> m_finished;
    std::function<bool(UIElement const&)> m_isBlocked;
    int32_t m_index{None};
    bool m_isDragging{};
};

} // namespace

void EnableTileReordering(ItemsRepeater const& tiles, ErrorReporter& errors,
                          std::function<void(int32_t, int32_t)> move, std::function<void()> finished,
                          std::function<bool(UIElement const&)> isBlocked)
{
    const auto drag = std::make_shared<TileDrag>(std::move(move), std::move(finished), std::move(isBlocked));
    const auto repeater = [](UIElement const& area) { return area.as<ItemsRepeater>(); };
    EnablePointerDrag(
        tiles, errors, ErrorContext,
        {.press =
             [drag, repeater](UIElement const& area, Point position, DependencyObject const& source) {
                 return drag->Press(repeater(area), position, source);
             },
         .begin = [drag, repeater](UIElement const& area) { return drag->Begin(repeater(area)); },
         .move = [drag, repeater](UIElement const& area,
                                  Point position) { drag->Drag(repeater(area), position); },
         .end = [drag, repeater](UIElement const& area) { drag->End(repeater(area)); }});
    tiles.PreviewKeyDown([&errors, drag](IInspectable const& sender, Input::KeyRoutedEventArgs const& args) {
        errors.Guard(ErrorContext, [&] {
            const auto isDown = [](int key) { return GetKeyState(key) < 0; };
            const VirtualKey key = args.Key();
            const bool isBackward = key == VirtualKey::Left || key == VirtualKey::Up;
            const bool isForward = key == VirtualKey::Right || key == VirtualKey::Down;
            if ((!isBackward && !isForward) || !isDown(VK_CONTROL) || !isDown(VK_SHIFT) || drag->IsDragging())
            {
                return;
            }
            const auto view = sender.as<ItemsRepeater>();
            // In a text field, these keys select words.
            if (const auto tile = args.OriginalSource().try_as<TextBox>()
                                      ? nullptr
                                      : FindElementOf(view, args.OriginalSource()))
            {
                args.Handled(true);
                drag->MoveByKey(view, tile, isBackward ? -1 : 1);
            }
        });
    });
}

} // namespace slipway
