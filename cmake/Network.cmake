find_package(Boost REQUIRED)
find_package(ZLIB REQUIRED)

add_library(bitmq_network_headers INTERFACE)
target_include_directories(bitmq_network_headers INTERFACE
    "${BITMQ_MUDUO_ROOT}/include" "${PROJECT_SOURCE_DIR}/mqthird/include" ${Boost_INCLUDE_DIRS})
target_link_libraries(bitmq_network_headers INTERFACE bitmq_core)

if(BITMQ_CHECK_NETWORK_SYNTAX)
    # Object libraries type-check every network translation unit without trying
    # to link Linux ELF archives on another operating system.
    foreach(program mq_server publish_client consume_client queue_stats_client mq_networktest)
        if(program STREQUAL "mq_server")
            set(source "${PROJECT_SOURCE_DIR}/mqserver/${program}.cc")
        elseif(program STREQUAL "mq_networktest")
            set(source "${PROJECT_SOURCE_DIR}/mqtest/${program}.cc")
        else()
            set(source "${PROJECT_SOURCE_DIR}/mqclient/${program}.cc")
        endif()
        add_library(${program}_syntax OBJECT "${source}")
        target_link_libraries(${program}_syntax PRIVATE bitmq_network_headers)
        if(APPLE)
            target_include_directories(${program}_syntax BEFORE PRIVATE
                "${PROJECT_SOURCE_DIR}/cmake/apple-compat")
        endif()
    endforeach()
    add_library(bitmq_codec_syntax OBJECT "${PROJECT_SOURCE_DIR}/mqthird/include/muduo/proto/codec.cc")
    target_link_libraries(bitmq_codec_syntax PRIVATE bitmq_network_headers ZLIB::ZLIB)
    if(APPLE)
        target_include_directories(bitmq_codec_syntax BEFORE PRIVATE
            "${PROJECT_SOURCE_DIR}/cmake/apple-compat")
    endif()
endif()

if(BITMQ_BUILD_NETWORK)
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
        message(FATAL_ERROR "Muduo networking requires Linux; use BITMQ_CHECK_NETWORK_SYNTAX on macOS")
    endif()
    find_library(BITMQ_MUDUO_NET muduo_net HINTS "${BITMQ_MUDUO_ROOT}/lib" REQUIRED)
    find_library(BITMQ_MUDUO_BASE muduo_base HINTS "${BITMQ_MUDUO_ROOT}/lib" REQUIRED)
    add_library(bitmq_codec STATIC "${PROJECT_SOURCE_DIR}/mqthird/include/muduo/proto/codec.cc")
    target_link_libraries(bitmq_codec PUBLIC bitmq_network_headers
        "${BITMQ_MUDUO_NET}" "${BITMQ_MUDUO_BASE}" ZLIB::ZLIB Threads::Threads)
    add_executable(mq_server mqserver/mq_server.cc)
    add_executable(publish_client mqclient/publish_client.cc)
    add_executable(consume_client mqclient/consume_client.cc)
    add_executable(queue_stats_client mqclient/queue_stats_client.cc)
    add_executable(mq_networktest mqtest/mq_networktest.cc)
    foreach(program mq_server publish_client consume_client queue_stats_client mq_networktest)
        target_link_libraries(${program} PRIVATE bitmq_codec)
    endforeach()
    if(BUILD_TESTING)
        find_package(Python3 REQUIRED COMPONENTS Interpreter)
        add_test(NAME mq_networktest
            COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/scripts/network_smoke.py"
                $<TARGET_FILE:mq_server> $<TARGET_FILE:mq_networktest>)
        set_tests_properties(mq_networktest PROPERTIES TIMEOUT 40 LABELS network)
    endif()
endif()
