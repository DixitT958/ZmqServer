cmake_minimum_required(VERSION 3.16)
project(ZmqServer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Sources
file(GLOB ZMQSERVER_SOURCES
    src/*.cpp
)
file(GLOB ZMQSERVER_HEADERS
    include/*.hpp
)

add_executable(ZmqServer
    ${ZMQSERVER_SOURCES}
    ${ZMQSERVER_HEADERS}
    main.cpp
)
target_include_directories(ZmqServer PRIVATE include)

# Find ZeroMQ (libzmq) and cppzmq header-only
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(PC_ZMQ QUIET libzmq)
endif()

find_path(ZMQ_INCLUDE_DIR
    NAMES zmq.h
    HINTS ${PC_ZMQ_INCLUDE_DIRS} /usr/local/include /usr/include
)
find_library(ZMQ_LIBRARY
    NAMES zmq libzmq
    HINTS ${PC_ZMQ_LIBRARY_DIRS} /usr/local/lib /usr/lib /usr/lib64
)
if(NOT ZMQ_INCLUDE_DIR OR NOT ZMQ_LIBRARY)
    message(FATAL_ERROR "ZeroMQ not found. Install libzmq (dev) package.")
endif()
target_include_directories(ZmqServer PRIVATE ${ZMQ_INCLUDE_DIR})
target_link_libraries(ZmqServer PRIVATE ${ZMQ_LIBRARY})

# cppzmq headers (header-only). Prefer system install; fallback to workspace copy if present.
find_path(CPPZMQ_INCLUDE_DIR
    NAMES zmq.hpp
    HINTS /usr/local/include /usr/include ${CMAKE_SOURCE_DIR}/../cppzmq ${CMAKE_SOURCE_DIR}/cppzmq
)
if(CPPZMQ_INCLUDE_DIR)
    target_include_directories(ZmqServer PRIVATE ${CPPZMQ_INCLUDE_DIR})
endif()

# nlohmann_json (header-only)
find_package(nlohmann_json QUIET)
if(nlohmann_json_FOUND)
    target_link_libraries(ZmqServer PRIVATE nlohmann_json::nlohmann_json)
else()
    include(FetchContent)
    set(FETCHCONTENT_QUIET FALSE)
    FetchContent_Declare(
        nlohmann_json
        URL https://github.com/nlohmann/json/archive/refs/tags/v3.11.3.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(nlohmann_json)
    if(TARGET nlohmann_json::nlohmann_json)
        target_link_libraries(ZmqServer PRIVATE nlohmann_json::nlohmann_json)
    else()
        # Fallback: header include dir variable
        message(WARNING "nlohmann_json target not available; attempting header-only include path")
        get_target_property(_NJJ_INCLUDE_DIR nlohmann_json INTERFACE_INCLUDE_DIRECTORIES)
        if(_NJJ_INCLUDE_DIR)
            target_include_directories(ZmqServer PRIVATE ${_NJJ_INCLUDE_DIR})
        endif()
    endif()
endif()

# pthread for affinity API
find_package(Threads REQUIRED)
target_link_libraries(ZmqServer PRIVATE Threads::Threads)

# Output dir
set_target_properties(ZmqServer PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)


