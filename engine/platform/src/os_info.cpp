// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/os_info.h>

#include <SDL3/SDL_cpuinfo.h>
#include <SDL3/SDL_platform.h>

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <fstream>
#endif

namespace eclipse::platform {

    namespace {

        // Returns an empty text if the system doesn't tell
        std::string processorName()
        {
#ifdef _WIN32
            char name[256] = {};
            DWORD size = sizeof(name);
            const LSTATUS status = RegGetValueA(HKEY_LOCAL_MACHINE,
                "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", "ProcessorNameString",
                RRF_RT_REG_SZ, nullptr, name, &size);
            return status == ERROR_SUCCESS ? name : "";
#else
            // Has a line such as "model name : AMD Ryzen 7 5800X" for every thread
            std::ifstream file("/proc/cpuinfo");
            std::string line;
            while (std::getline(file, line)) {
                const std::size_t colon = line.find(':');
                if (line.starts_with("model name") && colon != std::string::npos) {
                    return line.substr(colon + 1);
                }
            }
            return "";
#endif
        }
    } // namespace

    const char* osName()
    {
        return SDL_GetPlatform();
    }

    ComputerInfo computerInfo()
    {
        // Some processors fill the rest of their name with spaces
        std::string name = processorName();
        name.erase(0, name.find_first_not_of(' '));
        name.erase(name.find_last_not_of(' ') + 1);
        if (name.empty()) {
            name = "Unknown processor";
        }

        return {name, SDL_GetNumLogicalCPUCores(), SDL_GetSystemRAM()};
    }
} // namespace eclipse::platform
