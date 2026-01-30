# Install script for directory: /home/wkm/message-queue/muduo-master/muduo/base

# Set the install prefix
if(NOT DEFINED CMAKE_INSTALL_PREFIX)
  set(CMAKE_INSTALL_PREFIX "/home/wkm/message-queue/build/release-install-cpp11")
endif()
string(REGEX REPLACE "/$" "" CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}")

# Set the install configuration name.
if(NOT DEFINED CMAKE_INSTALL_CONFIG_NAME)
  if(BUILD_TYPE)
    string(REGEX REPLACE "^[^A-Za-z0-9_]+" ""
           CMAKE_INSTALL_CONFIG_NAME "${BUILD_TYPE}")
  else()
    set(CMAKE_INSTALL_CONFIG_NAME "release")
  endif()
  message(STATUS "Install configuration: \"${CMAKE_INSTALL_CONFIG_NAME}\"")
endif()

# Set the component getting installed.
if(NOT CMAKE_INSTALL_COMPONENT)
  if(COMPONENT)
    message(STATUS "Install component: \"${COMPONENT}\"")
    set(CMAKE_INSTALL_COMPONENT "${COMPONENT}")
  else()
    set(CMAKE_INSTALL_COMPONENT)
  endif()
endif()

# Install shared libraries without execute permission?
if(NOT DEFINED CMAKE_INSTALL_SO_NO_EXE)
  set(CMAKE_INSTALL_SO_NO_EXE "1")
endif()

# Is this installation the result of a crosscompile?
if(NOT DEFINED CMAKE_CROSSCOMPILING)
  set(CMAKE_CROSSCOMPILING "FALSE")
endif()

# Set default install directory permissions.
if(NOT DEFINED CMAKE_OBJDUMP)
  set(CMAKE_OBJDUMP "/usr/bin/objdump")
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xUnspecifiedx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib" TYPE STATIC_LIBRARY FILES "/home/wkm/message-queue/build/release-cpp11/lib/libmuduo_base.a")
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xUnspecifiedx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/include/muduo/base" TYPE FILE FILES
    "/home/wkm/message-queue/muduo-master/muduo/base/AsyncLogging.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/Atomic.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/BlockingQueue.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/BoundedBlockingQueue.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/Condition.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/CountDownLatch.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/CurrentThread.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/Date.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/Exception.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/FileUtil.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/GzipFile.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/LogFile.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/LogStream.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/Logging.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/Mutex.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/ProcessInfo.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/Singleton.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/StringPiece.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/Thread.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/ThreadLocal.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/ThreadLocalSingleton.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/ThreadPool.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/TimeZone.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/Timestamp.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/Types.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/WeakCallback.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/copyable.h"
    "/home/wkm/message-queue/muduo-master/muduo/base/noncopyable.h"
    )
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for each subdirectory.
  include("/home/wkm/message-queue/build/release-cpp11/muduo/base/tests/cmake_install.cmake")

endif()

