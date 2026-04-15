cmake_minimum_required(VERSION 3.10)

# 项目名称
project(MedicalConsensusEngine)

# 强制要求 C++17 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# ==========================================
# 🚀 核心修复：针对 MSVC 编译器强制开启 UTF-8 支持
# ==========================================
if (MSVC)
    add_compile_options(/utf-8)
endif()

# 包含当前目录
include_directories(${CMAKE_SOURCE_DIR})

# 编译生成可执行文件
add_executable(run_engine 
    main.cpp 
    engine.cpp
)

# 链接多线程库
find_package(Threads REQUIRED)
target_link_libraries(run_engine Threads::Threads)