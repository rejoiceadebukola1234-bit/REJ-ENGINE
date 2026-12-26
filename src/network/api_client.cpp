#include "rej/network/api_client.hpp"

#include "rej/network/http_request.hpp"
#include "rej/network/json_parser.hpp"
#include "rej/network/json_writer.hpp"

#include <stdexcept>

namespace rej {

JsonValue ApiClient::get(const std::string& url)
{
    HttpResponse response = http_client_.get(url);

    if (!response.success)
    {
        throw std::runtime_error(
            "API GET failed: " + response.error_message
        );
    }

    return JsonParser::parse(response.body);
}

JsonValue ApiClient::post(
    const std::string& url,
    const JsonValue& data
)
{
    HttpRequest request;

    request.method = HttpMethod::Post;
    request.url = url;
    request.headers["Content-Type"] = "application/json";
    request.body = JsonWriter::stringify(data);

    HttpResponse response = http_client_.send(request);

    if (!response.success)
    {
        throw std::runtime_error(
            "API POST failed: " + response.error_message
        );
    }

    return JsonParser::parse(response.body);
}

}