#include "Json.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <utility>

namespace polysub
{

namespace
{
/** Length of the UTF-8 sequence at `at`, 0 when it is not valid. */
size_t sequenceLength(std::string_view s, size_t at)
{
    const auto byte = [&s](size_t i) { return static_cast<unsigned char>(s[i]); };
    const unsigned lead = byte(at);
    if (lead < 0x80)
        return 1;
    const size_t n = lead >= 0xf0 ? 4 : (lead >= 0xe0 ? 3 : 2);
    if (lead < 0xc2 || lead > 0xf4 || at + n > s.size())
        return 0;
    for (size_t i = 1; i < n; ++i)
        if ((byte(at + i) & 0xc0) != 0x80)
            return 0;
    const unsigned second = byte(at + 1);
    if ((lead == 0xe0 && second < 0xa0) || (lead == 0xed && second > 0x9f) || (lead == 0xf0 && second < 0x90)
        || (lead == 0xf4 && second > 0x8f))
        return 0;
    return n;
}

void appendUtf8(std::string& s, std::uint32_t c)
{
    const auto put = [&s](std::uint32_t byte) { s += static_cast<char>(byte); };
    if (c < 0x80)
        put(c);
    else if (c < 0x800)
    {
        put(0xc0 | (c >> 6));
        put(0x80 | (c & 0x3f));
    }
    else if (c < 0x10000)
    {
        put(0xe0 | (c >> 12));
        put(0x80 | ((c >> 6) & 0x3f));
        put(0x80 | (c & 0x3f));
    }
    else
    {
        put(0xf0 | (c >> 18));
        put(0x80 | ((c >> 12) & 0x3f));
        put(0x80 | ((c >> 6) & 0x3f));
        put(0x80 | (c & 0x3f));
    }
}

class Parser
{
public:
    explicit Parser(std::string_view text) : s(text) {}

    bool document(JsonValue& v)
    {
        if (s.starts_with("\xef\xbb\xbf")) // byte order mark
            at = 3;
        if (!value(v, 0))
            return false;
        space();
        return at == s.size();
    }

private:
    void space()
    {
        while (at < s.size() && (s[at] == ' ' || s[at] == '\t' || s[at] == '\n' || s[at] == '\r'))
            ++at;
    }
    bool take(char c)
    {
        space();
        if (at >= s.size() || s[at] != c)
            return false;
        ++at;
        return true;
    }
    bool word(std::string_view w)
    {
        if (s.substr(at, w.size()) != w)
            return false;
        at += w.size();
        return true;
    }
    char peek() const { return at < s.size() ? s[at] : '\0'; }
    bool isDigit() const { return peek() >= '0' && peek() <= '9'; }

    bool value(JsonValue& v, int depth)
    {
        using Type = JsonValue::Type;
        if (depth > 32)
            return false;
        space();
        switch (peek())
        {
            case '{':
                ++at;
                v.type = Type::Object;
                if (take('}'))
                    return true;
                do
                {
                    std::string name;
                    space();
                    if (!string(name) || !take(':'))
                        return false;
                    v.keys.push_back(std::move(name));
                    v.items.emplace_back();
                    if (!value(v.items.back(), depth + 1))
                        return false;
                } while (take(','));
                return take('}');
            case '[':
                ++at;
                v.type = Type::Array;
                if (take(']'))
                    return true;
                do
                {
                    v.items.emplace_back();
                    if (!value(v.items.back(), depth + 1))
                        return false;
                } while (take(','));
                return take(']');
            case '"': v.type = Type::String; return string(v.text);
            case 't': v.type = Type::Bool; v.boolean = true; return word("true");
            case 'f': v.type = Type::Bool; return word("false");
            case 'n': return word("null");
            default: v.type = Type::Number; return number(v.number);
        }
    }

    bool hex(std::uint32_t& c)
    {
        c = 0;
        for (int i = 0; i < 4; ++i, ++at)
        {
            const char d = peek();
            c <<= 4;
            if (d >= '0' && d <= '9')
                c |= static_cast<std::uint32_t>(d - '0');
            else if (d >= 'a' && d <= 'f')
                c |= static_cast<std::uint32_t>(d - 'a' + 10);
            else if (d >= 'A' && d <= 'F')
                c |= static_cast<std::uint32_t>(d - 'A' + 10);
            else
                return false;
        }
        return true;
    }

