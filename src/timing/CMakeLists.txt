add_library(vcat_timing STATIC
  clock.c
  latency.c
  cpu_isolation.c)

target_include_directories(vcat_timing PUBLIC
  "${PROJECT_SOURCE_DIR}/include")
