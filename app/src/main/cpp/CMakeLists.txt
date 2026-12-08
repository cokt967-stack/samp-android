cmake_minimum_required(VERSION 3.22)
project(sampclient)

set(CMAKE_CXX_STANDARD 17)

add_subdirectory(${CMAKE_SOURCE_DIR}/../../../../../raknet raknet_build)

add_library(sampclient SHARED
    jni_bridge.cpp
    samp_client.cpp
    network/raknet_wrapper.cpp
    protocol/auth.cpp
    protocol/chat.cpp
)

target_include_directories(sampclient PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/network
    ${CMAKE_SOURCE_DIR}/protocol
    ${CMAKE_SOURCE_DIR}/../../../../../raknet/Source
)

target_link_libraries(sampclient
    RakNet
    android
    log
)
