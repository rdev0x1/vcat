find_program(CLANG_EXE clang)

if(NOT CLANG_EXE)
  message(FATAL_ERROR "clang is required to build XDP BPF objects")
endif()

add_custom_command(
  OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/vcat_xdp.bpf.o"
  COMMAND "${CLANG_EXE}" -O2 -g -target bpf
          -I"${CMAKE_CURRENT_SOURCE_DIR}"
          -c "${CMAKE_CURRENT_SOURCE_DIR}/vcat_xdp.bpf.c"
          -o "${CMAKE_CURRENT_BINARY_DIR}/vcat_xdp.bpf.o"
  DEPENDS vcat_xdp.bpf.c vcat_xdp_common.h
  VERBATIM)

add_custom_target(vcat_xdp_bpf ALL
  DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/vcat_xdp.bpf.o")
