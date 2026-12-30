// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#pragma once

#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <format>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace eclipse::core {

    // From least to most serious
    enum class LogLevel { Debug, Info, Warning, Error };

    // The part of the engine a message is about.
    // When adding one, also change kLogChannelCount and channelName()
    enum class LogChannel { Platform, Core, Resources, World, Gameplay, Presentation, Mods, Tools };
    inline constexpr std::size_t kLogChannelCount = 8;

    // The names used in the log, such as "Warning" and "Mods"
    std::string_view levelName(LogLevel level);
    std::string_view channelName(LogChannel channel);

    struct LogMessage {
        LogLevel level;
        LogChannel channel;
        std::chrono::system_clock::time_point time;
        std::string text;  // can have several lines
    };

    // Somewhere messages go, such as a file or the in-game console.
    // A Logger never calls write() from two threads at the same time. If write() logs
    // something itself, that message is dropped, because it could go on forever

    class LogOutput {
    public:
        virtual ~LogOutput() = default;
        virtual void write(const LogMessage& message) = 0;
    };

    /*
    * Gives every message to all outputs, and leaves out the ones that are not
    * serious enough. The rest of the game uses logInfo() and the functions next to it.
    *
    * Every function can be called from any thread.
    *
    * Implements: NF-09, TF-08
    */
    class Logger {
    public:
        // Starts without outputs. Development builds log everything, release builds
        // leave out Debug
        Logger();
        Logger(const Logger&) = delete;
        Logger& operator=(const Logger&) = delete;

        // An output that is already there is not added again. After removeOutput(), the output
        // gets no more messages. If an output calls these in write(), they count from the next
        // message on
        void addOutput(std::shared_ptr<LogOutput> output);
        void removeOutput(const std::shared_ptr<LogOutput>& output);

        // Leaves out messages below this level, in every channel or in one
        void setLevel(LogLevel level);
        void setLevel(LogChannel channel, LogLevel level);
        bool isEnabled(LogLevel level, LogChannel channel) const;

        // For text that is already finished
        void write(LogLevel level, LogChannel channel, std::string text);

        // Puts the values into the text, but only if the message is not left out
        template <typename... Args>
        void log(LogLevel level, LogChannel channel, 
            std::format_string<Args...> text, Args&&... args)
        {
            if(isEnabled(level, channel)) {
                write(level, channel, std::format(text, std::forward<Args>(args)...));
            }
        }

    private:

        // Atomic, because isEnabled() runs for every message and should not wait for the mutex
        std::array<std::atomic<LogLevel>, kLogChannelCount> m_levels;

        // Protects the members below, and keeps the messages in order. Recursive, so an output
        // that calls the Logger does not wait for itself forever
        std::recursive_mutex m_mutex;
        bool m_writing = false; // true while the outputs get a message
        std::vector<std::shared_ptr<LogOutput>> m_outputs;
    };

    // The one the whole game uses. Tests can create their own
    Logger& logger();

    // logWarning(LogChannel::Mods, "{} has no version", name);
    //
    // A missing value does not compile. Never use text from a file or a mod as the
    // first text, because { has a meaning there. Write logInfo(channel, "{}", text)
    template <typename... Args>
    void logDebug(LogChannel channel, std::format_string<Args...> text, Args&&... args)
    {
        logger().log(LogLevel::Debug, channel, text, std::forward<Args>(args)...);
    }

    template <typename... Args>
    void logInfo(LogChannel channel, std::format_string<Args...> text, Args&&... args)
    {
        logger().log(LogLevel::Info, channel, text, std::forward<Args>(args)...);
    }

    template <typename... Args>
    void logWarning(LogChannel channel, std::format_string<Args...> text, Args&&... args)
    {
        logger().log(LogLevel::Warning, channel, text, std::forward<Args>(args)...);
    }

    template <typename... Args>
    void logError(LogChannel channel, std::format_string<Args...> text, Args&&... args)
    {
        logger().log(LogLevel::Error, channel, text, std::forward<Args>(args)...);
    }
} // namespace eclipse::core
