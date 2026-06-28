cmake_minimum_required(VERSION 3.20)

project(vcat
  VERSION 0.1.0
  DESCRIPTION "EtherCAT virtual slave chain simulator"
  LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(VcatOptions)

add_subdirectory(src)

if(VCAT_BUILD_XDP)
  add_subdirectory(xdp)
endif()

if(VCAT_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
