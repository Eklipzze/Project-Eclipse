// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/thread_name.h>

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <pthread.h>
#endif

namespace eclipse::platform {

    void setThreadName(std::string_view name)
    {
        std::string text;
        for (const char c : name) {
            text += c >= ' ' && c <= '~' ? c : '?';
        }

        // Errors are ignored because a thread also works without a name
#ifdef _WIN32
        const std::wstring wideText(text.begin(), text.end());
        (void)SetThreadDescription(GetCurrentThread(), wideText.c_str());
#else
        // Linux refuses longer names
        (void)pthread_setname_np(pthread_self(), text.substr(0, 15).c_str());
#endif
    }

    std::string threadName()
    {
#ifdef _WIN32
        wchar_t* wideText = nullptr;
        if (FAILED(GetThreadDescription(GetCurrentThread(), &wideText))) {
            return {};
        }

        std::string text;
        for (const wchar_t* c = wideText; *c != L'\0'; ++c) {
            text += *c >= L' ' && *c <= L'~' ? static_cast<char>(*c) : '?';
        }
        LocalFree(wideText);
        return text;
#else
        char text[16] = {}; // 15 characters and the end
        (void)pthread_getname_np(pthread_self(), text, sizeof(text));
        return text;

#endif
    }
} // namespace eclipse::platform
