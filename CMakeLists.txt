cmake_minimum_required(VERSION 3.5.1)

project(prj_508_ctrl)

set(TARGETS "prj_508_ctrl")

add_compile_options(-std=c++11)

add_definitions(-DENABLE_DVPP_INTERFACE)
set(CMAKE_CXX_FLAGS_DEBUG "-fPIC -O0 -g -Wall -fpermissive")
set(CMAKE_CXX_FLAGS_RELEASE "-fPIC -O3 -Wall -fpermissive")

set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(CMAKE_C_COMPILER /home/ascend310/workspace/gcc-linaro-7.5.0-2019.12-x86_64_aarch64-linux-gnu/bin/aarch64-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER /home/ascend310/workspace/gcc-linaro-7.5.0-2019.12-x86_64_aarch64-linux-gnu/bin/aarch64-linux-gnu-g++)

# 从指定目录递归获取到所有源文件和头文件的list
function(recursive_collect_sources directory source_list_var header_list_var)
    # 获取所有源文件和头文件
    file(GLOB_RECURSE all_files
        LIST_DIRECTORIES false
        RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
        "${directory}/*.cpp"
        "${directory}/*.c"
        "${directory}/*.cxx"
        "${directory}/*.cc"
        "${directory}/*.h"
        "${directory}/*.hpp"
        "${directory}/*.hxx"
        "${directory}/*.hh"
    )
    
    # 分离源文件和头文件
    set(source_files "")
    set(header_files "")
    
    foreach(file ${all_files})
        if(file MATCHES "\\.(cpp|c|cxx|cc|C)$")
            list(APPEND source_files ${file})
        elseif(file MATCHES "\\.(h|hpp|hxx|hh)$")
            list(APPEND header_files ${file})
        endif()
    endforeach()
    
    # 返回结果
    set(${source_list_var} ${source_files} PARENT_SCOPE)
    set(${header_list_var} ${header_files} PARENT_SCOPE)
endfunction()

# 递归查找所有源文件和头文件
recursive_collect_sources(src SOURCE_FILES HEADER_FILES)

# 显示找到的文件和头文件目录
message(STATUS "Found source files:")
foreach(file ${SOURCE_FILES})
    message(STATUS "[ ${file} ]")
endforeach()

message(STATUS "Found header files:")
foreach(file ${HEADER_FILES})
    message(STATUS "[ ${file} ]")
endforeach()

# 添加源文件到执行程序
add_executable(${TARGETS} ${SOURCE_FILES})


# 添加头文件目录
target_include_directories(${TARGETS} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src

    ${CMAKE_CURRENT_SOURCE_DIR}/extlib/include
)