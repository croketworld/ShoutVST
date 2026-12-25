# Nothing is installed: the plug-in stays in the build folder.
set(SMTG_CREATE_PLUGIN_LINK OFF CACHE BOOL "" FORCE)
set(SMTG_RUN_VST_VALIDATOR OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_USE_STATIC_CRT ON CACHE BOOL "" FORCE)
set(VSTGUI_STANDALONE OFF CACHE BOOL "" FORCE)
set(VSTGUI_TOOLS OFF CACHE BOOL "" FORCE)
set(VSTGUI_UISCRIPTING OFF CACHE BOOL "" FORCE)
add_subdirectory(${vst3sdk_SOURCE_DIR} ${vst3sdk_BINARY_DIR} EXCLUDE_FROM_ALL)
smtg_enable_vst3_sdk()

add_library(shoutvst_plugin_code STATIC
  src/Controller.cpp
  src/Editor.cpp
  src/Messages.cpp
  src/OpenPage.cpp
  src/Processor.cpp
  src/StateStream.cpp)
target_include_directories(shoutvst_plugin_code PUBLIC src)
target_compile_definitions(shoutvst_plugin_code PUBLIC SHOUTVST_VERSION="${PROJECT_VERSION}")
target_link_libraries(shoutvst_plugin_code PUBLIC shoutvst_core sdk vstgui_support)
shoutvst_own_code(shoutvst_plugin_code)
shoutvst_quiet_sdk_headers(shoutvst_plugin_code)

smtg_add_vst3plugin(shoutvst PACKAGE_NAME ShoutVST SOURCES_LIST src/Factory.cpp)
target_link_libraries(shoutvst PRIVATE shoutvst_plugin_code)
shoutvst_quiet_sdk_headers(shoutvst)
if(SHOUTVST_TESTS)
  add_library(shoutvst_sdk_stream STATIC ${vst3sdk_SOURCE_DIR}/public.sdk/source/common/memorystream.cpp)
  target_link_libraries(shoutvst_sdk_stream PUBLIC sdk_common)
  shoutvst_third_party(shoutvst_sdk_stream)
  add_executable(shoutvst_plugin_tests
    ../tests/main.cpp
    ../tests/FakeServer.cpp
    ../tests/PluginTests.cpp)
  target_include_directories(shoutvst_plugin_tests SYSTEM PRIVATE ${doctest_SOURCE_DIR})
  target_link_libraries(shoutvst_plugin_tests PRIVATE shoutvst_plugin_code shoutvst_sdk_stream sdk_hosting)
  if(WIN32)
    target_link_libraries(shoutvst_plugin_tests PRIVATE ws2_32)
  endif()
  shoutvst_own_code(shoutvst_plugin_tests)
  shoutvst_quiet_sdk_headers(shoutvst_plugin_tests)
  add_test(NAME shoutvst_plugin_tests COMMAND shoutvst_plugin_tests)
  set_tests_properties(shoutvst_plugin_tests PROPERTIES TIMEOUT 120)

  # Steinberg's own checks, on the plug-in as the audio programs load it.
  add_custom_target(shoutvst_checks ALL DEPENDS shoutvst validator)
  add_test(NAME vst3_validator COMMAND validator $<TARGET_PROPERTY:shoutvst,SMTG_PLUGIN_PACKAGE_PATH>)
  set_tests_properties(vst3_validator PROPERTIES TIMEOUT 180)
endif()