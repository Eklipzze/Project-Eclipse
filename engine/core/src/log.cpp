// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include <eclipse/core/log.h>

#include <algorithm>
#include <utility>

namespace eclipse::core {

    namespace {
        // Sets a value to true, and back to false at the end, also after an exception
        class TrueUntilEnd {
        public:
            explicit TrueUntilEnd(bool& value) : m_value(value) { m_value = true; }
            ~TrueUntilEnd() { m_value = false; }
            TrueUntilEnd(const TrueUntilEnd&) = delete;
            TrueUntilEnd& operator=(const TrueUntilEnd&) = delete;

        private:
            bool& m_value;
        };
    } // namespace

    std::string_view levelName(LogLevel level)
    {
        switch (level) {
        case LogLevel::Debug:   return "Debug";
        case LogLevel::Info:    return "Info";
        case LogLevel::Warning: return "Warning";
        case LogLevel::Error:   return "Error";
        }
        return "Unknown";
    }

    std::string_view channelName(LogChannel channel)
    {
        switch (channel) {
        case LogChannel::Platform:     return "Platform";
        case LogChannel::Core:         return "Core";
        case LogChannel::Resources:    return "Resources";
        case LogChannel::World:        return "World";
        case LogChannel::Gameplay:     return "Gameplay";
        case LogChannel::Presentation: return "Presentation";
        case LogChannel::Mods:         return "Mods";
        case LogChannel::Tools:        return "Tools";
        }
        return "Unknown";
    }

    Logger::Logger()
    {
#ifdef NDEBUG
        setLevel(LogLevel::Info);
#else
        setLevel(LogLevel::Debug);
#endif
    }

    void Logger::addOutput(std::shared_ptr<LogOutput> output)
    {
        if (!output) {
            return;
        }

        const std::lock_guard lock(m_mutex);
        if(std::ranges::find(m_outputs, output) == m_outputs.end()) {
            m_outputs.push_back(std::move(output));
        }
    }

    void Logger::removeOutput(const std::shared_ptr<LogOutput>& output)
    {
        const std::lock_guard lock(m_mutex);
        std::erase(m_outputs, output);
    }

    void Logger::setLevel(LogLevel level)
    {
        for (auto& channelLevel : m_levels) {
            channelLevel.store(level, std::memory_order_relaxed);
        }
    }

    void Logger::setLevel(LogChannel channel, LogLevel level)
    {
        m_levels[static_cast<std::size_t>(channel)].store(level, std::memory_order_relaxed);
    }

    bool Logger::isEnabled(LogLevel level, LogChannel channel) const
    {
        return level >= m_levels[static_cast<std::size_t>(channel)].load(std::memory_order_relaxed);
    }

    void Logger::write(LogLevel level, LogChannel channel, std::string text)
    {
        if (!isEnabled(level, channel)) {
            return;
        }

        // The time is taken after locking, so it fits the order of the messages
        const std::lock_guard lock(m_mutex);
        if (m_writing) {
            return; // an output logged something while it got a message
        }
        const TrueUntilEnd writing(m_writing);

        const LogMessage message{level, channel, std::chrono::system_clock::now(), std::move(text)};
        const auto outputs = m_outputs; // a copy, because an output may add or remove one
        for (const auto& output : outputs) {
            output->write(message);
        }
    }

    Logger& logger()
    {
        // Never destroyed, so code that runs during shutdown can still log
        // This is why it uses new without delete
        static Logger* instance = new Logger();
        return *instance;
    }
} // namespace eclipse::core
