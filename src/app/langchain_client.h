#pragma once

// Lightweight asynchronous HTTP client for Windows using WinHTTP
// Provides simple POST/GET JSON calls to the LangChain backend without blocking

#include <functional>
#include <string>
#include <thread>
#include <mutex>

namespace LangChain {

using ResponseCallback = std::function<void(bool success, const std::string &response)>;

class Client {
public:
    Client(const std::string &server = "http://localhost:5000");
    ~Client();

    // Asynchronous POST with JSON body. Callback runs on a background thread.
    void postJsonAsync(const std::string &endpoint, const std::string &jsonBody, ResponseCallback cb);

    // Asynchronous GET. Callback runs on a background thread.
    void getAsync(const std::string &endpoint, ResponseCallback cb);

    // Utility: build full URL from endpoint
    std::string buildUrl(const std::string &endpoint) const;

private:
    std::string serverUrl;

    // Prevent copying
    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;
};

} // namespace LangChain
