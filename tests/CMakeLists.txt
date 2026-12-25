add_executable(shoutvst_tests
  main.cpp
  FakeServer.cpp
  Signals.cpp
  AudioRingTests.cpp
  EncoderTests.cpp
  ResamplerTests.cpp
  SettingsCodecTests.cpp
  SettingsValidatorTests.cpp
  ShoutConnectionTests.cpp
  StreamerTests.cpp
  TextsTests.cpp)

target_include_directories(shoutvst_tests SYSTEM PRIVATE ${doctest_SOURCE_DIR})
target_link_libraries(shoutvst_tests PRIVATE shoutvst_core shoutvst_vorbis)
if(WIN32)
  target_link_libraries(shoutvst_tests PRIVATE ws2_32)
endif()
shoutvst_own_code(shoutvst_tests)

add_test(NAME shoutvst_tests COMMAND shoutvst_tests)
set_tests_properties(shoutvst_tests PROPERTIES TIMEOUT 180)
