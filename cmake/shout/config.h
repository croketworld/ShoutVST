/* libshout configuration for CrkwShout: no TLS and no thread library.
   Without HAVE_STRCASESTR it opens a connection for each request, as on Windows. */
#ifndef CRKWSHOUT_SHOUT_CONFIG_H
#define CRKWSHOUT_SHOUT_CONFIG_H

#define LIBSHOUT_MAJOR 2
#define LIBSHOUT_MINOR 4
#define LIBSHOUT_MICRO 6
#define VERSION "2.4.6"
#define NO_THREAD 1
#define HAVE_VORBIS 1
#define HAVE_INTTYPES_H 1
#define HAVE_STDINT_H 1
#define HAVE_STRINGS_H 1
#define HAVE_GETADDRINFO 1
#define HAVE_GETNAMEINFO 1

#ifdef _WIN32
#define HAVE_WINSOCK2_H 1
#define HAVE_FTIME 1
#define HAVE_SYS_TIMEB_H 1
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#else
#define _GNU_SOURCE
#define HAVE_GETTIMEOFDAY 1
#define HAVE_INET_ATON 1
#define HAVE_INET_PTON 1
#define HAVE_NANOSLEEP 1
#define HAVE_POLL 1
#define HAVE_SYS_SELECT_H 1
#define HAVE_SYS_SOCKET_H 1
#define HAVE_SYS_TIME_H 1
#define HAVE_SYS_UIO_H 1
#define HAVE_ARPA_INET_H 1
#define HAVE_UNISTD_H 1
#define HAVE_WRITEV 1
#define TIME_WITH_SYS_TIME 1
#endif

#endif
