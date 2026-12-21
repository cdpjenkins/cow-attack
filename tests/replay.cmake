# Generate and check the trace together, even when running only this test.
execute_process(COMMAND "${REPLAY}" RESULT_VARIABLE result)
if(NOT result STREQUAL "0")
    message(FATAL_ERROR "Replay failed to complete both levels (result ${result})")
endif()

set(reference "${CMAKE_CURRENT_LIST_DIR}/replay.expected")
file(READ "${reference}" expected)
file(READ "REPLAY.TXT" actual)
if(NOT actual STREQUAL expected)
    message(FATAL_ERROR
        "Replay checkpoints changed. Inspect the differences with:\n"
        "git diff --no-index \"${reference}\" \"${CMAKE_CURRENT_BINARY_DIR}/REPLAY.TXT\"")
endif()
