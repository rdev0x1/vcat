cmake_minimum_required(VERSION 3.20)

project(vcat
  VERSION 0.1.0
  DESCRIPTION "EtherCAT virtual slave chain simulator"
  LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_INSTALL_DEFAULT_DIRECTORY_PERMISSIONS
  OWNER_READ OWNER_WRITE OWNER_EXECUTE
  GROUP_READ GROUP_EXECUTE
  WORLD_READ WORLD_EXECUTE)

include(GNUInstallDirs)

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

install(FILES
  "${CMAKE_CURRENT_SOURCE_DIR}/README.md"
  "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE"
  DESTINATION "${CMAKE_INSTALL_DOCDIR}")

install(FILES
  "${CMAKE_CURRENT_SOURCE_DIR}/configs/minimal.toml"
  "${CMAKE_CURRENT_SOURCE_DIR}/configs/120-slaves.toml"
  "${CMAKE_CURRENT_SOURCE_DIR}/configs/captured-9-slaves.toml"
  DESTINATION "${CMAKE_INSTALL_SYSCONFDIR}/vcat")

install(PROGRAMS
  "${CMAKE_CURRENT_SOURCE_DIR}/scripts/run-120-slaves.sh"
  "${CMAKE_CURRENT_SOURCE_DIR}/scripts/setup-nic.sh"
  "${CMAKE_CURRENT_SOURCE_DIR}/scripts/setup-rt.sh"
  DESTINATION "${CMAKE_INSTALL_DATADIR}/vcat/scripts")

install(PROGRAMS
  "${CMAKE_CURRENT_SOURCE_DIR}/tools/gen-slaves.py"
  "${CMAKE_CURRENT_SOURCE_DIR}/tools/vcat-dump.py"
  "${CMAKE_CURRENT_SOURCE_DIR}/tools/vcat-stats.py"
  DESTINATION "${CMAKE_INSTALL_DATADIR}/vcat/tools")

include(VcatPackaging)
