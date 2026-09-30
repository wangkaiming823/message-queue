cmake_minimum_required(VERSION 3.20)
project(bitmq VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BITMQ_USE_BUNDLED_PROTOBUF "Build the bundled protobuf 3.20.2 source archive" ON)
option(BITMQ_BUILD_NETWORK "Build Linux Muduo broker and client examples" OFF)
option(BITMQ_CHECK_NETWORK_SYNTAX "Compile network sources without linking Muduo" OFF)
set(BITMQ_MUDUO_ROOT "${PROJECT_SOURCE_DIR}/mqthird" CACHE PATH "Muduo prefix with include/ and lib/")

include(CTest)
find_package(Threads REQUIRED)
find_package(SQLite3 REQUIRED)
include(cmake/Dependencies.cmake)

# Generate BOTH schemas with the same protoc/runtime version. Never compile the
# historical checked-in mq_msg.pb.cc or write generated files into mqcommon/.
set(BITMQ_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${BITMQ_GENERATED_DIR}")
set(BITMQ_PROTO_SOURCES)
set(BITMQ_PROTO_HEADERS)
foreach(schema mq_msg mq_proto)
    list(APPEND BITMQ_PROTO_SOURCES "${BITMQ_GENERATED_DIR}/${schema}.pb.cc")
    list(APPEND BITMQ_PROTO_HEADERS "${BITMQ_GENERATED_DIR}/${schema}.pb.h")
endforeach()
add_custom_command(
    OUTPUT ${BITMQ_PROTO_SOURCES} ${BITMQ_PROTO_HEADERS}
    COMMAND $<TARGET_FILE:protobuf::protoc>
        "--proto_path=${PROJECT_SOURCE_DIR}/mqcommon"
        "--cpp_out=${BITMQ_GENERATED_DIR}"
        "${PROJECT_SOURCE_DIR}/mqcommon/mq_msg.proto"
        "${PROJECT_SOURCE_DIR}/mqcommon/mq_proto.proto"
    DEPENDS protobuf::protoc mqcommon/mq_msg.proto mqcommon/mq_proto.proto
    COMMENT "Generating BitMQ protobuf messages"
    VERBATIM)
add_library(bitmq_proto STATIC ${BITMQ_PROTO_SOURCES} ${BITMQ_PROTO_HEADERS})
target_include_directories(bitmq_proto PUBLIC "${BITMQ_GENERATED_DIR}")
target_link_libraries(bitmq_proto PUBLIC protobuf::libprotobuf)

add_library(bitmq_core INTERFACE)
target_include_directories(bitmq_core INTERFACE "${BITMQ_GENERATED_DIR}" "${PROJECT_SOURCE_DIR}")
target_link_libraries(bitmq_core INTERFACE bitmq_proto SQLite::SQLite3 Threads::Threads)

if(BUILD_TESTING)
    bitmq_setup_gtest()
    # Existing suites have their own main() and some share a global environment,
    # so run one executable per suite instead of splitting individual test cases.
    foreach(suite route consumer exchange queue binding msg host protocol capacity delivery)
        set(source "${PROJECT_SOURCE_DIR}/mqtest/mq_${suite}test.cpp")
        add_executable(mq_${suite}test "${source}")
        target_link_libraries(mq_${suite}test PRIVATE bitmq_core GTest::gtest)
        add_test(NAME mq_${suite}test
            COMMAND "${CMAKE_COMMAND}"
                "-DTEST_EXECUTABLE=$<TARGET_FILE:mq_${suite}test>"
                "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/test-runs"
                "-DTEST_NAME=mq_${suite}test"
                -P "${PROJECT_SOURCE_DIR}/cmake/RunIsolatedTest.cmake")
        set_tests_properties(mq_${suite}test PROPERTIES TIMEOUT 60 LABELS core)
    endforeach()
endif()

if(BITMQ_BUILD_NETWORK OR BITMQ_CHECK_NETWORK_SYNTAX)
    include(cmake/Network.cmake)
else()
    message(STATUS "Muduo network targets disabled; enable BITMQ_BUILD_NETWORK on Linux")
endif()
