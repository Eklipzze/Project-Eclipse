// Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
// All rights reserved. See the LICENSE file in the main folder of the project.

#include "terminal_output.h"

#include <eclipse/core/log_outputs.h>

#include <iostream>

namespace eclipse::core {

    namespace {

        class StreamOutput final : public LogOutput {
        public:
            StreamOutput(std::ostream& normal, std::ostream& problems)
                : m_normal(normal), m_problems(problems) {}

            void write(const LogMessage& message) override
            {
                std::ostream& stream = message.level >= LogLevel::Warning ? m_problems : m_normal;

                // Without the flush, the last lines are lost in a crash, and the lines of
                // the two streams can be in the wrong order
                stream << toLine(message) << '\n' << std::flush;
            }
        private:
            std::ostream& m_normal;
            std::ostream& m_problems;
        };
    } // namespace

    std::shared_ptr<LogOutput> createStreamOutput(std::ostream& normal,
        std::ostream& problems)
    {
        return std::make_shared<StreamOutput>(normal, problems);
    }

    std::shared_ptr<LogOutput> createTerminalOutput()
    {
        return createStreamOutput(std::cout, std::cerr);
    }
} // namespace eclipse::core