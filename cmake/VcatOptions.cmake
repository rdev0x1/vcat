option(VCAT_ENABLE_XDP "Enable AF_XDP/libbpf backend" OFF)
option(VCAT_BUILD_XDP "Build XDP BPF objects" OFF)
option(VCAT_BUILD_TESTS "Build tests" ON)

add_compile_definitions(
  _GNU_SOURCE
  _POSIX_C_SOURCE=200809L
)

add_compile_options(
  -Wall
  -Wextra
  -Wpedantic
  -Wshadow
  -Wconversion
  -Wstrict-prototypes
  -Wmissing-prototypes
)
