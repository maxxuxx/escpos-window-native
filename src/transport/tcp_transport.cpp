#include "transport/transport.hpp"

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <limits>
#include <sstream>
#include <string>

namespace escpos {
namespace {

// Errors
std::string BuildSocketError(const char* action, int code)
{
    char* message = 0;
    DWORD flags   = FORMAT_MESSAGE_ALLOCATE_BUFFER |
                    FORMAT_MESSAGE_FROM_SYSTEM |
                    FORMAT_MESSAGE_IGNORE_INSERTS;

    DWORD length = FormatMessageA(
        flags,
        0,
        static_cast<DWORD>(code),
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        reinterpret_cast<LPSTR>(&message),
        0,
        0);

    std::ostringstream text;
    text << (action ? action : "Socket call failed");

    if (length != 0 && message != 0) {
        std::string value = message;
        while (!value.empty()) {
            char last = value[value.size() - 1];
            if (last != '\r' && last != '\n' && last != '.' && last != ' ') {
                break;
            }
            value.erase(value.size() - 1);
        }
        text << " " << value;
    } else {
        text << " error " << code;
    }

    if (message != 0) {
        LocalFree(message);
    }

    return text.str();
}

std::string BuildCurrentSocketError(const char* action)
{
    return BuildSocketError(action, WSAGetLastError());
}

// Helpers
bool SetSocketTimeout(SOCKET socket, uint32_t timeoutMs, std::string& error)
{
    DWORD timeout = timeoutMs;

    if (setsockopt(socket, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout)) == SOCKET_ERROR) {
        error = BuildCurrentSocketError("TCP send timeout setup failed");
        return false;
    }
    if (setsockopt(socket, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout)) == SOCKET_ERROR) {
        error = BuildCurrentSocketError("TCP receive timeout setup failed");
        return false;
    }

    return true;
}

bool SetBlocking(SOCKET socket, bool enabled, std::string& error)
{
    u_long mode = enabled ? 0UL : 1UL;

    if (ioctlsocket(socket, FIONBIO, &mode) == SOCKET_ERROR) {
        error = BuildCurrentSocketError("TCP blocking mode setup failed");
        return false;
    }

    return true;
}

bool WaitForConnect(SOCKET socket, uint32_t timeoutMs, std::string& error)
{
    fd_set writeSet;
    fd_set errorSet;
    FD_ZERO(&writeSet);
    FD_ZERO(&errorSet);
    FD_SET(socket, &writeSet);
    FD_SET(socket, &errorSet);

    timeval timeout;
    timeout.tv_sec  = static_cast<long>(timeoutMs / 1000);
    timeout.tv_usec = static_cast<long>((timeoutMs % 1000) * 1000);

    int selected = select(0, 0, &writeSet, &errorSet, timeoutMs == 0 ? 0 : &timeout);
    if (selected == SOCKET_ERROR) {
        error = BuildCurrentSocketError("TCP connect wait failed");
        return false;
    }
    if (selected == 0) {
        error = "TCP connect timed out";
        return false;
    }

    int socketError = 0;
    int length      = sizeof(socketError);
    if (getsockopt(socket, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&socketError), &length) == SOCKET_ERROR) {
        error = BuildCurrentSocketError("TCP connect result read failed");
        return false;
    }
    if (socketError != 0) {
        error = BuildSocketError("TCP connect failed", socketError);
        return false;
    }

    return true;
}

bool ConnectSocket(SOCKET socket, const sockaddr* address, int addressSize, uint32_t timeoutMs, std::string& error)
{
    if (timeoutMs == 0) {
        if (connect(socket, address, addressSize) == SOCKET_ERROR) {
            error = BuildCurrentSocketError("TCP connect failed");
            return false;
        }

        return true;
    }

    if (!SetBlocking(socket, false, error)) {
        return false;
    }

    int result = connect(socket, address, addressSize);
    if (result == 0) {
        return SetBlocking(socket, true, error);
    }

    int code = WSAGetLastError();
    if (code != WSAEWOULDBLOCK && code != WSAEINPROGRESS && code != WSAEINVAL) {
        error = BuildSocketError("TCP connect failed", code);
        SetBlocking(socket, true, error);
        return false;
    }

    if (!WaitForConnect(socket, timeoutMs, error)) {
        SetBlocking(socket, true, error);
        return false;
    }

    return SetBlocking(socket, true, error);
}

