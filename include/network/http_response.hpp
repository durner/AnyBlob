#pragma once
#include <chrono>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
//---------------------------------------------------------------------------
// AnyBlob - Universal Cloud Object Storage Library
// Dominik Durner, 2024
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
// SPDX-License-Identifier: MPL-2.0
//---------------------------------------------------------------------------
namespace anyblob {
//---------------------------------------------------------------------------
namespace utils {
template <typename T>
class DataVector;
}
//---------------------------------------------------------------------------
namespace network {
//---------------------------------------------------------------------------
/// Implements an helper to deserialize http responses
struct HttpResponse {
    /// Important error codes
    enum class Code : uint8_t {
        OK_200,
        CREATED_201,
        NO_CONTENT_204,
        PARTIAL_CONTENT_206,
        MOVED_PERMANENTLY_301,
        FOUND_302,
        SEE_OTHER_303,
        TEMPORARY_REDIRECT_307,
        PERMANENT_REDIRECT_308,
        BAD_REQUEST_400,
        UNAUTHORIZED_401,
        FORBIDDEN_403,
        NOT_FOUND_404,
        CONFLICT_409,
        LENGTH_REQUIRED_411,
        RANGE_NOT_SATISFIABLE_416,
        TOO_MANY_REQUESTS_429,
        INTERNAL_SERVER_ERROR_500,
        BAD_GATEWAY_502,
        SERVICE_UNAVAILABLE_503,
        SLOW_DOWN_503,
        GATEWAY_TIMEOUT_504,
        UNKNOWN = 255
    };
    enum class Type : uint8_t {
        HTTP_1_0,
        HTTP_1_1
    };
    /// The headers - need to be without trailing and leading whitespaces
    std::map<std::string, std::string> headers;
    /// The method
    Code code;
    /// The type
    Type type;

    /// Get the request method
    static constexpr std::string_view getResponseCode(const Code& code) noexcept {
        switch (code) {
            case Code::OK_200: return "200 OK";
            case Code::CREATED_201: return "201 Created";
            case Code::NO_CONTENT_204: return "204 No Content";
            case Code::PARTIAL_CONTENT_206: return "206 Partial Content";
            case Code::MOVED_PERMANENTLY_301: return "301 Moved Permanently";
            case Code::FOUND_302: return "302 Found";
            case Code::SEE_OTHER_303: return "303 See Other";
            case Code::TEMPORARY_REDIRECT_307: return "307 Temporary Redirect";
            case Code::PERMANENT_REDIRECT_308: return "308 Permanent Redirect";
            case Code::BAD_REQUEST_400: return "400 Bad Request";
            case Code::UNAUTHORIZED_401: return "401 Unauthorized";
            case Code::FORBIDDEN_403: return "403 Forbidden";
            case Code::NOT_FOUND_404: return "404 Not Found";
            case Code::CONFLICT_409: return "409 Conflict";
            case Code::LENGTH_REQUIRED_411: return "411 Length Required";
            case Code::RANGE_NOT_SATISFIABLE_416: return "416 Range Not Satisfiable";
            case Code::TOO_MANY_REQUESTS_429: return "429 Too Many Requests";
            case Code::INTERNAL_SERVER_ERROR_500: return "500 Internal Server Error";
            case Code::BAD_GATEWAY_502: return "502 Bad Gateway";
            case Code::SERVICE_UNAVAILABLE_503: return "503 Service Unavailable";
            case Code::SLOW_DOWN_503: return "503 Slow Down";
            case Code::GATEWAY_TIMEOUT_504: return "504 Gateway Timeout";
            default: return "UNKNOWN";
        }
    }

    /// Get the request method number
    static constexpr uint64_t getResponseCodeNumber(const Code& code) noexcept {
        switch (code) {
            case Code::OK_200: return 200;
            case Code::CREATED_201: return 201;
            case Code::NO_CONTENT_204: return 204;
            case Code::PARTIAL_CONTENT_206: return 206;
            case Code::MOVED_PERMANENTLY_301: return 301;
            case Code::FOUND_302: return 302;
            case Code::SEE_OTHER_303: return 303;
            case Code::TEMPORARY_REDIRECT_307: return 307;
            case Code::PERMANENT_REDIRECT_308: return 308;
            case Code::BAD_REQUEST_400: return 400;
            case Code::UNAUTHORIZED_401: return 401;
            case Code::FORBIDDEN_403: return 403;
            case Code::NOT_FOUND_404: return 404;
            case Code::CONFLICT_409: return 409;
            case Code::LENGTH_REQUIRED_411: return 411;
            case Code::RANGE_NOT_SATISFIABLE_416: return 416;
            case Code::TOO_MANY_REQUESTS_429: return 429;
            case Code::INTERNAL_SERVER_ERROR_500: return 500;
            case Code::BAD_GATEWAY_502: return 502;
            case Code::SERVICE_UNAVAILABLE_503:
            case Code::SLOW_DOWN_503: return 503;
            case Code::GATEWAY_TIMEOUT_504: return 504;
            default: return 0;
        }
    }
    /// Get the request type
    static constexpr std::string_view getResponseType(const Type& type) noexcept {
        switch (type) {
            case Type::HTTP_1_0: return "HTTP/1.0";
            case Type::HTTP_1_1: return "HTTP/1.1";
            default: return "UNKNOWN";
        }
    }
    /// Check for successful operation 2xx operations
    static constexpr auto checkSuccess(const Code& code) {
        return (code == Code::OK_200 || code == Code::CREATED_201 || code == Code::NO_CONTENT_204 || code == Code::PARTIAL_CONTENT_206);
    }
    /// Check if the result has no content
    static constexpr auto withoutContent(const Code& code) {
        return code == Code::NO_CONTENT_204;
    }
    /// Check for transient errors that are worth retrying
    static constexpr auto checkRetryable(const Code& code) {
        return (code == Code::TOO_MANY_REQUESTS_429 || code == Code::INTERNAL_SERVER_ERROR_500 || code == Code::BAD_GATEWAY_502 || code == Code::SERVICE_UNAVAILABLE_503 || code == Code::SLOW_DOWN_503 || code == Code::GATEWAY_TIMEOUT_504);
    }
    /// Get a header value by its case-insensitive name, empty when absent
    [[nodiscard]] std::string_view getHeader(std::string_view name) const;
    /// Get the size of the object
    [[nodiscard]] uint64_t getObjectSize() const;
    /// Get the delay the endpoint asks for
    [[nodiscard]] std::chrono::seconds retryAfter() const;
    /// Deserialize the response
    [[nodiscard]] static HttpResponse deserialize(std::string_view data);
};
//---------------------------------------------------------------------------
} // namespace network
} // namespace anyblob
