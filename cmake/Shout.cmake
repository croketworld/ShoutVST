# libshout as a static library, without its own threads: CrkwShout uses each
# connection from one thread only.
set(shout_build_dir ${CMAKE_CURRENT_BINARY_DIR}/shout-build)
set(VERSION 2.4.6)
set(SHOUT_THREADSAFE 0)
set(SHOUT_TLS 0)
configure_file(${shout_SOURCE_DIR}/include/shout/shout.h.in ${shout_build_dir}/include/shout/shout.h @ONLY)

# Replaces one piece of a libshout file in a copy, and stops if it is not there.
function(crkwshout_patch_shout file old new)
  get_property(copied GLOBAL PROPERTY crkwshout_patched_${file})
  if(copied)
    file(READ ${shout_build_dir}/src/${file} content)
  else()
    file(READ ${shout_SOURCE_DIR}/src/${file} content)
    set_property(GLOBAL PROPERTY crkwshout_patched_${file} TRUE)
  endif()
  string(FIND "${content}" "${old}" position)
  if(position EQUAL -1)
    message(FATAL_ERROR "libshout: the text to correct in ${file} was not found")
  endif()
  string(REPLACE "${old}" "${new}" content "${content}")
  file(CONFIGURE OUTPUT ${shout_build_dir}/src/${file} CONTENT "${content}" @ONLY)
endfunction()

# shout_free() did nothing once the connection was closed, so every broadcast
# left its data, password included, in memory.
crkwshout_patch_shout(shout.c
  "    if (!self->connection)\n        return;\n\n    if (self->host)"
  "    if (self->connection)\n        shout_close(self);\n\n    if (self->host)")

# A server that never answers a title change must not hold the thread for ever.
# The limit is for each request: libshout forgets it after every answer, and
# servers usually answer the first one by asking for the password.
crkwshout_patch_shout(proto_http.c
  "#ifdef HAVE_OPENSSL\n    if (!connection->tls) {\n        /* Why not try Upgrade? */"
  "    if (!plan->is_source)\n        shout_connection_set_wait_timeout(connection, self, 4000);\n\n#ifdef HAVE_OPENSSL\n    if (!connection->tls) {\n        /* Why not try Upgrade? */")

# Only a broadcast can go on without an answer; a title without one has failed.
crkwshout_patch_shout(proto_http.c
  "connection->current_protocol_state == STATE_SOURCE && shout_connection_get_wait_timeout_happened"
  "connection->current_protocol_state == STATE_SOURCE && ((const shout_http_plan_t*)connection->plan)->is_source && shout_connection_get_wait_timeout_happened")

# libshout waited for ever for the rest of an answer that the server had cut.
# That text is only needed to use the same connection again.
crkwshout_patch_shout(proto_http.c
  "            if (content_length) {"
  "            if (content_length && can_reuse) {")

# Windows says "would block" while it connects, and libshout took it for a failure.
crkwshout_patch_shout(common/net/sock.c
  "    return error == EINPROGRESS || error == EALREADY;"
  "#ifdef _WIN32\n    if (error == WSAEWOULDBLOCK)\n        return 1;\n#endif\n    return error == EINPROGRESS || error == EALREADY;")

# A name can have several addresses: "localhost" is often IPv6 first, while the
# server listens on IPv4 only. All of them are tried, not just the first.
crkwshout_patch_shout(common/net/sock.c
  "            else\n                break;\n        }\n        ai = ai->ai_next;\n    }\n    if (head) freeaddrinfo (head);"
  "            else if (!ai->ai_next || sock_connected (sock, 2) == 1)\n                break;\n            else\n            {\n                sock_close (sock);\n                sock = SOCK_ERROR;\n            }\n        }\n        ai = ai->ai_next;\n    }\n    if (head) freeaddrinfo (head);")

# On Linux, writing to a server that has closed ends the whole program with
# SIGPIPE, audio program included. It has to be an ordinary error.
crkwshout_patch_shout(common/net/sock.c
  "    return send(sock, buff, len, 0);"
  "#ifdef MSG_NOSIGNAL\n    return send(sock, buff, len, MSG_NOSIGNAL);\n#else\n    return send(sock, buff, len, 0);\n#endif")

# CrkwShout never sends WebM, and that file does not build with Visual Studio.
set(shout_sources ${shout_build_dir}/src/common/net/sock.c ${CMAKE_CURRENT_SOURCE_DIR}/cmake/shout/no_webm.c ${shout_build_dir}/src/shout.c ${shout_build_dir}/src/proto_http.c)
foreach(name IN ITEMS util queue connection legacy icy proto_xaudiocast proto_icy proto_roaraudio
    format_ogg format_mp3 format_text codec_vorbis codec_opus
    common/net/resolver common/timing/timing common/httpp/httpp common/avl/avl)
  list(APPEND shout_sources ${shout_SOURCE_DIR}/src/${name}.c)
endforeach()

add_library(crkwshout_shout STATIC ${shout_sources})
target_include_directories(crkwshout_shout
  PUBLIC ${shout_build_dir}/include
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/cmake/shout ${shout_SOURCE_DIR}/src ${shout_SOURCE_DIR}/src/common ${shout_SOURCE_DIR}/src/common/net)
if(MSVC)
  target_include_directories(crkwshout_shout PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/cmake/shout/msvc)
endif()
target_compile_definitions(crkwshout_shout PRIVATE HAVE_CONFIG_H)
target_link_libraries(crkwshout_shout PRIVATE crkwshout_vorbis)
if(WIN32)
  target_link_libraries(crkwshout_shout PRIVATE ws2_32)
endif()
crkwshout_third_party(crkwshout_shout)
