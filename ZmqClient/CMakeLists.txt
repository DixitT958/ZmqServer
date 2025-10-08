cmake_minimum_required(VERSION 3.14)
project(ZmqClient LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)
find_package(nlohmann_json REQUIRED)

find_library(ZMQ_LIBRARY NAMES zmq libzmq)
if(NOT ZMQ_LIBRARY)
    message(FATAL_ERROR "libzmq (zmq) not found. Install libzmq or adjust CMAKE_PREFIX_PATH.")
endif()

add_executable(zmq_client
    main.cpp
    src/ZmqClient.cpp
    src/ClientBase.cpp
)

target_include_directories(zmq_client PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(zmq_client PRIVATE
    ${ZMQ_LIBRARY}
    nlohmann_json::nlohmann_json
    Threads::Threads
)

install(TARGETS zmq_client RUNTIME DESTINATION bin)