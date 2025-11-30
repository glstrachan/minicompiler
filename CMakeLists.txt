cmake_minimum_required(VERSION 3.10)
project(MiniCompiler)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_BUILD_TYPE Debug)

set(LLVM_DIR "/opt/local/libexec/llvm-18/lib/cmake/llvm")

find_package(LLVM REQUIRED CONFIG)

message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")

include_directories(${LLVM_INCLUDE_DIRS})
add_definitions(${LLVM_DEFINITIONS})

set(SOURCES
    src/main.cpp
)

include_directories(src)

add_executable(${PROJECT_NAME} ${SOURCES})

llvm_map_components_to_libnames(llvm_libs 
    core 
    support 
    native 
    orcjit
    executionengine
    interpreter
)

target_link_libraries(${PROJECT_NAME} ${llvm_libs})