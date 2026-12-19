/*
 * Hand-written libcurl config for Windows (MinGW-w64 / GCC, Schannel TLS).
 * curl's own lib/config-win32.h only accepts old MSVC, so MinGW uses this file.
 * Feature switches (CURL_DISABLE_*) are -D flags in ../../Makefile.
 */
#ifndef HEADER_CURL_CONFIG_VENDORED_WIN_H
#define HEADER_CURL_CONFIG_VENDORED_WIN_H

#define HAVE_FCNTL_H 1
#define HAVE_IO_H 1
#define HAVE_LOCALE_H 1
#define HAVE_STDBOOL_H 1
#define HAVE_BOOL_T 1
#define HAVE_STDINT_H 1
#define HAVE_INTTYPES_H 1
#define HAVE_SYS_STAT_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_SYS_UTIME_H 1
#define HAVE_UTIME_H 1

#define HAVE_CLOSESOCKET 1
#define HAVE_FREEADDRINFO 1
#define HAVE_GETADDRINFO 1
#define HAVE_GETADDRINFO_THREADSAFE 1
#define HAVE_GETHOSTNAME 1
#define HAVE_GETPEERNAME 1
#define HAVE_GETSOCKNAME 1
#define HAVE_IOCTLSOCKET 1
#define HAVE_IOCTLSOCKET_FIONBIO 1
#define HAVE_SETLOCALE 1
#define HAVE_SOCKET 1
#define HAVE_UTIME 1
#define HAVE_SIGNAL 1
#define HAVE_STRCASECMP 1
#define HAVE_STRUCT_SOCKADDR_STORAGE 1
#define HAVE_STRUCT_TIMEVAL 1
#define HAVE_SOCKADDR_IN6_SIN6_SCOPE_ID 1

#define RECV_TYPE_ARG1 SOCKET
#define RECV_TYPE_ARG2 char *
#define RECV_TYPE_ARG3 int
#define RECV_TYPE_ARG4 int
#define RECV_TYPE_RETV int
#define HAVE_RECV 1
#define SEND_TYPE_ARG1 SOCKET
#define SEND_TYPE_ARG2 char *
#define SEND_TYPE_ARG3 int
#define SEND_TYPE_ARG4 int
#define SEND_TYPE_RETV int
#define HAVE_SEND 1

#define SIZEOF_INT 4
#define SIZEOF_LONG 4
#define SIZEOF_SIZE_T __SIZEOF_SIZE_T__
#define SIZEOF_OFF_T 4
#define SIZEOF_CURL_OFF_T 8
#define SIZEOF_TIME_T 8

#define USE_IPV6 1
#define USE_RESOLV_THREADED 1
#define USE_THREADS_WIN32 1

#ifdef _WIN64
#define CURL_OS "x86_64-pc-win32"
#else
#define CURL_OS "i686-pc-win32"
#endif

#endif
