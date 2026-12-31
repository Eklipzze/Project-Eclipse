// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include "log_file.h"

#include <eclipse/platform/os_info.h>

#include <cstddef>
#include <cstdio>
#include <format>
#include <string_view>
#include <utility>
#include <vector>

namespace eclipse::core {

    namespace {

        constexpr std::size_t kLogsToKeep = 10;

        bool isDigit(char c)
        {
            return c >= '0' && c <= '9';
        }

        // Only true for names that createLogFileAt() makes, such as
        // "2026-12-29 18-30-05.log" and "2026-12-29 18-30-05 2.log".
        // The player may keep other files in the folder
        bool isLogName(std::string_view name)
        {
            constexpr std::string_view kPattern = "0000-00-00 00-00-00"; // 0 is any digit
            constexpr std::string_view kEnd = ".log";

            if (name.size() < kPattern.size() + kEnd.size() || !name.ends_with(kEnd)) {
                return false;
            }

            for (std::size_t i = 0; i < kPattern.size(); ++i) {
                if (kPattern[i] == '0' ? !isDigit(name[i]) : name[i] != kPattern[i]) {
                    return false;
                }
            }

            std::string_view number = name.substr(kPattern.size());
            number.remove_suffix(kEnd.size());
            if (number.empty()) {
                return true;
            }
            return number.size() > 1 && number[0] == ' '
                && number.find_first_not_of("0123456789", 1) == std::string_view::npos;
        }

        // Problems here are ignored. An old log that stays does no harm, and another game
        // that is running may still use it
        void deleteOldLogs(platform::FileSystem& files, const std::string& newLog)
        {
            const auto listed = files.list({platform::Folder::Logs, ""});
            if (!listed.hasValue()) {
                return;
            }

            // Sorted by name, so the oldest comes first
            std::vector<std::string> oldLogs;
            for (const platform::FileInfo& info : listed.value()) {
                if (!info.isFolder && info.name != newLog && isLogName(info.name)) {
                    oldLogs.push_back(info.name);
                }
            }

            // The new one counts too
            for (std::size_t i = 0; i + kLogsToKeep <= oldLogs.size(); ++i) {
                (void)files.remove({platform::Folder::Logs, oldLogs[i]});
            }
        }

        class LogFile final : public LogOutput {
        public:
            LogFile(std::unique_ptr<platform::FileWriter> writer,
                    std::function<void(const std::string&)> reportProblem)
                : m_writer(std::move(writer)), m_reportProblem(std::move(reportProblem)) {}

            void write(const LogMessage& message) override
            {
                if (!m_writer) {
                    return;
                }

                const platform::Result<void> written = m_writer->write(toLine(message) + "\n");
                if (!written.hasValue()) {
                    m_writer.reset(); // so this is only reported once
                    m_reportProblem("The log stops here. " + written.error().message);
                }
            }

        private:
            std::unique_ptr<platform::FileWriter> m_writer; // empty after an error
            std::function<void(const std::string&)> m_reportProblem;
        };
    } // namespace

    std::string toLine(const LogMessage& message)
    {
        const auto time = std::chrono::floor<std::chrono::milliseconds>(message.time);
        std::string line = std::format("{:%Y-%m-%d %H:%M:%S} {:<7} {:<13} ", time,
                                       levelName(message.level), channelName(message.channel));

        // Line breaks at the end would only give empty lines
        std::string_view text = message.text;
        while (text.ends_with('\n') || text.ends_with('\r')) {
            text.remove_suffix(1);
        }

        for (std::size_t i = 0; i < text.size(); ++i) {
            const char c = text[i];
            if (c == '\r' && i + 1 < text.size() && text[i + 1] == '\n') {
                continue; // \r\n is one line break
            }
            if (c == '\n' || c == '\r') {
                line += "\n    ";
            } else if ((c >= 0 && c < ' ' && c != '\t') || c == '\x7F') {
                line += '?'; // control characters could change what a terminal shows
            } else {
                line += c;
            }
        }
        return line;
    }

    platform::Result<std::shared_ptr<LogOutput>> createLogFileAt(
        platform::FileSystem& files, std::chrono::system_clock::time_point time,
        std::function<void(const std::string&)> reportProblem)
    {
        // A : is not allowed in file names on Windows
        const std::string start = std::format(
            "{:%Y-%m-%d %H-%M-%S}", std::chrono::floor<std::chrono::seconds>(time));

        // The game can start twice within a second
        std::string name = start + ".log";
        for (int number = 2; files.exists({platform::Folder::Logs, name}); ++number) {
            name = std::format("{} {}.log", start, number);
        }

        auto writer = files.createFile({platform::Folder::Logs, name});
        if (!writer.hasValue()) {
            return writer.error();
        }

        const LogMessage first{LogLevel::Info, LogChannel::Core, time,
            std::format("Project Eclipse {} on {}", ECLIPSE_VERSION, platform::osName())};
        if (const auto written = writer.value()->write(toLine(first) + "\n"); !written.hasValue()) {
            return written.error();
        }

        deleteOldLogs(files, name);
        return std::shared_ptr<LogOutput>(
            std::make_shared<LogFile>(std::move(writer.value()), std::move(reportProblem)));
    }

    platform::Result<std::shared_ptr<LogOutput>> createLogFile(
        platform::FileSystem& files, std::chrono::system_clock::time_point startTime)
    {
        // Not the log, because the log is what does not work
        return createLogFileAt(files, startTime,
            [](const std::string& problem) { std::fprintf(stderr, "%s\n", problem.c_str()); });
    }
} // namespace eclipse::core