// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/os_info.h>
#include "processor_name.h"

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

        std::string processorName()
        {
#ifdef _WIN32
            char name[256] = {};
            DWORD size = sizeof(name);
            const LSTATUS status = RegGetValueA(HKEY_LOCAL_MACHINE,
                "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", "ProcessorNameString",
                RRF_RT_REG_SZ, nullptr, name, &size);
            return cleanProcessorName(status == ERROR_SUCCESS ? name : "");
#else
            std::ifstream file("/proc/cpuinfo");
            return findProcessorName(file);
#endif
        }
    } // namespace

    std::string cleanProcessorName(std::string name)
    {
        name.erase(0, name.find_first_not_of(' '));
        name.erase(name.find_last_not_of(' ') + 1);
        return name.empty() ? "Unknown processor" : name;
    }

    std::string findProcessorName(std::istream& cpuinfo)
    {
        // Has a line such as "model name : AMD Ryzen 7 5800X" for every thread
        std::string line;
        while (std::getline(cpuinfo, line)) {
            const std::size_t colon = line.find(':');
            if (line.starts_with("model name") && colon != std::string::npos) {
                return cleanProcessorName(line.substr(colon + 1));
            }
        }
        return cleanProcessorName("");
    }

    const char* osName()
    {
        return SDL_GetPlatform();
    }

    ComputerInfo computerInfo()
    {
        return {processorName(), SDL_GetNumLogicalCPUCores(), SDL_GetSystemRAM()};
    }
} // namespace eclipse::platform