// Transport
class TcpTransport : public ITransport {
public:
    explicit TcpTransport(SOCKET socket)
        : socket_(socket)
    {
    }

    ~TcpTransport()
    {
        std::string error;
        Close(error);
    }

    bool Write(const uint8_t* data, uint32_t size, std::string& error)
    {
        if (socket_ == INVALID_SOCKET) {
            error = "TCP socket is closed";
            return false;
        }
        if (data == 0 && size != 0) {
            error = "TCP write data is required";
            return false;
        }

        uint32_t sent     = 0;
        uint32_t maxChunk = static_cast<uint32_t>(std::numeric_limits<int>::max());

        while (sent < size) {
            uint32_t remaining = size - sent;
            int chunk          = static_cast<int>(remaining > maxChunk ? maxChunk : remaining);
            int written        = send(socket_, reinterpret_cast<const char*>(data + sent), chunk, 0);

            if (written == SOCKET_ERROR) {
                error = BuildCurrentSocketError("TCP write failed");
                return false;
            }
            if (written == 0) {
                error = "TCP write wrote zero bytes";
                return false;
            }

            sent += static_cast<uint32_t>(written);
        }

        return true;
    }

    bool Flush(std::string&)
    {
        return true;
    }

    bool Close(std::string& error)
    {
        if (socket_ == INVALID_SOCKET) {
            return true;
        }

        SOCKET socket = socket_;
        socket_       = INVALID_SOCKET;

        if (closesocket(socket) == SOCKET_ERROR) {
            error = BuildCurrentSocketError("TCP close failed");
            WSACleanup();
            return false;
        }

        WSACleanup();
        return true;
    }

private:
    SOCKET socket_;
};

}

// Factory
std::unique_ptr<ITransport> OpenTcpTransport(
    const char*  host,
    uint16_t     port,
    uint32_t     timeoutMs,
    std::string& error)
{
    if (host == 0 || host[0] == '\0') {
        error = "TCP host is required";
        return std::unique_ptr<ITransport>();
    }
    if (port == 0) {
        error = "TCP port is required";
        return std::unique_ptr<ITransport>();
    }

    WSADATA data;
    int startup = WSAStartup(MAKEWORD(2, 2), &data);
    if (startup != 0) {
        error = BuildSocketError("TCP startup failed", startup);
        return std::unique_ptr<ITransport>();
    }

    std::ostringstream portText;
    portText << port;

    addrinfo hints;
    ZeroMemory(&hints, sizeof(hints));
    hints.ai_family   = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    addrinfo* addresses = 0;
    int result          = getaddrinfo(host, portText.str().c_str(), &hints, &addresses);
    if (result != 0) {
        error = BuildSocketError("TCP address lookup failed", result);
        WSACleanup();
        return std::unique_ptr<ITransport>();
    }

    std::string lastError = "TCP connect failed";
    for (addrinfo* item = addresses; item != 0; item = item->ai_next) {
        SOCKET socket = ::socket(item->ai_family, item->ai_socktype, item->ai_protocol);
        if (socket == INVALID_SOCKET) {
            lastError = BuildCurrentSocketError("TCP socket create failed");
            continue;
        }

        if (!SetSocketTimeout(socket, timeoutMs, lastError)) {
            closesocket(socket);
            continue;
        }

        if (ConnectSocket(socket, item->ai_addr, static_cast<int>(item->ai_addrlen), timeoutMs, lastError)) {
            freeaddrinfo(addresses);
            return std::unique_ptr<ITransport>(new TcpTransport(socket));
        }

        closesocket(socket);
    }

    freeaddrinfo(addresses);
    WSACleanup();
    error = lastError;
    return std::unique_ptr<ITransport>();
}

}

#else

namespace escpos {

// Factory
std::unique_ptr<ITransport> OpenTcpTransport(
    const char*,
    uint16_t,
    uint32_t,
    std::string& error)
{
    error = "TCP transport is not supported on non Windows builds";
    return std::unique_ptr<ITransport>();
}

}

#endif
