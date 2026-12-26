#pragma once

#include "rej/network/json_value.hpp"

#include <stdexcept>
#include <string>

namespace rej {

class JsonParseError : public std::runtime_error
{
public:
    explicit JsonParseError(const std::string& message);
};

class JsonParser
{
public:
    static JsonValue parse(const std::string& json);
};

}