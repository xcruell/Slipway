#include "pch.h"
#include "Slipway/Themes/GlassEffect.h"

#include <d2d1_1.h>
#include <d2d1effects.h>
#include <windows.graphics.effects.interop.h>
#include <winrt/Windows.Foundation.h>

namespace slipway
{

using namespace winrt::Windows::Foundation;
using namespace winrt::Windows::Graphics::Effects;

namespace
{

constexpr const wchar_t* BlurName = L"Blur";
constexpr const wchar_t* RadiusName = L"Radius";
constexpr const wchar_t* LevelsName = L"Levels";
constexpr std::array SlopeNames{L"RedSlope", L"GreenSlope", L"BlueSlope", L"AlphaSlope"};
constexpr std::array OffsetNames{L"RedOffset", L"GreenOffset", L"BlueOffset", L"AlphaOffset"};

struct Property
{
    IPropertyValue value;
    // Only needed to change it later.
    std::wstring name;
};

// One of the effects that are built into Direct2D, with its properties in the order of Direct2D.
struct BuiltInEffect : winrt::implements<BuiltInEffect, IGraphicsEffect, IGraphicsEffectSource,
                                         ABI::Windows::Graphics::Effects::IGraphicsEffectD2D1Interop>
{
    BuiltInEffect(const GUID& id, const wchar_t* name, std::vector<Property> properties,
                  IGraphicsEffectSource source)
        : m_id{id}, m_properties{std::move(properties)}, m_source{std::move(source)}, m_name{name}
    {
    }

    winrt::hstring Name() const
    {
        return m_name;
    }
    void Name(winrt::hstring const& name)
    {
        m_name = name;
    }

    IFACEMETHODIMP GetEffectId(GUID* id) noexcept override
    {
        RETURN_HR_IF_NULL(E_POINTER, id);
        *id = m_id;
        return S_OK;
    }

    IFACEMETHODIMP GetNamedPropertyMapping(
        LPCWSTR name, UINT* index,
        ABI::Windows::Graphics::Effects::GRAPHICS_EFFECT_PROPERTY_MAPPING* mapping) noexcept override
    {
        RETURN_HR_IF(E_POINTER, !name || !index || !mapping);
        const auto property = std::ranges::find(m_properties, name, &Property::name);
        RETURN_HR_IF(E_INVALIDARG, *name == L'\0' || property == m_properties.end());
        *index = static_cast<UINT>(property - m_properties.begin());
        *mapping = ABI::Windows::Graphics::Effects::GRAPHICS_EFFECT_PROPERTY_MAPPING_DIRECT;
        return S_OK;
    }

    IFACEMETHODIMP GetPropertyCount(UINT* count) noexcept override
    {
        RETURN_HR_IF_NULL(E_POINTER, count);
        *count = static_cast<UINT>(m_properties.size());
        return S_OK;
    }

    IFACEMETHODIMP GetProperty(UINT index, ABI::Windows::Foundation::IPropertyValue** value) noexcept override
    {
        RETURN_HR_IF_NULL(E_POINTER, value);
        RETURN_HR_IF(E_BOUNDS, index >= m_properties.size());
        winrt::copy_to_abi(m_properties[index].value, *reinterpret_cast<void**>(value));
        return S_OK;
    }

    IFACEMETHODIMP GetSource(
        UINT index, ABI::Windows::Graphics::Effects::IGraphicsEffectSource** source) noexcept override
    {
        RETURN_HR_IF_NULL(E_POINTER, source);
        RETURN_HR_IF(E_BOUNDS, index != 0);
        winrt::copy_to_abi(m_source, *reinterpret_cast<void**>(source));
        return S_OK;
    }

    IFACEMETHODIMP GetSourceCount(UINT* count) noexcept override
    {
        RETURN_HR_IF_NULL(E_POINTER, count);
        *count = 1;
        return S_OK;
    }

private:
    GUID m_id;
    std::vector<Property> m_properties;
    IGraphicsEffectSource m_source;
    winrt::hstring m_name;
};

Property Number(float value, const wchar_t* name = L"")
{
    return {PropertyValue::CreateSingle(value).as<IPropertyValue>(), name};
}

Property Option(uint32_t value)
{
    return {PropertyValue::CreateUInt32(value).as<IPropertyValue>(), {}};
}

Property Switch(bool isOn)
{
    return {PropertyValue::CreateBoolean(isOn).as<IPropertyValue>(), {}};
}

} // namespace

IGraphicsEffect CreateGlassEffect(const GlassMaterial& glass, IGraphicsEffectSource const& source)
{
    const auto blurred = winrt::make<BuiltInEffect>(
        CLSID_D2D1GaussianBlur, BlurName,
        std::vector{Number(glass.blur, RadiusName), Option(D2D1_GAUSSIANBLUR_OPTIMIZATION_BALANCED),
                    // Otherwise the edges would fade out.
                    Option(D2D1_BORDER_MODE_HARD)},
        source);
    const auto saturated = winrt::make<BuiltInEffect>(
        CLSID_D2D1ColorMatrix, L"Saturation",
        std::vector{
            Property{PropertyValue::CreateSingleArray(SaturationMatrix(glass)).as<IPropertyValue>(), {}},
            Option(D2D1_COLORMATRIX_ALPHA_MODE_STRAIGHT), Switch(true)},
        blurred);

    const GlassLevels levels = LevelsOf(glass);
    std::vector<Property> properties;
    for (size_t channel = 0; channel < levels.slopes.size(); ++channel)
    {
        properties.push_back(Number(levels.offsets[channel], OffsetNames[channel]));
        properties.push_back(Number(levels.slopes[channel], SlopeNames[channel]));
        // Whether to leave the channel out.
        properties.push_back(Switch(false));
    }
    // Whether to limit the result to valid colors.
    properties.push_back(Switch(true));
    return winrt::make<BuiltInEffect>(CLSID_D2D1LinearTransfer, LevelsName, std::move(properties), saturated);
}

std::vector<std::pair<winrt::hstring, float>> ChangeableProperties(const GlassMaterial& glass)
{
    const auto nameOf = [](const wchar_t* effect, const wchar_t* property) {
        return winrt::hstring{std::format(L"{}.{}", effect, property)};
    };
    const GlassLevels levels = LevelsOf(glass);
    std::vector<std::pair<winrt::hstring, float>> properties{{nameOf(BlurName, RadiusName), glass.blur}};
    for (size_t channel = 0; channel < levels.slopes.size(); ++channel)
    {
        properties.emplace_back(nameOf(LevelsName, SlopeNames[channel]), levels.slopes[channel]);
        properties.emplace_back(nameOf(LevelsName, OffsetNames[channel]), levels.offsets[channel]);
    }
    return properties;
}

} // namespace slipway
