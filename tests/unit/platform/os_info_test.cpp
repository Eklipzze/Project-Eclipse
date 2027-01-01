// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/platform/os_info.h>
#include "processor_name.h"

#include <doctest/doctest.h>

#include <string>
#include <sstream>

TEST_CASE("osName returns a supported operating system")
{
    const std::string name = eclipse::platform::osName();
    const bool supported = name == "Windows" || name == "Linux";

    CAPTURE(name);
    CHECK(supported);
}


TEST_CASE("computerInfo describes this computer")
{
    const eclipse::platform::ComputerInfo computer = eclipse::platform::computerInfo();
    CAPTURE(computer.processor);

#if defined(_WIN32) || defined(__x86_64__)
    // Linux doesn't tell the name of an ARM processor
    CHECK(computer.processor != "Unknown processor");
#endif
    CHECK_FALSE(computer.processor.empty());

    CHECK(computer.threads >= 1);
    CHECK(computer.memory >= 1024); // in MiB. Less means the unit is wrong
}

TEST_CASE("findProcessorName reads the text that Linux gives")
{
    const auto find = [](const std::string& text) {
        std::istringstream cpuinfo(text);
        return eclipse::platform::findProcessorName(cpuinfo);
    };

    // With two threads, as on most processors
    CHECK(find("processor\t: 0\nmodel\t\t: 104\nmodel name\t: AMD Ryzen 5 5500U\n\n"
               "processor\t: 1\nmodel\t\t: 104\nmodel name\t: AMD Ryzen 5 5500U\n")
          == "AMD Ryzen 5 5500U");
    CHECK(find("model name\t:   Intel(R) Xeon(R) CPU @ 2.20GHz    \n")
          == "Intel(R) Xeon(R) CPU @ 2.20GHz");

    // An ARM processor
    CHECK(find("processor\t: 0\nCPU implementer\t: 0x41\nCPU part\t: 0xd0c\n")
          == "Unknown processor");

    CHECK(find("model name\t:    \n") == "Unknown processor");
    CHECK(find("model name\n") == "Unknown processor");
    CHECK(find("") == "Unknown processor");
}

TEST_CASE("cleanProcessorName removes only the spaces around the name")
{
    using eclipse::platform::cleanProcessorName;
    CHECK(cleanProcessorName("  AMD Ryzen 7 5800X 8-Core Processor    ")
          == "AMD Ryzen 7 5800X 8-Core Processor");
    CHECK(cleanProcessorName("   ") == "Unknown processor");
    CHECK(cleanProcessorName("") == "Unknown processor");
}
