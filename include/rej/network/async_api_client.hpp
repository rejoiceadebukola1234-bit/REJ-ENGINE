#pragma once

#include "rej/network/api_client.hpp"

#include <future>
#include <string>

namespace rej {

class AsyncApiClient {
public:
    std::future<JsonValue> get(
        const std::string& url
    );

    std::future<JsonValue> post(
        const std::string& url,
        const JsonValue& data
    );

private:
    ApiClient api_client_;
};

}