#pragma once

// A small strict JSON reader and the few helpers that writing needs. Independent of the C locale, which
// a host may have changed.

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace polysub
{

struct JsonValue
{
    enum class Type
    {
        Null,
        Bool,
        Number,
        String,
        Array,
        Object
    };
    Type type = Type::Null;
    bool boolean = false;
    double number = 0;
    std::string text;
    std::vector<JsonValue> items;  ///< of an array, or the values of an object
    std::vector<std::string> keys; ///< of an object, one for each item

    /** Member of an object, or null. */
    const JsonValue* find(std::string_view name) const
    {
        for (size_t i = 0; i < keys.size(); ++i)
            if (keys[i] == name)
                return &items[i];
        return nullptr;
    }
    bool is(Type t) const { return type == t; }
    /** The text of a string member, or "". */
    std::string textOf(std::string_view name) const
    {
        const auto* v = find(name);
        return v != nullptr && v->is(Type::String) ? v->text : std::string();
    }
};

/** The document, or nothing when the text is not valid JSON in UTF-8. */
std::optional<JsonValue> parseJson(std::string_view text);

/** With quotation marks and escapes. */
std::string jsonString(std::string_view text);
/** Shortest of "%.<digits>g" with a decimal point. */
std::string jsonNumber(double v, int digits = 9);

bool isValidUtf8(std::string_view text);

} // namespace polysub
