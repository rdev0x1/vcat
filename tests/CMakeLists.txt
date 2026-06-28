add_executable(vcat_unit_basic
  unit/basic.c)

target_include_directories(vcat_unit_basic PRIVATE
  "${PROJECT_SOURCE_DIR}/include")

target_link_libraries(vcat_unit_basic PRIVATE
  vcat_ethercat
  vcat_sim)

add_test(NAME vcat_unit_basic COMMAND vcat_unit_basic)

add_executable(vcat_unit_frame_parser
  unit/frame_parser.c)

target_include_directories(vcat_unit_frame_parser PRIVATE
  "${PROJECT_SOURCE_DIR}/include")

target_link_libraries(vcat_unit_frame_parser PRIVATE
  vcat_ethercat)

add_test(NAME vcat_unit_frame_parser COMMAND vcat_unit_frame_parser)

add_executable(vcat_unit_config
  unit/config.c
  "${PROJECT_SOURCE_DIR}/src/config.c")

target_include_directories(vcat_unit_config PRIVATE
  "${PROJECT_SOURCE_DIR}/include")

target_link_libraries(vcat_unit_config PRIVATE
  vcat_net
  vcat_sim)

add_test(NAME vcat_unit_config COMMAND vcat_unit_config)
