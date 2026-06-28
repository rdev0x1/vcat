add_library(vcat_net STATIC
  raw_socket.c
  af_xdp.c
  xdp_loader.c)

target_include_directories(vcat_net PUBLIC
  "${PROJECT_SOURCE_DIR}/include")

if(VCAT_ENABLE_XDP)
  find_package(Libbpf REQUIRED)
  target_compile_definitions(vcat_net PRIVATE VCAT_ENABLE_XDP=1)
  target_link_libraries(vcat_net PRIVATE Libbpf::Libbpf)
endif()
