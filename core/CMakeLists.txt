add_library(crkwshout_core STATIC
  src/AudioRing.cpp
  src/EncoderFactory.cpp
  src/Language.cpp
  src/Mp3Encoder.cpp
  src/Resampler.cpp
  src/RetryPlan.cpp
  src/SettingsCodec.cpp
  src/SettingsValidator.cpp
  src/ShoutConnection.cpp
  src/ShoutLibrary.cpp
  src/Streamer.cpp
  src/Texts.cpp
  src/VorbisEncoder.cpp)

target_include_directories(crkwshout_core PUBLIC include)
target_link_libraries(crkwshout_core PRIVATE crkwshout_lame crkwshout_vorbis crkwshout_shout)
if(NOT WIN32)
  find_package(Threads REQUIRED)
  target_link_libraries(crkwshout_core PUBLIC Threads::Threads)
endif()
crkwshout_own_code(crkwshout_core)
