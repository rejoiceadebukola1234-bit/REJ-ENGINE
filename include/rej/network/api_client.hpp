#pragma once

#include "rej/network/http_client.hpp"
#include "rej/network/json_value.hpp"

#include <string>

namespace rej {

class ApiClient {
public:
    JsonValue get(const std::string& url);

    JsonValue post(
        const std::string& url,
        const JsonValue& data
    );

private:
    HttpClient http_client_;
};

}