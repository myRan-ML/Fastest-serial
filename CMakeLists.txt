#cmake_minimum_required(VERSION 3.21)
#project(Fastest)

# 显示使用的编译器
#message(STATUS "C Compiler: ${CMAKE_C_COMPILER}")
#message(STATUS "C++ Compiler: ${CMAKE_CXX_COMPILER}")

# 默认使用 Debug 构建（也可以选择 RelWithDebInfo）
#if(NOT CMAKE_BUILD_TYPE)
#    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
#endif()

# 设置 C++ 标准
#set(CMAKE_CXX_STANDARD 20)
#set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找第三方库
#find_package(Boost REQUIRED)
#find_package(GSL REQUIRED)

# 添加包含路径
#include_directories(${Boost_INCLUDE_DIRS})
#include_directories(${GSL_INCLUDE_DIRS})
#include_directories(lib)

# 添加可执行目标
#add_executable(Fastest driver/subgraph-cardinality-estimation.cc)

# 添加编译选项，用于生成火焰图：开启调试信息，关闭优化和内联等
#target_compile_options(Fastest PRIVATE
#    -g
#    -fno-omit-frame-pointer
#    -O0
#    -fno-inline
#    -fno-optimize-sibling-calls
#    -Wall -Wextra -Wpedantic
#)

# # 以 root 权限执行，立即生效但重启后失效
# sudo sh -c 'echo -1 > /proc/sys/kernel/perf_event_paranoid'
# cmake -DCMAKE_BUILD_TYPE=Debug ..
# make 
# perf record -F 99 -g ./Fastest -d dblp
# perf script > out.perf
# ../flamegraph/stackcollapse-perf.pl out.perf > folded.perf
# ../flamegraph/flamegraph.pl folded.perf > ../firepic/series.svg
# firefox ../firepic/series.svg

cmake_minimum_required(VERSION 3.21)
project(Fastest)

message(STATUS "C Compiler: ${CMAKE_C_COMPILER}")
message(STATUS "C++ Compiler: ${CMAKE_CXX_COMPILER}")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++20 -Ofast")

find_package(Boost REQUIRED)
find_package(GSL REQUIRED)  
include_directories(${Boost_INCLUDE_DIRS})
include_directories(${GSL_INCLUDE_DIRS})
include_directories(lib)

add_executable(Fastest driver/subgraph-cardinality-estimation.cc)
