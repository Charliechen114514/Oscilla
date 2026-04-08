cmake_minimum_required(VERSION 3.26)
project(OscillaTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)
FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG        v3.7.1
)
FetchContent_MakeAvailable(Catch2)

# 加载 Catch2 的 CMake 集成模块
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)
include(CTest)

# 被测头文件路径
set(HEADERS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../old/OVA/Users)

# 收集所有测试源文件
file(GLOB TEST_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/test_*.cpp)

# 为每个测试文件创建独立可执行文件
foreach(TEST_FILE ${TEST_SOURCES})
    get_filename_component(TEST_NAME ${TEST_FILE} NAME_WE)
    add_executable(${TEST_NAME} ${TEST_FILE})
    target_include_directories(${TEST_NAME} PRIVATE ${HEADERS_DIR})
    target_link_libraries(${TEST_NAME} PRIVATE Catch2::Catch2WithMain)
    # 注册到 CTest
    catch_discover_tests(${TEST_NAME})
endforeach()
