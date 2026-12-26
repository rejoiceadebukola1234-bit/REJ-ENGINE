#include "rej/network/json_parser.hpp"

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <string>
#include <utility>

namespace rej {

JsonParseError::JsonParseError(const std::string& message)
    : std::runtime_error(message)
{
}

namespace {

class Parser
{
public:
    explicit Parser(const std::string& input)
        : input_(input)
    {
    }

    JsonValue parse()
    {
        skip_whitespace();

        JsonValue value = parse_value();

        skip_whitespace();

        if (position_ != input_.size())
            fail("Unexpected characters after JSON value.");

        return value;
    }

private:
    const std::string& input_;
    std::size_t position_ = 0;

    [[noreturn]] void fail(const std::string& message) const
    {
        throw JsonParseError(
            message + " At position " + std::to_string(position_)
        );
    }

    void skip_whitespace()
    {
        while (position_ < input_.size() &&
               std::isspace(static_cast<unsigned char>(input_[position_])))
        {
            ++position_;
        }
    }

    bool consume(char expected)
    {
        if (position_ < input_.size() &&
            input_[position_] == expected)
        {
            ++position_;
            return true;
        }

        return false;
    }

    char peek() const
    {
        if (position_ >= input_.size())
            return '\0';

        return input_[position_];
    }

    JsonValue parse_value()
    {
        skip_whitespace();

        switch (peek())
        {
            case 'n': return parse_null();
            case 't':
            case 'f': return parse_boolean();
            case '"': return JsonValue(parse_string());
            case '[': return parse_array();
            case '{': return parse_object();

            default:
                if (peek() == '-' ||
                    (peek() >= '0' && peek() <= '9'))
                {
                    return parse_number();
                }

                fail("Invalid JSON value.");
        }
    }

    JsonValue parse_null()
    {
        if (input_.compare(position_, 4, "null") != 0)
            fail("Invalid null value.");

        position_ += 4;
        return JsonValue();
    }

    JsonValue parse_boolean()
    {
        if (input_.compare(position_, 4, "true") == 0)
        {
            position_ += 4;
            return JsonValue(true);
        }

        if (input_.compare(position_, 5, "false") == 0)
        {
            position_ += 5;
            return JsonValue(false);
        }

        fail("Invalid boolean value.");
    }

    JsonValue parse_number()
    {
        const std::size_t start = position_;

        consume('-');

        if (consume('0'))
        {
            if (std::isdigit(
                static_cast<unsigned char>(peek())))
            {
                fail("Leading zeros are not allowed.");
            }
        }
        else
        {
            if (!std::isdigit(
                static_cast<unsigned char>(peek())))
            {
                fail("Invalid number.");
            }

            while (std::isdigit(
                static_cast<unsigned char>(peek())))
            {
                ++position_;
            }
        }

        if (consume('.'))
        {
            if (!std::isdigit(
                static_cast<unsigned char>(peek())))
            {
                fail("Invalid decimal number.");
            }

            while (std::isdigit(
                static_cast<unsigned char>(peek())))
            {
                ++position_;
            }
        }

        if (consume('e') || consume('E'))
        {
            if (!consume('+'))
                consume('-');

            if (!std::isdigit(
                static_cast<unsigned char>(peek())))
            {
                fail("Invalid number exponent.");
            }

            while (std::isdigit(
                static_cast<unsigned char>(peek())))
            {
                ++position_;
            }
        }

        const std::string text =
            input_.substr(start, position_ - start);

        char* end = nullptr;
        const double value = std::strtod(text.c_str(), &end);

        if (end != text.c_str() + text.size() ||
            !std::isfinite(value))
        {
            fail("Number is outside the supported range.");
        }

        return JsonValue(value);
    }

    static void append_utf8(
        std::string& output,
        unsigned int codepoint
    )
    {
        if (codepoint <= 0x7F)
        {
            output += static_cast<char>(codepoint);
        }
        else if (codepoint <= 0x7FF)
        {
            output += static_cast<char>(0xC0 | (codepoint >> 6));
            output += static_cast<char>(0x80 | (codepoint & 0x3F));
        }
        else if (codepoint <= 0xFFFF)
        {
            output += static_cast<char>(0xE0 | (codepoint >> 12));
            output += static_cast<char>(
                0x80 | ((codepoint >> 6) & 0x3F));
            output += static_cast<char>(0x80 | (codepoint & 0x3F));
        }
        else
        {
            output += static_cast<char>(0xF0 | (codepoint >> 18));
            output += static_cast<char>(
                0x80 | ((codepoint >> 12) & 0x3F));
            output += static_cast<char>(
                0x80 | ((codepoint >> 6) & 0x3F));
            output += static_cast<char>(0x80 | (codepoint & 0x3F));
        }
    }

