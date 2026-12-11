cmake_minimum_required(VERSION 3.20)

project(OpenFreddyAssetTool LANGUAGES CXX)

include(FetchContent)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.12.0
)

FetchContent_MakeAvailable(nlohmann_json)

add_executable(OpenFreddyAssetTool src/main.cpp
    src/version.hpp)

set(CMAKE_EXPORT_COMPILE_COMMANDS true)

set_target_properties(OpenFreddyAssetTool PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

target_link_libraries(OpenFreddyAssetTool PRIVATE nlohmann_json::nlohmann_json)
target_link_libraries(OpenFreddyAssetTool PRIVATE stdc++exp)

target_compile_options(OpenFreddyAssetTool PRIVATE -Wall -Wextra -Wpedantic)
target_link_options(OpenFreddyAssetTool PRIVATE -static)
