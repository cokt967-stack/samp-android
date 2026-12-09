cmake_minimum_required(VERSION 3.22)
project(sampclient)

set(CMAKE_CXX_STANDARD 17)

set(RAKNET_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../../../raknet)
add_subdirectory(${RAKNET_DIR} ${CMAKE_BINARY_DIR}/raknet)

add_library(sampclient SHARED
    jni_bridge.cpp
    samp_client.cpp
    network/raknet_wrapper.cpp
    protocol/auth.cpp
    protocol/chat.cpp
)

target_include_directories(sampclient PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/network
    ${CMAKE_CURRENT_SOURCE_DIR}/protocol
    ${RAKNET_DIR}/Source
)

target_link_libraries(sampclient
    RakNet
    android
    log
)
