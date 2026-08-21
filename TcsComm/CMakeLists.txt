# 可执行文件输出到 bin/（与原 Makefile 布局一致）
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)

# comm 基础库源码（原 comm_lib），直接编译进主程序，不生成静态库
file(GLOB COMM_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/comm/src/*.c)
file(GLOB POWERLINK_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*/*.c)

add_executable(PowerLink ${COMM_SOURCES} ${POWERLINK_SOURCES})

target_include_directories(PowerLink PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/comm/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if(UNIX)
    target_link_libraries(PowerLink PRIVATE pthread rt m)
endif()

# 版本号：git 短提交号 + 脏标记，供 version.h 使用
execute_process(
    COMMAND git rev-parse --short HEAD
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    OUTPUT_VARIABLE VER_GIT_HASH
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
)
execute_process(
    COMMAND git status --porcelain
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    OUTPUT_VARIABLE VER_GIT_DIRTY
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
)
if(VER_GIT_DIRTY)
    set(VER_GIT_HASH "${VER_GIT_HASH}-dirty")
endif()
if(NOT VER_GIT_HASH)
    set(VER_GIT_HASH "unknown")
endif()
target_compile_definitions(PowerLink PRIVATE VER_GIT_HASH="${VER_GIT_HASH}")

message(STATUS "PowerLink: version=${VER_GIT_HASH} platform=${CCENV}")