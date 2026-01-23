cmake_minimum_required(VERSION 3.5.1)

project(prj_508_ctrl)

set(TARGETS "prj_508_ctrl")

#add_compile_options(-std=c++11)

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
    # 获取所有源文件和头文件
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
    
    # 分离源文件和头文件
    set(source_files "")
    set(header_files "")
    set(header_dirs "")
    
    foreach(file ${all_files})
        # 获取文件扩展名
        get_filename_component(file_ext ${file} EXT)
        
        # 源文件
        if(file_ext MATCHES "\\.(cpp|c|cxx|cc|C|c\\+\\+)$")
            list(APPEND source_files ${file})
            
        # 头文件
        elseif(file_ext MATCHES "\\.(h|hpp|hxx|hh|H|inl|ipp)$")
            list(APPEND header_files ${file})
            
            # 提取头文件所在目录
            get_filename_component(file_dir ${file} DIRECTORY)
            
            # 转换为绝对路径
            if(NOT IS_ABSOLUTE ${file_dir})
                set(abs_dir ${CMAKE_CURRENT_SOURCE_DIR}/${file_dir})
            else()
                set(abs_dir ${file_dir})
            endif()
            
            # 去重添加
            list(FIND header_dirs ${abs_dir} dir_index)
            if(dir_index EQUAL -1)
                list(APPEND header_dirs ${abs_dir})
            endif()
        endif()
    endforeach()
    
    # 对目录列表进行排序（可选）
    list(SORT header_dirs)
    
    # 返回结果
    set(${source_list_var} ${source_files} PARENT_SCOPE)
    set(${header_list_var} ${header_files} PARENT_SCOPE)
    set(${header_dir_list_var} ${header_dirs} PARENT_SCOPE)
    
endfunction()

# 递归查找所有源文件和头文件
recursive_collect_sources(src SOURCE_FILES HEADER_FILES HEADER_DIRS)

# 显示找到的文件和头文件目录
message(STATUS "Found source files:")
foreach(file ${SOURCE_FILES})
    message(STATUS "[ ${file} ]")
endforeach()

message(STATUS "Found header files:")
foreach(file ${HEADER_FILES})
    message(STATUS "[ ${file} ]")
endforeach()

# 添加库文件路径
link_directories(${CMAKE_SOURCE_DIR}/extlib/lib/zlog/)

# 添加源文件到执行程序
add_executable(${TARGETS} ${SOURCE_FILES})


# 添加头文件目录
target_include_directories(${TARGETS} PRIVATE
    ${HEADER_DIRS}

    ${CMAKE_CURRENT_SOURCE_DIR}/extlib/include
)

# 链接库文件
target_link_libraries(${TARGETS} 
	pthread
    # zlog
)