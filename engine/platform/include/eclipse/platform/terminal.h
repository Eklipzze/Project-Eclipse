// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

namespace eclipse::platform {

    /*
    * Makes the terminal show letters of every language for as long as this exists. Our texts
    * are UTF-8, but Windows terminals expect an older encoding, and show é as garbage.
    *
    * Create it first in main(). Does nothing on Linux, or if there is no terminal.
    *
    * Implements: NF-01, NF-09
    */
    class Utf8Terminal {
    public:
        Utf8Terminal();

        // Puts the old setting back, because other programs use the terminal after us
        ~Utf8Terminal();

        Utf8Terminal(const Utf8Terminal&) = delete;
        Utf8Terminal& operator=(const Utf8Terminal&) = delete;

    private:
        unsigned int m_oldEncoding; // 0 if there is nothing to put back
    };
} // namespace eclipse::platform
