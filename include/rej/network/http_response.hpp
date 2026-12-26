#pragma once

#include <string>
#include <unordered_map>

namespace rej {

struct HttpResponse
{
    long status_code = 0;

    std::unordered_map<std::string, std::string> headers;

    std::string body;

    bool success = false;

    std::string error_message;
};

}