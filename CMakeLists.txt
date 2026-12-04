cmake_minimum_required(VERSION 3.24)

project(ImmersiveJump VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_FIND_PACKAGE_REDIRECTS_DIR "${CMAKE_BINARY_DIR}/_redirects")
set(CMAKE_SKIP_INSTALL_RULES ON)

include(FetchContent)

set(GH_BASE "https:/")
set(GH_HOST "${GH_BASE}/github.com")

FetchContent_Declare(fmt GIT_REPOSITORY "${GH_HOST}/fmtlib/fmt.git" GIT_TAG 11.0.2 OVERRIDE_FIND_PACKAGE)
FetchContent_Declare(spdlog GIT_REPOSITORY "${GH_HOST}/gabime/spdlog.git" GIT_TAG v1.14.1 OVERRIDE_FIND_PACKAGE)
FetchContent_Declare(rapidcsv GIT_REPOSITORY "${GH_HOST}/d99kris/rapidcsv.git" GIT_TAG v8.84 OVERRIDE_FIND_PACKAGE)
FetchContent_Declare(xbyak GIT_REPOSITORY "${GH_HOST}/herumi/xbyak.git" GIT_TAG v7.07 OVERRIDE_FIND_PACKAGE) 
FetchContent_Declare(directxtk GIT_REPOSITORY "${GH_HOST}/microsoft/DirectXTK.git" GIT_TAG main OVERRIDE_FIND_PACKAGE)

set(SPDLOG_FMT_EXTERNAL ON CACHE BOOL "" FORCE)
set(SPDLOG_WCHAR_TO_UTF8_SUPPORT ON CACHE BOOL "" FORCE) 
add_compile_definitions(SPDLOG_WCHAR_TO_UTF8_SUPPORT)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_VR OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(fmt spdlog rapidcsv xbyak directxtk) 
add_library(Microsoft::DirectXTK ALIAS DirectXTK)

set(RAPIDCSV_INCLUDE_DIRS "${rapidcsv_SOURCE_DIR}/src" CACHE PATH "" FORCE)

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



