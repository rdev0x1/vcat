add_library(vcat_sim STATIC
  device.c
  slave.c
  chain.c
  pdo.c
  eeprom.c)

target_include_directories(vcat_sim PUBLIC
  "${PROJECT_SOURCE_DIR}/include")

target_link_libraries(vcat_sim PUBLIC vcat_ethercat)
