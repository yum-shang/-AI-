cmake_minimum_required(VERSION 3.10)
project(edge-monitor VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 静态链接以减少运行依赖（适合嵌入式/边缘设备）
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static")

# 源文件
set(SOURCES
    src/main.cpp
    src/perf_monitor.cpp
    src/npu_monitor.cpp
)

# 头文件路径
set(HEADERS
    include/perf_monitor.h
    include/npu_monitor.h
)

add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})
target_include_directories(${PROJECT_NAME} PRIVATE include)

# 链接 pthread（C++11 std::mutex 需要）
find_package(Threads REQUIRED)
target_link_libraries(${PROJECT_NAME} PRIVATE Threads::Threads)

# 构建选项
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    target_compile_options(${PROJECT_NAME} PRIVATE -Os -ffunction-sections -fdata-sections)
    target_link_options(${PROJECT_NAME} PRIVATE -Wl,--gc-sections -Wl,--strip-all)
endif()

# 安装规则
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION bin)
