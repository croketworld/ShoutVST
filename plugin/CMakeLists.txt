# Nothing is installed: the plug-in stays in the build folder.
set(SMTG_CREATE_PLUGIN_LINK OFF CACHE BOOL "" FORCE)
set(SMTG_RUN_VST_VALIDATOR OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_USE_STATIC_CRT ON CACHE BOOL "" FORCE)
set(VSTGUI_STANDALONE OFF CACHE BOOL "" FORCE)
set(VSTGUI_TOOLS OFF CACHE BOOL "" FORCE)
set(VSTGUI_UISCRIPTING OFF CACHE BOOL "" FORCE)
add_subdirectory(${vst3sdk_SOURCE_DIR} ${vst3sdk_BINARY_DIR} EXCLUDE_FROM_ALL SYSTEM)
smtg_enable_vst3_sdk()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  include(${PROJECT_SOURCE_DIR}/cmake/SecureTextEdit.cmake)
  crkwshout_hide_typed_passwords()
endif()

add_library(crkwshout_plugin_code STATIC
  src/Controller.cpp
  src/Editor.cpp
  src/Messages.cpp
  src/OpenPage.cpp
  src/Processor.cpp
  src/StateStream.cpp)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  target_sources(crkwshout_plugin_code PRIVATE src/LinuxRunLoop.cpp)
endif()
target_include_directories(crkwshout_plugin_code PUBLIC src)
target_compile_definitions(crkwshout_plugin_code PUBLIC CRKWSHOUT_VERSION="${PROJECT_VERSION}")
target_link_libraries(crkwshout_plugin_code PUBLIC crkwshout_core sdk vstgui_support)
crkwshout_own_code(crkwshout_plugin_code)
crkwshout_quiet_sdk_headers(crkwshout_plugin_code)

smtg_add_vst3plugin(crkwshout PACKAGE_NAME CrkwShout SOURCES_LIST src/Factory.cpp)
target_link_libraries(crkwshout PRIVATE crkwshout_plugin_code)
crkwshout_quiet_sdk_headers(crkwshout)
if(CRKWSHOUT_TESTS)
  add_library(crkwshout_sdk_stream STATIC ${vst3sdk_SOURCE_DIR}/public.sdk/source/common/memorystream.cpp)
  target_link_libraries(crkwshout_sdk_stream PUBLIC sdk_common)
  crkwshout_third_party(crkwshout_sdk_stream)
  add_executable(crkwshout_plugin_tests
    ../tests/main.cpp
    ../tests/FakeServer.cpp
    ../tests/ModuleHandle.cpp
    ../tests/PluginTests.cpp)
  target_include_directories(crkwshout_plugin_tests SYSTEM PRIVATE ${doctest_SOURCE_DIR})
  target_link_libraries(crkwshout_plugin_tests PRIVATE crkwshout_plugin_code crkwshout_sdk_stream sdk_hosting)
  if(WIN32)
    target_link_libraries(crkwshout_plugin_tests PRIVATE ws2_32)
  else()
    # The SDK asks for the factory of the plug-in, and GNU ld reads each library once.
    target_sources(crkwshout_plugin_tests PRIVATE src/Factory.cpp)
    target_link_libraries(crkwshout_plugin_tests PRIVATE vstgui_support sdk)
  endif()
  crkwshout_own_code(crkwshout_plugin_tests)
  crkwshout_quiet_sdk_headers(crkwshout_plugin_tests)
  add_test(NAME crkwshout_plugin_tests COMMAND crkwshout_plugin_tests)
  set_tests_properties(crkwshout_plugin_tests PROPERTIES TIMEOUT 120)

  if(WIN32)
    # They open windows: they do nothing unless CRKWSHOUT_DISPOSABLE_WINDOWS is 1.
    add_executable(crkwshout_window_tests
      ../tests/FakeServer.cpp
      ../tests/ModuleHandle.cpp
      ../tests/WindowTests.cpp)
    target_include_directories(crkwshout_window_tests SYSTEM PRIVATE ${doctest_SOURCE_DIR})
    target_link_libraries(crkwshout_window_tests PRIVATE crkwshout_plugin_code crkwshout_sdk_stream sdk_hosting d2d1 d3d11 ws2_32)
    crkwshout_own_code(crkwshout_window_tests)
    crkwshout_quiet_sdk_headers(crkwshout_window_tests)
  endif()

  # Steinberg's own checks, on the plug-in as the audio programs load it.
  add_custom_target(crkwshout_checks ALL DEPENDS crkwshout validator)
  add_test(NAME vst3_validator COMMAND validator $<TARGET_GENEX_EVAL:crkwshout,$<TARGET_PROPERTY:crkwshout,SMTG_PLUGIN_PACKAGE_PATH>>)
  set_tests_properties(vst3_validator PROPERTIES TIMEOUT 180)
endif()