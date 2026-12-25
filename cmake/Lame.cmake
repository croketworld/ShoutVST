# LAME as a static library, encoder only.
file(GLOB lame_sources ${lame_SOURCE_DIR}/libmp3lame/*.c)
if(CMAKE_SYSTEM_PROCESSOR MATCHES "AMD64|x86_64")
  file(GLOB lame_vector_sources
    ${lame_SOURCE_DIR}/libmp3lame/vector/xmm_*.c
    ${lame_SOURCE_DIR}/libmp3lame/vector/avx*.c)
endif()

set(lame_config_dir ${CMAKE_CURRENT_BINARY_DIR}/lame-config)
if(MSVC)
  configure_file(${lame_SOURCE_DIR}/configMS.h ${lame_config_dir}/config.h COPYONLY)
else()
  configure_file(cmake/lame-config.h ${lame_config_dir}/config.h COPYONLY)
endif()

add_library(crkwshout_lame STATIC ${lame_sources} ${lame_vector_sources})
target_compile_definitions(crkwshout_lame PRIVATE HAVE_CONFIG_H)
target_include_directories(crkwshout_lame
  PUBLIC ${lame_SOURCE_DIR}/include
  PRIVATE ${lame_config_dir} ${lame_SOURCE_DIR} ${lame_SOURCE_DIR}/libmp3lame ${lame_SOURCE_DIR}/mpglib)
crkwshout_third_party(crkwshout_lame)
