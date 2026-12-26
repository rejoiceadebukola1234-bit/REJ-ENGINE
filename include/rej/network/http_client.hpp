#pragma once

#include "rej/network/http_request.hpp"
#include "rej/network/http_response.hpp"

namespace rej {

class HttpClient
{
public:
    HttpResponse send(const HttpRequest& request);

    HttpResponse get(const std::string& url);

    HttpResponse post(
        const std::string& url,
        const std::string& body
    );
};

}