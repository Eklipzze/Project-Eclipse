// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/terminal.h>

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace eclipse::platform {

    namespace {

        // Returns the old encoding, or 0 if nothing changed
        unsigned int switchToUtf8()
        {
#ifdef _WIN32
            const UINT oldEncoding = GetConsoleOutputCP(); // 0 without a terminal
            if (oldEncoding != 0 && SetConsoleOutputCP(CP_UTF8)) {
                return oldEncoding;
            }
#endif
            return 0;
        }

        void switchBack([[maybe_unused]] unsigned int oldEncoding)
        {
#ifdef _WIN32
            if (oldEncoding != 0) {
                SetConsoleOutputCP(oldEncoding);
            }
#endif
        }
    } // namespace

    Utf8Terminal::Utf8Terminal() : m_oldEncoding(switchToUtf8()) {}

    Utf8Terminal::~Utf8Terminal()
    {
        switchBack(m_oldEncoding);
    }
} // namespace eclipse::platform
