cmake_minimum_required(VERSION 3.20)

project(noc_sim
    VERSION 0.1.0
    LANGUAGES CXX
)

# 强制使用 C++20 标准
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 生成 compile_commands.json，方便 VS Code / clangd 跳转与静态分析
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 严格的编译警告选项
if(MSVC)
    add_compile_options(/W4 /permissive- /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

# 收集当前核心头文件
set(NOC_CORE_HEADERS
    include/core/types.hpp
    include/core/flit.hpp
    include/router/policy.hpp
    include/router/router.hpp
)

# MVP 头文件阶段：先声明为 INTERFACE 库，方便校验头文件与后续挂载源文件
# 后续在 src/ 添加 .cpp 后，可改为:
#   add_library(noc_core STATIC src/router/router.cpp src/router/xy_routing.cpp ...)
add_library(noc_core INTERFACE)
target_include_directories(noc_core INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_sources(noc_core INTERFACE ${NOC_CORE_HEADERS})

# 预留测试开关（后续在 tests/ 添加 GoogleTest 时启用）
option(NOC_BUILD_TESTS "Build unit tests with GoogleTest" OFF)
if(NOC_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()