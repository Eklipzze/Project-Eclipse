# Copyright (c) 2026 Blaine Pavlock and the Project Eclipse contributors.
# All rights reserved. See the LICENSE file in the main folder of the project.

# Starts PROGRAM, which crashes in the way KIND says, and checks the crash file in FOLDER.

file(REMOVE_RECURSE "${FOLDER}")
file(MAKE_DIRECTORY "${FOLDER}")
execute_process(COMMAND "${PROGRAM}" "${KIND}" "${FOLDER}" RESULT_VARIABLE result TIMEOUT 60)

if(result STREQUAL "0")
    message(FATAL_ERROR "The program did not crash.")
endif()

file(GLOB_RECURSE crash_files "${FOLDER}/* crash.*")
list(LENGTH crash_files count)
if(NOT count EQUAL 1)
    message(FATAL_ERROR "Expected 1 crash file, but there are ${count}. Exit code: ${result}")
endif()

# Every crash dump starts with MDMP.
file(READ "${crash_files}" start LIMIT 4 HEX)
if(NOT start STREQUAL "4d444d50")
    message(FATAL_ERROR "The file is not a crash dump. It starts with ${start}")
endif()

file(REMOVE_RECURSE "${FOLDER}")
