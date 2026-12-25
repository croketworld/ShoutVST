add_library(shoutvst_core STATIC
  src/AudioRing.cpp
  src/EncoderFactory.cpp
  src/Language.cpp
  src/Mp3Encoder.cpp
  src/Resampler.cpp
  src/SettingsCodec.cpp
  src/SettingsValidator.cpp
  src/ShoutConnection.cpp
  src/ShoutLibrary.cpp
  src/Streamer.cpp
  src/Texts.cpp
  src/VorbisEncoder.cpp)

target_include_directories(shoutvst_core PUBLIC include)
target_link_libraries(shoutvst_core PRIVATE shoutvst_lame shoutvst_vorbis shoutvst_shout)
if(NOT WIN32)
  find_package(Threads REQUIRED)
  target_link_libraries(shoutvst_core PUBLIC Threads::Threads)
endif()
shoutvst_own_code(shoutvst_core)
