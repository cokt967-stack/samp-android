cmake_minimum_required(VERSION 3.22)
project(sampclient)

set(CMAKE_CXX_STANDARD 17)

set(RAKNET_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../../../raknet)
file(GLOB RAKNET_SRC ${RAKNET_DIR}/Source/*.cpp)
add_library(raknet_local STATIC ${RAKNET_SRC})
target_include_directories(raknet_local PUBLIC ${RAKNET_DIR}/Source)
target_compile_options(raknet_local PRIVATE -w -fexceptions -frtti)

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
)

target_link_libraries(sampclient
    raknet_local
    android
    log
)
