#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <Windows.h>
#include <windows.data.json.h>
#include <wil/com.h>

namespace slipway
{

using JsonObject = wil::com_ptr<ABI::Windows::Data::Json::IJsonObject>;

// Null if the bytes are not a JSON object in UTF-8. Call only on a thread with COM, like everything here.
[[nodiscard]] JsonObject ParseJsonObject(std::string_view bytes);

// These treat an entry of another type as missing.
[[nodiscard]] std::wstring ReadText(ABI::Windows::Data::Json::IJsonObject* object, const wchar_t* name);
[[nodiscard]] std::optional<double> ReadNumber(ABI::Windows::Data::Json::IJsonObject* object,
                                               const wchar_t* name);
[[nodiscard]] std::optional<bool> ReadFlag(ABI::Windows::Data::Json::IJsonObject* object,
                                           const wchar_t* name);
[[nodiscard]] std::vector<std::wstring> ReadTexts(ABI::Windows::Data::Json::IJsonObject* object,
                                                  const wchar_t* name);
// Null if it is missing.
[[nodiscard]] JsonObject ReadChild(ABI::Windows::Data::Json::IJsonObject* object, const wchar_t* name);
[[nodiscard]] std::vector<JsonObject> ReadObjects(ABI::Windows::Data::Json::IJsonObject* object,
                                                  const wchar_t* name);

// Empty if it is missing or not written like #3A9BF5.
[[nodiscard]] std::optional<uint32_t> ReadColor(ABI::Windows::Data::Json::IJsonObject* object,
                                                const wchar_t* name);

// Keeps value if the entry contains none of the names.
template <typename Value, size_t Count>
void ReadChoice(ABI::Windows::Data::Json::IJsonObject* object, const wchar_t* name,
                const std::pair<Value, const wchar_t*> (&names)[Count], Value& value)
{
    const std::wstring text = ReadText(object, name);
    for (const auto& [candidate, candidateName] : names)
    {
        if (text == candidateName)
        {
            value = candidate;
        }
    }
}

[[nodiscard]] bool HasEntry(ABI::Windows::Data::Json::IJsonObject* object, const wchar_t* name);
// Without an error if there is none.
void RemoveEntry(ABI::Windows::Data::Json::IJsonObject* object, const wchar_t* name);

[[nodiscard]] JsonObject CreateJsonObject();
void WriteEntry(ABI::Windows::Data::Json::IJsonObject* object, const wchar_t* name,
                ABI::Windows::Data::Json::IJsonValue* value);
void WriteText(ABI::Windows::Data::Json::IJsonObject* object, const wchar_t* name, const std::wstring& text);
void WriteNumber(ABI::Windows::Data::Json::IJsonObject* object, const wchar_t* name, double number);
void WriteFlag(ABI::Windows::Data::Json::IJsonObject* object, const wchar_t* name, bool flag);
void WriteTexts(ABI::Windows::Data::Json::IJsonObject* object, const wchar_t* name,
                const std::vector<std::wstring>& texts);
void WriteColor(ABI::Windows::Data::Json::IJsonObject* object, const wchar_t* name, uint32_t color);
void WriteChild(ABI::Windows::Data::Json::IJsonObject* object, const wchar_t* name, const JsonObject& child);
void WriteObjects(ABI::Windows::Data::Json::IJsonObject* object, const wchar_t* name,
                  const std::vector<JsonObject>& entries);
// write fills one object for every entry.
template <typename Entries, typename WriteEntry>
void WriteObjects(ABI::Windows::Data::Json::IJsonObject* object, const wchar_t* name, const Entries& entries,
                  WriteEntry write)
{
    std::vector<JsonObject> objects;
    for (const auto& entry : entries)
    {
        write(objects.emplace_back(CreateJsonObject()).get(), entry);
    }
    WriteObjects(object, name, objects);
}

template <typename Value, size_t Count>
void WriteChoice(ABI::Windows::Data::Json::IJsonObject* object, const wchar_t* name,
                 const std::pair<Value, const wchar_t*> (&names)[Count], Value value)
{
    for (const auto& [candidate, candidateName] : names)
    {
        if (value == candidate)
        {
            WriteText(object, name, candidateName);
        }
    }
}

// The object in the form of a file.
[[nodiscard]] std::string ToJson(ABI::Windows::Data::Json::IJsonObject* object);

} // namespace slipway