    unsigned int parse_hex4()
    {
        if (input_.size() - position_ < 4)
            fail("Incomplete Unicode escape.");

        unsigned int value = 0;

        for (int i = 0; i < 4; ++i)
        {
            const char c = input_[position_++];

            value <<= 4;

            if (c >= '0' && c <= '9')
                value |= static_cast<unsigned int>(c - '0');
            else if (c >= 'a' && c <= 'f')
                value |= static_cast<unsigned int>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F')
                value |= static_cast<unsigned int>(c - 'A' + 10);
            else
                fail("Invalid Unicode escape.");
        }

        return value;
    }

    std::string parse_string()
    {
        if (!consume('"'))
            fail("Expected string.");

        std::string result;

        while (position_ < input_.size())
        {
            const unsigned char c =
                static_cast<unsigned char>(input_[position_++]);

            if (c == '"')
                return result;

            if (c < 0x20)
                fail("Unescaped control character in string.");

            if (c != '\\')
            {
                result += static_cast<char>(c);
                continue;
            }

            if (position_ >= input_.size())
                fail("Incomplete string escape.");

            const char escaped = input_[position_++];

            switch (escaped)
            {
                case '"': result += '"'; break;
                case '\\': result += '\\'; break;
                case '/': result += '/'; break;
                case 'b': result += '\b'; break;
                case 'f': result += '\f'; break;
                case 'n': result += '\n'; break;
                case 'r': result += '\r'; break;
                case 't': result += '\t'; break;

                case 'u':
                {
                    unsigned int codepoint = parse_hex4();

                    if (codepoint >= 0xD800 &&
                        codepoint <= 0xDBFF)
                    {
                        if (input_.size() - position_ < 6 ||
                            input_[position_] != '\\' ||
                            input_[position_ + 1] != 'u')
                        {
                            fail("Missing Unicode low surrogate.");
                        }

                        position_ += 2;

                        const unsigned int low = parse_hex4();

                        if (low < 0xDC00 || low > 0xDFFF)
                            fail("Invalid Unicode low surrogate.");

                        codepoint = 0x10000 +
                            ((codepoint - 0xD800) << 10) +
                            (low - 0xDC00);
                    }
                    else if (codepoint >= 0xDC00 &&
                             codepoint <= 0xDFFF)
                    {
                        fail("Unexpected Unicode low surrogate.");
                    }

                    append_utf8(result, codepoint);
                    break;
                }

                default:
                    fail("Invalid string escape.");
            }
        }

        fail("Unterminated JSON string.");
    }

    JsonValue parse_array()
    {
        consume('[');

        JsonValue::Array values;

        skip_whitespace();

        if (consume(']'))
            return JsonValue(values);

        while (true)
        {
            values.push_back(parse_value());

            skip_whitespace();

            if (consume(']'))
                break;

            if (!consume(','))
                fail("Expected ',' in JSON array.");

            skip_whitespace();
        }

        return JsonValue(values);
    }

    JsonValue parse_object()
    {
        consume('{');

        JsonValue::Object values;

        skip_whitespace();

        if (consume('}'))
            return JsonValue(values);

        while (true)
        {
            skip_whitespace();

            if (peek() != '"')
                fail("Expected string key in JSON object.");

            std::string key = parse_string();

            skip_whitespace();

            if (!consume(':'))
                fail("Expected ':' after JSON object key.");

            JsonValue value = parse_value();

            if (!values.emplace(key, std::move(value)).second)
                fail("Duplicate JSON object key.");

            skip_whitespace();

            if (consume('}'))
                break;

            if (!consume(','))
                fail("Expected ',' in JSON object.");

            skip_whitespace();
        }

        return JsonValue(values);
    }
};

}

JsonValue JsonParser::parse(const std::string& json)
{
    return Parser(json).parse();
}

}