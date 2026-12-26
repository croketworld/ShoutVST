add_executable(crkwshout_tests
  main.cpp
  FakeServer.cpp
  Signals.cpp
  AudioRingTests.cpp
  EncoderTests.cpp
  ReconnectionTests.cpp
  ResamplerTests.cpp
  RetryPlanTests.cpp
  SettingsCodecTests.cpp
  SettingsValidatorTests.cpp
  ShoutConnectionTests.cpp
  StreamerTests.cpp
  TextsTests.cpp)

target_include_directories(crkwshout_tests SYSTEM PRIVATE ${doctest_SOURCE_DIR})
target_link_libraries(crkwshout_tests PRIVATE crkwshout_core crkwshout_vorbis)
if(WIN32)
  target_link_libraries(crkwshout_tests PRIVATE ws2_32)
endif()
crkwshout_own_code(crkwshout_tests)

add_test(NAME crkwshout_tests COMMAND crkwshout_tests)
set_tests_properties(crkwshout_tests PROPERTIES TIMEOUT 180)
