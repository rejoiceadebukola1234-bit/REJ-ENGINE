#pragma once

#include "rej/network/json_value.hpp"

#include <string>

namespace rej {

class JsonWriter
{
public:
    static std::string stringify(const JsonValue& value);

};

}