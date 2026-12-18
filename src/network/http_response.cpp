#include "network/http_response.hpp"
#include "utils/utils.hpp"
#include <chrono>
#include <map>
#include <stdexcept>
//---------------------------------------------------------------------------
// AnyBlob - Universal Cloud Object Storage Library
// Dominik Durner, 2024
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
// SPDX-License-Identifier: MPL-2.0
//---------------------------------------------------------------------------
namespace anyblob::network {
//---------------------------------------------------------------------------
using namespace std;
//---------------------------------------------------------------------------
string_view HttpResponse::getHeader(string_view name) const
// Get a header value by its case-insensitive name, empty when absent
{
    for (const auto& [key, value] : headers) {
        if (utils::equalsIgnoreCase(key, name))
            return value;
    }
    return {};
}
//---------------------------------------------------------------------------
uint64_t HttpResponse::getObjectSize() const
// Get the size of the object
{
    uint64_t size = 0;
    // A ranged response reports the total size behind the slash
    if (auto range = getHeader("Content-Range"); !range.empty()) {
        if (auto pos = range.find_last_of('/'); pos != string_view::npos)
            from_chars(range.data() + pos + 1, range.data() + range.size(), size);
        return size;
    }
    if (auto length = getHeader("Content-Length"); !length.empty())
        from_chars(length.data(), length.data() + length.size(), size);
    return size;
}
//---------------------------------------------------------------------------
chrono::seconds HttpResponse::retryAfter() const
// Get the delay the endpoint asks for
{
    auto delay = getHeader("Retry-After");
    if (delay.empty())
        return chrono::seconds(0);
    uint32_t seconds = 0;
    auto parsed = from_chars(delay.data(), delay.data() + delay.size(), seconds);
    if (parsed.ec != errc() || parsed.ptr != delay.data() + delay.size())
        return chrono::seconds(0);
    return chrono::seconds(seconds);
}
//---------------------------------------------------------------------------
HttpResponse HttpResponse::deserialize(string_view data)
// Deserialize the http header
{
    static constexpr string_view strHttp1_0 = "HTTP/1.0";
    static constexpr string_view strHttp1_1 = "HTTP/1.1";
    static constexpr string_view strNewline = "\r\n";
    static constexpr string_view strHeaderSeperator = ": ";
    static constexpr size_t maxHeaders = 128;

    HttpResponse response;

    string_view line;
    auto firstLine = true;
    while (true) {
        auto pos = data.find(strNewline);
        if (pos == data.npos)
            throw runtime_error("Invalid HttpResponse: Incomplete header!");

        line = data.substr(0, pos);
        data = data.substr(pos + strNewline.size());
        if (line.empty()) {
            if (!firstLine)
                break;
            else
                throw runtime_error("Invalid HttpResponse: Missing first line!");
        }
        if (firstLine) {
            firstLine = false;
            // the http type
            if (line.starts_with(strHttp1_0)) {
                response.type = Type::HTTP_1_0;
            } else if (line.starts_with(strHttp1_1)) {
                response.type = Type::HTTP_1_1;
            } else {
                throw runtime_error("Invalid HttpResponse: Needs to be a HTTP type 1.0 or 1.1!");
            }

            string_view httpType = getResponseType(response.type);
            if (line.size() <= httpType.size() + 1)
                throw runtime_error("Invalid HttpResponse: Missing the status code!");
            line = line.substr(httpType.size() + 1);

            // the response type
            response.code = Code::UNKNOWN;
            for (auto code = static_cast<uint8_t>(Code::OK_200); code <= static_cast<uint8_t>(Code::GATEWAY_TIMEOUT_504); code++) {
                const string_view responseCode = getResponseCode(static_cast<Code>(code));
                if (line.starts_with(responseCode)) {
                    response.code = static_cast<Code>(code);
                }
            }
            // The reason phrase is optional and may vary - use plain number as fallback
            if (response.code == Code::UNKNOWN && line.size() >= 3) {
                // Only accept 3 digits (with space)
                const auto isDigit = [](char c) { return c >= '0' && c <= '9'; };
                if (isDigit(line[0]) && isDigit(line[1]) && isDigit(line[2]) && (line.size() == 3 || line[3] == ' ')) {
                    const auto number = static_cast<uint16_t>((line[0] - '0') * 100 + (line[1] - '0') * 10 + (line[2] - '0'));
                    for (auto code = static_cast<uint8_t>(Code::OK_200); code <= static_cast<uint8_t>(Code::GATEWAY_TIMEOUT_504); code++) {
                        if (getResponseCodeNumber(static_cast<Code>(code)) == number) {
                            response.code = static_cast<Code>(code);
                            break;
                        }
                    }
                }
            }
        } else {
            // headers
            auto keyPos = line.find(strHeaderSeperator);
            string_view key;
            string_view value;
            if (keyPos == line.npos) {
                throw runtime_error("Invalid HttpResponse: Headers need key and value!");
            } else {
                key = line.substr(0, keyPos);
                value = line.substr(keyPos + strHeaderSeperator.size());
            }
            if (response.headers.size() >= maxHeaders)
                throw runtime_error("Invalid HttpResponse: Too many headers!");
            response.headers.emplace(key, value);
        }
    }

    return response;
}
//---------------------------------------------------------------------------
} // namespace anyblob::network
