#ifndef ESCPOS_WINDOWS_ERROR_HPP
#define ESCPOS_WINDOWS_ERROR_HPP

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <string>

namespace escpos {

inline std::string BuildWindowsError(const char* action)
{
    DWORD code     = GetLastError();
    char* message  = 0;
    DWORD flags    = FORMAT_MESSAGE_ALLOCATE_BUFFER |
                     FORMAT_MESSAGE_FROM_SYSTEM |
                     FORMAT_MESSAGE_IGNORE_INSERTS;

    DWORD length = FormatMessageA(
        flags,
        0,
        code,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        reinterpret_cast<LPSTR>(&message),
        0,
        0);

    std::string text = action ? action : "Windows call failed";
    if (length != 0 && message != 0) {
        text += " ";
        text += message;
        while (!text.empty()) {
            char last = text[text.size() - 1];
            if (last != '\r' && last != '\n' && last != '.' && last != ' ') {
                break;
            }
            text.erase(text.size() - 1);
        }
    } else {
        text += " error ";
        text += std::to_string(static_cast<unsigned long long>(code));
    }

    if (message != 0) {
        LocalFree(message);
    }

    return text;
}

}
#endif

#endif
