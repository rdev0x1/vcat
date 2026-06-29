add_executable(vcat
  main.c
  log.c
  config.c)

add_subdirectory(ethercat)
add_subdirectory(sim)
add_subdirectory(net)
add_subdirectory(timing)

target_include_directories(vcat PRIVATE
  "${PROJECT_SOURCE_DIR}/include")

target_link_libraries(vcat PRIVATE
  vcat_ethercat
  vcat_sim
  vcat_net
  vcat_timing)

install(TARGETS vcat
  RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
