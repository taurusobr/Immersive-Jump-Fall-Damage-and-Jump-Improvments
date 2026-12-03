cmake_minimum_required(VERSION 3.21)

project(ImmersiveJump VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(fmt GIT_REPOSITORY "https://github.com" GIT_TAG 11.0.2)
FetchContent_Declare(spdlog GIT_REPOSITORY "https://github.com" GIT_TAG v1.14.1)
FetchContent_Declare(rapidcsv GIT_REPOSITORY "https://github.com" GIT_TAG v8.84)
FetchContent_Declare(xbyak GIT_REPOSITORY "https://github.com" GIT_TAG v7.07)

set(SPDLOG_FMT_EXTERNAL ON CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(fmt spdlog rapidcsv xbyak)

add_subdirectory(extern/CommonLibSSE-NG)

add_library(${PROJECT_NAME} SHARED
    plugin.cpp
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    CommonLibSSE::CommonLibSSE
)

target_precompile_headers(${PROJECT_NAME} PRIVATE
    PCH.h
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
    UNICODE
    _UNICODE
)


