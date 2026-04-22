cmake_minimum_required(VERSION 3.16)
project(MicroISA LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

find_package(LLVM 14 REQUIRED CONFIG)
message(STATUS "MicroISA using LLVM ${LLVM_PACKAGE_VERSION} (${LLVM_DIR})")

list(APPEND CMAKE_MODULE_PATH "${LLVM_CMAKE_DIR}")
include(TableGen)

include_directories(SYSTEM ${LLVM_INCLUDE_DIRS})
add_definitions(${LLVM_DEFINITIONS})

if(NOT LLVM_ENABLE_RTTI)
  add_compile_options(-fno-rtti)
endif()
add_compile_options(-Wall -Wextra -Wno-unused-parameter)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
set(MICROISA_TABLEGEN_OUTPUT_DIR ${CMAKE_BINARY_DIR}/generated)

add_subdirectory(td)
add_subdirectory(lib)
add_subdirectory(tools)

enable_testing()
add_subdirectory(test)
