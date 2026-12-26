#pragma once

#include <string>
#include <unordered_map>

namespace rej {

enum class HttpMethod
{
    Get,
    Post,
    Put,
    Delete
};

struct HttpRequest
{
    HttpMethod method = HttpMethod::Get;

    std::string url;

    std::unordered_map<std::string, std::string> headers;

    std::string body;

    long timeout_seconds = 30;
};

}