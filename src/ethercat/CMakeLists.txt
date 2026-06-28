add_library(vcat_ethercat STATIC
  frame.c
  datagram.c
  commands.c)

target_include_directories(vcat_ethercat PUBLIC
  "${PROJECT_SOURCE_DIR}/include")
