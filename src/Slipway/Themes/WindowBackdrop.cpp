#include "pch.h"
#include "Slipway/Themes/WindowBackdrop.h"

#include <DispatcherQueue.h>
#include <winrt/Windows.UI.h>
#include <winrt/Microsoft.UI.Composition.h>

#include "Slipway/Themes/GlassEffect.h"

namespace slipway
{

using namespace winrt::Windows::UI::Composition;

WindowBackdrop::WindowBackdrop()
{
    if (!winrt::Windows::System::DispatcherQueue::GetForCurrentThread())
    {
        const DispatcherQueueOptions options{sizeof(options), DQTYPE_THREAD_CURRENT, DQTAT_COM_NONE};
        THROW_IF_FAILED(CreateDispatcherQueueController(
            options, reinterpret_cast<ABI::Windows::System::IDispatcherQueueController**>(
                         winrt::put_abi(m_queueController))));
    }
}

void WindowBackdrop::Show(const std::optional<GlassMaterial>& glass)
{
    if (glass == m_glass)
    {
        return;
    }
    // A new brush needs a moment, in which the desktop would be visible without the glass.
    const bool canChange = glass && m_glass && glass->saturation == m_glass->saturation;
    m_glass = glass;
    for (Window& window : m_windows)
    {
        if (!canChange)
        {
            Fill(window);
            continue;
        }
        const auto properties = window.glass.Properties();
        for (const auto& [name, value] : ChangeableProperties(*glass))
        {
            properties.InsertScalar(name, value);
        }
    }
}

void WindowBackdrop::OnTargetConnected(Target const& target, winrt::Microsoft::UI::Xaml::XamlRoot const&)
{
    Fill(m_windows.emplace_back(target));
}

void WindowBackdrop::OnTargetDisconnected(Target const& target)
{
    std::erase_if(m_windows, [&](const Window& window) { return window.target == target; });
    target.SystemBackdrop(nullptr);
}

void WindowBackdrop::Fill(Window& window) const
{
    const Compositor compositor;
    if (!m_glass)
    {
        window.glass = nullptr;
        window.target.SystemBackdrop(compositor.CreateColorBrush(winrt::Windows::UI::Color{0, 0, 0, 0}));
        return;
    }
    constexpr const wchar_t* Source = L"Desktop";
    std::vector<winrt::hstring> changeable;
    for (const auto& [name, value] : ChangeableProperties(*m_glass))
    {
        changeable.push_back(name);
    }
    window.glass = compositor
                       .CreateEffectFactory(
                           CreateGlassEffect(*m_glass, CompositionEffectSourceParameter{Source}), changeable)
                       .CreateBrush();
    window.glass.SetSourceParameter(Source, compositor.CreateHostBackdropBrush());
    window.target.SystemBackdrop(window.glass);
}

} // namespace slipway
