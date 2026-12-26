#include "rej/network/http_client.hpp"

#include <curl/curl.h>

#include <algorithm>
#include <cctype>
#include <string>

namespace rej {

namespace {

struct CurlGlobal
{
    bool initialized;

    CurlGlobal()
        : initialized(curl_global_init(CURL_GLOBAL_DEFAULT) == CURLE_OK)
    {
    }
};

bool initialize_curl()
{
    static CurlGlobal global;
    return global.initialized;
}

size_t write_callback(
    char* data,
    size_t size,
    size_t count,
    void* userdata
)
{
    auto* response = static_cast<HttpResponse*>(userdata);

    const size_t bytes = size * count;
    response->body.append(data, bytes);

    return bytes;
}

size_t header_callback(
    char* data,
    size_t size,
    size_t count,
    void* userdata
)
{
    auto* response = static_cast<HttpResponse*>(userdata);

    const size_t bytes = size * count;
    std::string line(data, bytes);

    const auto separator = line.find(':');

    if (separator != std::string::npos)
    {
        std::string key = line.substr(0, separator);
        std::string value = line.substr(separator + 1);

        key.erase(
            std::remove_if(key.begin(), key.end(),
                [](unsigned char c) { return std::isspace(c); }),
            key.end()
        );

        const auto first = value.find_first_not_of(" \t\r\n");

        if (first != std::string::npos)
        {
            value.erase(0, first);
        }

        const auto last = value.find_last_not_of(" \t\r\n");

        if (last != std::string::npos)
        {
            value.erase(last + 1);
        }

        response->headers[key] = value;
    }

    return bytes;
}

}

HttpResponse HttpClient::send(const HttpRequest& request)
{
    HttpResponse response;

    if (!initialize_curl())
    {
        response.error_message = "Failed to initialize libcurl.";
        return response;
    }

    if (request.url.rfind("https://", 0) != 0)
    {
        response.error_message = "Only HTTPS URLs are supported.";
        return response;
    }

    CURL* curl = curl_easy_init();

    if (!curl)
    {
        response.error_message = "Failed to create HTTP connection.";
        return response;
    }

    curl_slist* request_headers = nullptr;

    for (const auto& header : request.headers)
    {
        const std::string value =
            header.first + ": " + header.second;

        request_headers = curl_slist_append(
            request_headers,
            value.c_str()
        );
    }

    curl_easy_setopt(curl, CURLOPT_URL, request.url.c_str());

    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, request_headers);

    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

    curl_easy_setopt(curl, CURLOPT_HEADERFUNCTION, header_callback);
    curl_easy_setopt(curl, CURLOPT_HEADERDATA, &response);

    curl_easy_setopt(curl, CURLOPT_TIMEOUT, request.timeout_seconds);

    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 5L);

    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);

    switch (request.method)
    {
        case HttpMethod::Get:
            curl_easy_setopt(curl, CURLOPT_HTTPGET, 1L);
            break;

        case HttpMethod::Post:
            curl_easy_setopt(curl, CURLOPT_POST, 1L);
            curl_easy_setopt(
                curl, CURLOPT_POSTFIELDS, request.body.c_str()
            );
            curl_easy_setopt(
                curl, CURLOPT_POSTFIELDSIZE,
                static_cast<long>(request.body.size())
            );
            break;

        case HttpMethod::Put:
            curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "PUT");
            curl_easy_setopt(
                curl, CURLOPT_POSTFIELDS, request.body.c_str()
            );
            curl_easy_setopt(
                curl, CURLOPT_POSTFIELDSIZE,
                static_cast<long>(request.body.size())
            );
            break;

        case HttpMethod::Delete:
            curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "DELETE");
            break;
    }

    const CURLcode result = curl_easy_perform(curl);

    if (result == CURLE_OK)
    {
        curl_easy_getinfo(
            curl,
            CURLINFO_RESPONSE_CODE,
            &response.status_code
        );

        response.success =
            response.status_code >= 200 &&
            response.status_code < 300;
    }
    else
    {
        response.error_message = curl_easy_strerror(result);
    }

    curl_slist_free_all(request_headers);
    curl_easy_cleanup(curl);

    return response;
}

HttpResponse HttpClient::get(const std::string& url)
{
    HttpRequest request;
    request.method = HttpMethod::Get;
    request.url = url;

    return send(request);
}

HttpResponse HttpClient::post(
    const std::string& url,
    const std::string& body
)
{
    HttpRequest request;
    request.method = HttpMethod::Post;
    request.url = url;
    request.body = body;

    return send(request);
}

}