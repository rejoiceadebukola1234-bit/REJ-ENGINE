#include "rej/network/json_writer.hpp"

#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace rej {

namespace {

void write_string(
    std::ostringstream& output,
    const std::string& value
)
{
    output << '"';

    for (unsigned char c : value)
    {
        switch (c)
        {
            case '"':  output << "\\\""; break;
            case '\\': output << "\\\\"; break;
            case '\b': output << "\\b"; break;
            case '\f': output << "\\f"; break;
            case '\n': output << "\\n"; break;
            case '\r': output << "\\r"; break;
            case '\t': output << "\\t"; break;

            default:
                if (c < 0x20)
                {
                    const char* hex = "0123456789abcdef";

                    output << "\\u00"
                           << hex[(c >> 4) & 0x0F]
                           << hex[c & 0x0F];
                }
                else
                {
                    output << static_cast<char>(c);
                }
        }
    }

    output << '"';
}

void write_value(
    std::ostringstream& output,
    const JsonValue& value
)
{
    switch (value.type())
    {
        case JsonType::Null:
            output << "null";
            break;

        case JsonType::Boolean:
            output << (value.as_boolean() ? "true" : "false");
            break;

        case JsonType::Number:
        {
            const double number = value.as_number();

            if (!std::isfinite(number))
                throw std::runtime_error(
                    "JSON cannot represent a non-finite number."
                );

            output << std::setprecision(17) << number;
            break;
        }

        case JsonType::String:
            write_string(output, value.as_string());
            break;

        case JsonType::Array:
        {
            output << '[';

            const auto& array = value.as_array();

            for (std::size_t i = 0; i < array.size(); ++i)
            {
                if (i > 0)
                    output << ',';

                write_value(output, array[i]);
            }

            output << ']';
            break;
        }

        case JsonType::Object:
        {
            output << '{';

            const auto& object = value.as_object();

            bool first = true;

            for (const auto& item : object)
            {
                if (!first)
                    output << ',';

                first = false;

                write_string(output, item.first);
                output << ':';

                write_value(output, item.second);
            }

            output << '}';
            break;
        }
    }
}

}

std::string JsonWriter::stringify(const JsonValue& value)
{
    std::ostringstream output;

    write_value(output, value);

    return output.str();
}

}