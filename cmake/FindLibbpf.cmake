find_path(LIBBPF_INCLUDE_DIR bpf/libbpf.h)
find_library(LIBBPF_LIBRARY bpf)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(Libbpf
  REQUIRED_VARS LIBBPF_INCLUDE_DIR LIBBPF_LIBRARY)

if(LIBBPF_FOUND AND NOT TARGET Libbpf::Libbpf)
  add_library(Libbpf::Libbpf UNKNOWN IMPORTED)
  set_target_properties(Libbpf::Libbpf PROPERTIES
    IMPORTED_LOCATION "${LIBBPF_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${LIBBPF_INCLUDE_DIR}")
endif()
