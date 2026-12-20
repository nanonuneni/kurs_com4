cmake_minimum_required(VERSION 3.10)
project(image_messenger)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    sockpp
    GIT_REPOSITORY https://github.com/fpagliughi/sockpp.git
    GIT_TAG v0.7.1
)
FetchContent_MakeAvailable(sockpp)

add_subdirectory(client)
add_subdirectory(server)