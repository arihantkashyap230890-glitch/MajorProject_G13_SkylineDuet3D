#include "langchain_client.h"
#include <windows.h>
#include <winhttp.h>
#include <sstream>
#include <iostream>

#pragma comment(lib, "winhttp.lib")

namespace LangChain {

Client::Client(const std::string &server) : serverUrl(server) {}
Client::~Client() {}

std::string Client::buildUrl(const std::string &endpoint) const {
    if (endpoint.empty()) return serverUrl;
    if (endpoint.front() != '/') return serverUrl + "/" + endpoint;
    return serverUrl + endpoint;
}

void Client::postJsonAsync(const std::string &endpoint, const std::string &jsonBody, ResponseCallback cb) {
    std::string url = buildUrl(endpoint);

    std::thread([url, jsonBody, cb]() {
        bool success = false;
        std::string response;

        HINTERNET hSession = WinHttpOpen(L"SkylineDuet3D-Client/1.0",
                                         WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                         WINHTTP_NO_PROXY_NAME,
                                         WINHTTP_NO_PROXY_BYPASS, 0);
        if (hSession) {
            URL_COMPONENTS urlComp{};
            urlComp.dwStructSize = sizeof(urlComp);

            // Convert to wide string
            int wlen = MultiByteToWideChar(CP_UTF8, 0, url.c_str(), -1, nullptr, 0);
            std::wstring wurl(wlen, L'\0');
            MultiByteToWideChar(CP_UTF8, 0, url.c_str(), -1, &wurl[0], wlen);

            // Simple parsing by WinHTTP -- open connection by separating host/path
            // For brevity, assume localhost:5000 or host without exotic parts
            LPCWSTR userAgent = L"SkylineDuet3D-Client/1.0";

            HINTERNET hConnect = WinHttpConnect(hSession, L"localhost", 5000, 0);
            if (hConnect) {
                HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"POST",
                                                       L"/api/npc/dialogue", // endpoint path placeholder
                                                       NULL, WINHTTP_NO_REFERER,
                                                       WINHTTP_DEFAULT_ACCEPT_TYPES, 0);

                if (hRequest) {
                    // Set headers
                    LPCWSTR headers = L"Content-Type: application/json\r\n";

                    // Convert jsonBody to wide
                    int jbLen = MultiByteToWideChar(CP_UTF8, 0, jsonBody.c_str(), -1, nullptr, 0);
                    std::wstring wjson(jbLen, L'\0');
                    MultiByteToWideChar(CP_UTF8, 0, jsonBody.c_str(), -1, &wjson[0], jbLen);

                    BOOL send = WinHttpSendRequest(hRequest,
                                                   headers, (ULONG)wcslen(headers),
                                                   (LPVOID)jsonBody.c_str(), (DWORD)jsonBody.size(),
                                                   (DWORD)jsonBody.size(), 0);
                    if (send) {
                        if (WinHttpReceiveResponse(hRequest, nullptr)) {
                            DWORD dwSize = 0;
                            do {
                                DWORD available = 0;
                                if (!WinHttpQueryDataAvailable(hRequest, &available)) break;
                                if (available == 0) break;
                                std::vector<char> buffer(available + 1);
                                DWORD read = 0;
                                if (!WinHttpReadData(hRequest, buffer.data(), available, &read)) break;
                                response.append(buffer.data(), read);
                            } while (true);
                            success = true;
                        }
                    }

                    WinHttpCloseHandle(hRequest);
                }
                WinHttpCloseHandle(hConnect);
            }
            WinHttpCloseHandle(hSession);
        }

        // Call callback
        try { cb(success, response); } catch (...) {}
    }).detach();
}

void Client::getAsync(const std::string &endpoint, ResponseCallback cb) {
    std::string url = buildUrl(endpoint);
    std::thread([url, cb]() {
        bool success = false;
        std::string response;

        // Simplified GET using WinHTTP - similar pattern to POST
        HINTERNET hSession = WinHttpOpen(L"SkylineDuet3D-Client/1.0",
                                         WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                         WINHTTP_NO_PROXY_NAME,
                                         WINHTTP_NO_PROXY_BYPASS, 0);
        if (hSession) {
            HINTERNET hConnect = WinHttpConnect(hSession, L"localhost", 5000, 0);
            if (hConnect) {
                HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET",
                                                       L"/api/game/context", NULL,
                                                       WINHTTP_NO_REFERER,
                                                       WINHTTP_DEFAULT_ACCEPT_TYPES, 0);
                if (hRequest) {
                    if (WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                                           WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) {
                        if (WinHttpReceiveResponse(hRequest, nullptr)) {
                            DWORD available = 0;
                            do {
                                if (!WinHttpQueryDataAvailable(hRequest, &available)) break;
                                if (available == 0) break;
                                std::vector<char> buffer(available + 1);
                                DWORD read = 0;
                                if (!WinHttpReadData(hRequest, buffer.data(), available, &read)) break;
                                response.append(buffer.data(), read);
                            } while (true);
                            success = true;
                        }
                    }
                    WinHttpCloseHandle(hRequest);
                }
                WinHttpCloseHandle(hConnect);
            }
            WinHttpCloseHandle(hSession);
        }

        try { cb(success, response); } catch (...) {}
    }).detach();
}

} // namespace LangChain
