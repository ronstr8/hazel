AC_PREREQ([2.71])
AC_INIT([hazel],[5.0.1],[straightre@gmail.com])

RELEASE="Just for Show"
AC_SUBST([RELEASE])

AC_CONFIG_SRCDIR([src/hazel.c])
AC_CONFIG_HEADERS([config.h])
AC_CONFIG_MACRO_DIRS([m4])

AM_INIT_AUTOMAKE([foreign subdir-objects -Wall])

AC_PROG_CC
AM_PROG_AR

LT_INIT([dlopen])

AC_CANONICAL_HOST
AC_DEFINE_UNQUOTED([HOSTTYPE], ["$host"], [The canonical host type.])

is_win32=no
case "$host" in
    *cygwin* | *win32*)
        is_win32=yes
        LDFLAGS="$LDFLAGS -lws2_32"
        AC_DEFINE([HAZEL_HOST_WIN32],    [1], [Hazel built on Win32.])
        ;;
    *solaris*)
        LDFLAGS="$LDFLAGS -lnsl -lsocket"
        AC_DEFINE([HAZEL_HOST_SOLARIS],  [1], [Hazel built on Solaris.])
        ;;
    *linux*)
        AC_DEFINE([HAZEL_HOST_LINUX],    [1], [Hazel built on Linux.])
        ;;
    *-sco*)
        AC_DEFINE([HAZEL_HOST_SCO],      [1], [Hazel built on SCO.])
        ;;
    *freebsd*)
        AC_DEFINE([HAZEL_HOST_FREEBSD],  [1], [Hazel built on FreeBSD.])
        ;;
    *irix*)
        AC_DEFINE([HAZEL_HOST_IRIX],     [1], [Hazel built on IRIX.])
        ;;
    *darwin*)
        AC_DEFINE([HAZEL_HOST_DARWIN],   [1], [Hazel built on Mac OS X.])
        ;;
esac
AM_CONDITIONAL([WIN32CC], [test "x$is_win32" = xyes])

AC_CHECK_FUNCS([memset strerror strstr strtol vsnprintf strdup \
    flock getcwd uname clock geteuid crypt strptime strftime])

dnl Optional disabling of file locking.
AC_ARG_ENABLE([locking],
    [AS_HELP_STRING([--disable-locking], [disable file locking @<:@default: enabled@:>@])],
    [],
    [enable_locking=yes])
AS_IF([test "x$enable_locking" != xyes],
    [AC_DEFINE([DISABLE_LOCKING], [1], [Set true to disable all file locking.])])

dnl Optional crypt() support.
AC_ARG_ENABLE([crypt],
    [AS_HELP_STRING([--disable-crypt], [disable crypt() support @<:@default: enabled@:>@])],
    [],
    [enable_crypt=yes])
AS_IF([test "x$enable_crypt" = xyes], [
    case "$host" in
        *darwin*)  CRYPTLIB="-lcrypto" ;;
        *)         CRYPTLIB="-lcrypt"  ;;
    esac
    AC_DEFINE([USECRYPT], [1], [Set true to enable crypt() support.])
], [
    CRYPTLIB=""
])
AC_SUBST([CRYPTLIB])
AM_CONDITIONAL([USECRYPT], [test "x$enable_crypt" = xyes])

dnl Plugin support.
AC_ARG_ENABLE([plugins],
    [AS_HELP_STRING([--disable-plugins], [disable plugin support @<:@default: enabled@:>@])],
    [],
    [enable_plugins=yes])
AS_IF([test "x$enable_plugins" = xyes], [
    case "$host" in
        *cygwin* | *win32*)   LDFLAGS_PLUGINS="-export-dynamic" ;;
        *solaris*)             LDFLAGS_PLUGINS="-ldl -export-dynamic" ;;
        *-sco*)               LDFLAGS_PLUGINS="-Bexport -lsocket -ldl -export-dynamic" ;;
        *linux*)              LDFLAGS_PLUGINS="-rdynamic -ldl -export-dynamic" ;;
        *freebsd* | *darwin*) LDFLAGS_PLUGINS="-rdynamic -export-dynamic" ;;
        *)                    LDFLAGS_PLUGINS="" ;;
    esac
], [
    LDFLAGS_PLUGINS=""
    AC_DEFINE([DISABLE_PLUGINS], [1], [Set true to disable plugin calls.])
])
AC_SUBST([LDFLAGS_PLUGINS])
AM_CONDITIONAL([HAVE_PLUGINS], [test "x$enable_plugins" = xyes])

AC_CONFIG_SUBDIRS([plugins])
AC_CONFIG_FILES([Makefile src/Makefile src/version.h])
AC_OUTPUT
