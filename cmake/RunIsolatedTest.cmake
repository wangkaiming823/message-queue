if(NOT DEFINED TEST_EXECUTABLE OR NOT DEFINED TEST_ROOT OR
   NOT TEST_NAME MATCHES "^mq_[a-z0-9_]+test$")
    message(FATAL_ERROR "Invalid isolated test arguments")
endif()

# Only remove this target's generated test directory, never source-tree data.
set(workdir "${TEST_ROOT}/${TEST_NAME}")
file(REMOVE_RECURSE "${workdir}")
file(MAKE_DIRECTORY "${workdir}/data")
execute_process(COMMAND "${TEST_EXECUTABLE}" WORKING_DIRECTORY "${workdir}" RESULT_VARIABLE result)
if(NOT result STREQUAL "0")
    message(FATAL_ERROR "${TEST_NAME} failed: ${result}")
endif()