    bool string(std::string& out)
    {
        if (peek() != '"')
            return false;
        ++at;
        while (at < s.size())
        {
            const char c = s[at];
            if (c == '"')
            {
                ++at;
                return true;
            }
            if (static_cast<unsigned char>(c) < 0x20)
                return false;
            if (c != '\\')
            {
                const auto n = sequenceLength(s, at);
                if (n == 0)
                    return false;
                out.append(s, at, n);
                at += n;
                continue;
            }
            ++at;
            const char e = peek();
            ++at;
            switch (e)
            {
                case '"':
                case '\\':
                case '/': out += e; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                case 'u':
                {
                    std::uint32_t c1 = 0;
                    if (!hex(c1))
                        return false;
                    if (c1 >= 0xd800 && c1 < 0xdc00)
                    {
                        std::uint32_t c2 = 0;
                        if (!word("\\u") || !hex(c2) || c2 < 0xdc00 || c2 > 0xdfff)
                            return false;
                        c1 = 0x10000 + ((c1 - 0xd800) << 10) + (c2 - 0xdc00);
                    }
                    else if (c1 >= 0xdc00 && c1 < 0xe000)
                        return false;
                    appendUtf8(out, c1);
                    break;
                }
                default: return false;
            }
        }
        return false;
    }

    bool number(double& v)
    {
        const bool negative = peek() == '-';
        if (negative)
            ++at;
        if (!isDigit())
            return false;
        std::uint64_t mantissa = 0;
        int exponent = 0;
        const auto digit = [&](bool fraction)
        {
            if (mantissa < 1000000000000000000u)
            {
                mantissa = 10 * mantissa + static_cast<std::uint64_t>(peek() - '0');
                exponent -= fraction ? 1 : 0;
            }
            else
                exponent += fraction ? 0 : 1;
            ++at;
        };
        if (peek() == '0')
        {
            ++at;
            if (isDigit())
                return false;
        }
        while (isDigit())
            digit(false);
        if (peek() == '.')
        {
            ++at;
            if (!isDigit())
                return false;
            while (isDigit())
                digit(true);
        }
        if (peek() == 'e' || peek() == 'E')
        {
            ++at;
            const bool minus = peek() == '-';
            if (minus || peek() == '+')
                ++at;
            if (!isDigit())
                return false;
            int e = 0;
            for (; isDigit(); ++at)
                e = e < 10000 ? 10 * e + (peek() - '0') : e;
            exponent += minus ? -e : e;
        }
        const auto m = static_cast<double>(mantissa);
        v = exponent < 0 ? m / std::pow(10.0, -exponent) : m * std::pow(10.0, exponent);
        if (mantissa == 0)
            v = 0;
        else if (!std::isfinite(v))
            v = 1.0e300;
        v = negative ? -v : v;
        return true;
    }

    std::string_view s;
    size_t at = 0;
};
} // namespace

std::optional<JsonValue> parseJson(std::string_view text)
{
    JsonValue v;
    if (!Parser(text).document(v))
        return {};
    return v;
}

std::string jsonString(std::string_view text)
{
    std::string s = "\"";
    for (const char c : text)
    {
        if (c == '"' || c == '\\')
        {
            s += '\\';
            s += c;
        }
        else if (static_cast<unsigned char>(c) < 0x20)
        {
            char code[8];
            std::snprintf(code, sizeof(code), "\\u%04x", static_cast<unsigned>(c));
            s += code;
        }
        else
            s += c;
    }
    return s + "\"";
}

std::string jsonNumber(double v, int digits)
{
    char text[40];
    std::snprintf(text, sizeof(text), "%.*g", digits, v);
    std::string s = text;
    if (const auto comma = s.find(','); comma != std::string::npos) // decimal comma of the C locale
        s[comma] = '.';
    return s;
}

bool isValidUtf8(std::string_view text)
{
    for (size_t at = 0; at < text.size();)
    {
        const auto n = sequenceLength(text, at);
        if (n == 0)
            return false;
        at += n;
    }
    return true;
}

} // namespace polysub
