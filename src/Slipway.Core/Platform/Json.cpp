#include "Slipway.Core/Platform/Json.h"

#include <format>
#include <functional>

#include <roapi.h>
#include <wrl/wrappers/corewrappers.h>
#include <wil/resource.h>
#include <wil/result.h>
#include <wil/winrt.h>

#include "Slipway.Core/Platform/Utf8.h"

namespace slipway
{

using namespace ABI::Windows::Data::Json;
using ABI::Windows::Foundation::Collections::IMap;
using ABI::Windows::Foundation::Collections::IVector;
using Microsoft::WRL::Wrappers::HStringReference;

namespace
{

bool HasType(IJsonValue* value, JsonValueType expected)
{
    JsonValueType type{};
    THROW_IF_FAILED(value->get_ValueType(&type));
    return type == expected;
}

// Null if there is no entry with this name, or one of another type.
wil::com_ptr<IJsonValue> FindValue(IJsonObject* object, const wchar_t* name, JsonValueType type)
{
    wil::com_ptr<IJsonValue> value;
    const HRESULT result = object->GetNamedValue(HStringReference{name}.Get(), &value);
    if (result == WEB_E_JSON_VALUE_NOT_FOUND)
    {
        return nullptr;
    }
    THROW_IF_FAILED(result);
    return HasType(value.get(), type) ? value : nullptr;
}

std::wstring ToText(IJsonValue* value)
{
    wil::unique_hstring text;
    THROW_IF_FAILED(value->GetString(&text));
    return WindowsGetStringRawBuffer(text.get(), nullptr);
}

// Skips entries of other types.
void ForEachEntry(IJsonObject* object, const wchar_t* name, JsonValueType type,
                  const std::function<void(IJsonValue* entry)>& action)
{
    const auto value = FindValue(object, name, JsonValueType_Array);
    if (!value)
    {
        return;
    }
    wil::com_ptr<IJsonArray> array;
    THROW_IF_FAILED(value->GetArray(&array));
    const auto entries = array.query<IVector<IJsonValue*>>();
    UINT32 count = 0;
    THROW_IF_FAILED(entries->get_Size(&count));
    for (UINT32 index = 0; index < count; ++index)
    {
        wil::com_ptr<IJsonValue> entry;
        THROW_IF_FAILED(entries->GetAt(index, &entry));
        if (HasType(entry.get(), type))
        {
            action(entry.get());
        }
    }
}

wil::com_ptr<IJsonValue> CreateText(const wchar_t* text)
{
    const auto values =
        wil::GetActivationFactory<IJsonValueStatics>(RuntimeClass_Windows_Data_Json_JsonValue);
    wil::com_ptr<IJsonValue> value;
    THROW_IF_FAILED(values->CreateStringValue(HStringReference{text}.Get(), &value));
    return value;
}

} // namespace

JsonObject ParseJsonObject(std::string_view bytes)
{
    const std::optional<std::wstring> text = FromUtf8(bytes);
    if (!text)
    {
        return nullptr;
    }
    const auto parser =
        wil::GetActivationFactory<IJsonObjectStatics>(RuntimeClass_Windows_Data_Json_JsonObject);
    JsonObject object;
    boolean isValid = false;
    THROW_IF_FAILED(parser->TryParse(HStringReference{text->c_str()}.Get(), &object, &isValid));
    return isValid ? object : nullptr;
}

std::wstring ReadText(IJsonObject* object, const wchar_t* name)
{
    const auto value = FindValue(object, name, JsonValueType_String);
    return value ? ToText(value.get()) : std::wstring{};
}

std::optional<double> ReadNumber(IJsonObject* object, const wchar_t* name)
{
    const auto value = FindValue(object, name, JsonValueType_Number);
    if (!value)
    {
        return std::nullopt;
    }
    double number = 0;
    THROW_IF_FAILED(value->GetNumber(&number));
    return number;
}

std::optional<bool> ReadFlag(IJsonObject* object, const wchar_t* name)
{
    const auto value = FindValue(object, name, JsonValueType_Boolean);
    if (!value)
    {
        return std::nullopt;
    }
    boolean flag = false;
    THROW_IF_FAILED(value->GetBoolean(&flag));
    return flag != 0;
}

std::vector<std::wstring> ReadTexts(IJsonObject* object, const wchar_t* name)
{
    std::vector<std::wstring> texts;
    ForEachEntry(object, name, JsonValueType_String,
                 [&](IJsonValue* entry) { texts.push_back(ToText(entry)); });
    return texts;
}

JsonObject ReadChild(IJsonObject* object, const wchar_t* name)
{
    JsonObject child;
    if (const auto value = FindValue(object, name, JsonValueType_Object))
    {
        THROW_IF_FAILED(value->GetObject(&child));
    }
    return child;
}

std::vector<JsonObject> ReadObjects(IJsonObject* object, const wchar_t* name)
{
    std::vector<JsonObject> objects;
    ForEachEntry(object, name, JsonValueType_Object,
                 [&](IJsonValue* entry) { THROW_IF_FAILED(entry->GetObject(&objects.emplace_back())); });
    return objects;
}

JsonObject CreateJsonObject()
{
    return wil::ActivateInstance<IJsonObject>(RuntimeClass_Windows_Data_Json_JsonObject);
}

void WriteEntry(IJsonObject* object, const wchar_t* name, IJsonValue* value)
{
    THROW_IF_FAILED(object->SetNamedValue(HStringReference{name}.Get(), value));
}

void WriteNumber(IJsonObject* object, const wchar_t* name, double number)
{
    const auto values =
        wil::GetActivationFactory<IJsonValueStatics>(RuntimeClass_Windows_Data_Json_JsonValue);
    wil::com_ptr<IJsonValue> value;
    THROW_IF_FAILED(values->CreateNumberValue(number, &value));
    WriteEntry(object, name, value.get());
}

void WriteFlag(IJsonObject* object, const wchar_t* name, bool flag)
{
    const auto values =
        wil::GetActivationFactory<IJsonValueStatics>(RuntimeClass_Windows_Data_Json_JsonValue);
    wil::com_ptr<IJsonValue> value;
    THROW_IF_FAILED(values->CreateBooleanValue(flag, &value));
    WriteEntry(object, name, value.get());
}

void WriteTexts(IJsonObject* object, const wchar_t* name, const std::vector<std::wstring>& texts)
{
    const auto array = wil::ActivateInstance<IJsonArray>(RuntimeClass_Windows_Data_Json_JsonArray);
    const auto entries = array.query<IVector<IJsonValue*>>();
    for (const std::wstring& text : texts)
    {
        THROW_IF_FAILED(entries->Append(CreateText(text.c_str()).get()));
    }
    WriteEntry(object, name, array.query<IJsonValue>().get());
}

bool HasEntry(IJsonObject* object, const wchar_t* name)
{
    boolean exists = false;
    wil::com_ptr<IMap<HSTRING, IJsonValue*>> entries;
    THROW_IF_FAILED(object->QueryInterface(IID_PPV_ARGS(&entries)));
    THROW_IF_FAILED(entries->HasKey(HStringReference{name}.Get(), &exists));
    return exists;
}

// Otherwise the old value would come back at the next start.
void RemoveEntry(IJsonObject* object, const wchar_t* name)
{
    if (HasEntry(object, name))
    {
        wil::com_ptr<IMap<HSTRING, IJsonValue*>> entries;
        THROW_IF_FAILED(object->QueryInterface(IID_PPV_ARGS(&entries)));
        THROW_IF_FAILED(entries->Remove(HStringReference{name}.Get()));
    }
}

void WriteText(IJsonObject* object, const wchar_t* name, const std::wstring& text)
{
    WriteEntry(object, name, CreateText(text.c_str()).get());
}

// Empty if it is missing or not written like #3A9BF5.
std::optional<uint32_t> ReadColor(IJsonObject* object, const wchar_t* name)
{
    const std::wstring text = ReadText(object, name);
    if (text.size() != 7 || text.front() != L'#' ||
        text.find_first_not_of(L"0123456789abcdefABCDEF", 1) != std::wstring::npos)
    {
        return std::nullopt;
    }
    return std::stoul(text.substr(1), nullptr, 16);
}

void WriteColor(IJsonObject* object, const wchar_t* name, uint32_t color)
{
    WriteText(object, name, std::format(L"#{:06X}", color));
}

void WriteChild(IJsonObject* object, const wchar_t* name, const JsonObject& child)
{
    WriteEntry(object, name, child.query<IJsonValue>().get());
}

void WriteObjects(IJsonObject* object, const wchar_t* name, const std::vector<JsonObject>& entries)
{
    const auto array = wil::ActivateInstance<IJsonArray>(RuntimeClass_Windows_Data_Json_JsonArray);
    const auto values = array.query<IVector<IJsonValue*>>();
    for (const JsonObject& entry : entries)
    {
        THROW_IF_FAILED(values->Append(entry.query<IJsonValue>().get()));
    }
    WriteEntry(object, name, array.query<IJsonValue>().get());
}

std::string ToJson(IJsonObject* object)
{
    wil::com_ptr<IJsonValue> value;
    THROW_IF_FAILED(object->QueryInterface(IID_PPV_ARGS(&value)));
    wil::unique_hstring text;
    THROW_IF_FAILED(value->Stringify(&text));
    return ToUtf8(WindowsGetStringRawBuffer(text.get(), nullptr));
}

} // namespace slipway
