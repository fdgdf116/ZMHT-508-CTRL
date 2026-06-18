cmake_minimum_required(VERSION 3.5.1)

project(prj_508_ctrl)

set(APP_TARGET "prj_508_ctrl")
set(DAEMON_TARGET "prj_508_daemon")

# 传递固件版本
if(DEFINED FW_VERSION_DEF)
    message(STATUS "FW_Version: ${FW_VERSION_DEF}")
    add_definitions(-DArmSoftwareVersion="${FW_VERSION_DEF}")
endif()

set(CMAKE_CXX_FLAGS_DEBUG "-fPIC -O0 -g -Wall -fpermissive")
set(CMAKE_CXX_FLAGS_RELEASE "-fPIC -O3 -Wall -fpermissive")

set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(CMAKE_C_COMPILER /home/ascend310/workspace/gcc-linaro-7.5.0-2019.12-x86_64_aarch64-linux-gnu/bin/aarch64-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER /home/ascend310/workspace/gcc-linaro-7.5.0-2019.12-x86_64_aarch64-linux-gnu/bin/aarch64-linux-gnu-g++)

# 从指定目录递归获取到所有源文件list, 头文件list, 头文件目录list
function(recursive_collect_sources directory source_list_var header_list_var header_dir_list_var)
    file(GLOB_RECURSE all_files
        LIST_DIRECTORIES false
        RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
        "${directory}/*.cpp"
        "${directory}/*.c"
        "${directory}/*.cxx"
        "${directory}/*.cc"
        "${directory}/*.C"
        "${directory}/*.c++"
        "${directory}/*.h"
        "${directory}/*.hpp"
        "${directory}/*.hxx"
        "${directory}/*.hh"
        "${directory}/*.H"
        "${directory}/*.inl"
        "${directory}/*.ipp"
    )

    set(source_files "")
    set(header_files "")
    set(header_dirs "")

    foreach(file ${all_files})
        get_filename_component(file_ext ${file} EXT)

        if(file_ext MATCHES "\\.(cpp|c|cxx|cc|C|c\\+\\+)$")
            list(APPEND source_files ${file})
        elseif(file_ext MATCHES "\\.(h|hpp|hxx|hh|H|inl|ipp)$")
            list(APPEND header_files ${file})
            get_filename_component(file_dir ${file} DIRECTORY)

            if(NOT IS_ABSOLUTE ${file_dir})
                set(abs_dir ${CMAKE_CURRENT_SOURCE_DIR}/${file_dir})
            else()
                set(abs_dir ${file_dir})
            endif()

            list(FIND header_dirs ${abs_dir} dir_index)
            if(dir_index EQUAL -1)
                list(APPEND header_dirs ${abs_dir})
            endif()
        endif()
    endforeach()

    list(SORT header_dirs)

    set(${source_list_var} ${source_files} PARENT_SCOPE)
    set(${header_list_var} ${header_files} PARENT_SCOPE)
    set(${header_dir_list_var} ${header_dirs} PARENT_SCOPE)
endfunction()

# 主程序、公共模块、守护进程分别收集，避免两个入口互相混编
recursive_collect_sources(src/app APP_SOURCE_FILES APP_HEADER_FILES APP_HEADER_DIRS)
recursive_collect_sources(src/common COMMON_SOURCE_FILES COMMON_HEADER_FILES COMMON_HEADER_DIRS)
recursive_collect_sources(src/daemon DAEMON_SOURCE_FILES DAEMON_HEADER_FILES DAEMON_HEADER_DIRS)

set(ALL_SOURCE_FILES
    ${APP_SOURCE_FILES}
    ${COMMON_SOURCE_FILES}
    ${DAEMON_SOURCE_FILES}
)

set(ALL_HEADER_FILES
    ${APP_HEADER_FILES}
    ${COMMON_HEADER_FILES}
    ${DAEMON_HEADER_FILES}
)

message(STATUS "Found source files:")
foreach(file ${ALL_SOURCE_FILES})
    message(STATUS "[ ${file} ]")
endforeach()

message(STATUS "Found header files:")
foreach(file ${ALL_HEADER_FILES})
    message(STATUS "[ ${file} ]")
endforeach()

link_directories(${CMAKE_SOURCE_DIR}/extlib/lib/zlog/)

# 主控制程序：src/app + src/common
add_executable(${APP_TARGET}
    ${APP_SOURCE_FILES}
    ${COMMON_SOURCE_FILES}
)

# 守护进程：src/daemon
add_executable(${DAEMON_TARGET}
    ${DAEMON_SOURCE_FILES}
)

target_include_directories(${APP_TARGET} PRIVATE
    ${APP_HEADER_DIRS}
    ${COMMON_HEADER_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/extlib/include
)

target_include_directories(${DAEMON_TARGET} PRIVATE
    ${DAEMON_HEADER_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/json
)

target_link_libraries(${APP_TARGET}
    pthread
    # zlog
)

target_link_libraries(${DAEMON_TARGET}
    pthread
)