#include "rej/network/async_api_client.hpp"

#include <future>
#include <utility>

namespace rej {

std::future<JsonValue> AsyncApiClient::get(
    const std::string& url
)
{
    return std::async(
        std::launch::async,
        [this, url]() {
            return api_client_.get(url);
        }
    );
}

std::future<JsonValue> AsyncApiClient::post(
    const std::string& url,
    const JsonValue& data
)
{
    return std::async(
        std::launch::async,
        [this, url, data]() {
            return api_client_.post(url, data);
        }
    );
}

}