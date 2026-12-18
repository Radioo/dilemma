#include "core/https_get.h"

#include <windows.h>

#include <winhttp.h>

#include <memory>

namespace dilemma {

namespace {

constexpr int step_timeout_ms = 5000;
constexpr const wchar_t* client_name = L"dilemma";

struct CloseInternet {
    void operator()(HINTERNET handle) const { WinHttpCloseHandle(handle); }
};

using Internet = std::unique_ptr<void, CloseInternet>;

Internet open_session()
{
    Internet session(
        WinHttpOpen(client_name, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
    if (session) {
        DWORD protocols = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2;
        WinHttpSetOption(session.get(), WINHTTP_OPTION_SECURE_PROTOCOLS, &protocols, sizeof(protocols));
        WinHttpSetTimeouts(session.get(), step_timeout_ms, step_timeout_ms, step_timeout_ms, step_timeout_ms);
    }
    return session;
}

bool answered_ok(HINTERNET request)
{
    if (WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) == FALSE
        || WinHttpReceiveResponse(request, nullptr) == FALSE) {
        return false;
    }
    DWORD status = 0;
    DWORD size = sizeof(status);
    WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
        &status, &size, WINHTTP_NO_HEADER_INDEX);
    return status == HTTP_STATUS_OK;
}

std::optional<std::string> read_body(HINTERNET request)
{
    std::string body;
    DWORD available = 0;
    while (WinHttpQueryDataAvailable(request, &available) != FALSE) {
        if (available == 0) {
            return body;
        }
        std::string part(available, '\0');
        DWORD received = 0;
        if (WinHttpReadData(request, part.data(), available, &received) == FALSE) {
            break;
        }
        body.append(part, 0, received);
    }
    return std::nullopt;
}

}

std::optional<std::string> https_get(const HttpsAddress& address)
{
    const Internet session = open_session();
    if (!session) {
        return std::nullopt;
    }
    const Internet connection(WinHttpConnect(session.get(), address.host.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0));
    if (!connection) {
        return std::nullopt;
    }
    const Internet request(WinHttpOpenRequest(connection.get(), L"GET", address.path.c_str(), nullptr,
        WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE));
    if (!request || !answered_ok(request.get())) {
        return std::nullopt;
    }
    return read_body(request.get());
}

}
