
dnl Package name, version, and the quirky little phrase serving as a release alias.

PACKAGE="hazel"
VERSION="5.0.1"
RELEASE="Just for Show"

dnl Process with autoconf to create a configure script.

dnl AC_INIT


dnl autoconf errored out for these checks.  maybe not used anymore?  (meb 20070908)
dnl ifdef([m4_pattern_allow], [m4_pattern_allow([AC_LIBTOOL_DLOPEN])])
dnl ifdef([m4_pattern_allow], [m4_pattern_allow([AC_PROG_LIBTOOL])])

dnl To put libtool macros in our directory
AC_CONFIG_MACRO_DIR([m4])


AC_INIT([hazel], [VERSION])

AC_SUBST(VERSION)
AC_SUBST(RELEASE)
AC_CONFIG_SRCDIR([hazel.c])
AC_CONFIG_FILES([version.h])

AM_INIT_AUTOMAKE

dnl Enable building of the convenience library
dnl and set LIBLTDL accordingly
dnl AC_LIBLTDL_CONVENIENCE
dnl Substitute INCLTDL and LIBLTDL in the Makefiles
dnl AC_SUBST(INCLTDL)
dnl AC_SUBST(LIBLTDL)
dnl AC_LIBTOOL_TAGS is supported in libtool 1.6+ (not yet released)
dnl it can be used to avoid cxx/c++ and fortran checks
AC_LIBTOOL_TAGS([])
dnl Check for dlopen support
AC_LIBTOOL_DLOPEN
dnl Configure libtool
dnl AM_PROG_LIBTOOL
AC_PROG_LIBTOOL
dnl Configure libltdl and other subdirectories
AC_CONFIG_SUBDIRS(plugins)

dnl AM_SANITY_CHECK
dnl AC_ARG_PROGRAM
AC_PROG_MAKE_SET

dnl Put all defines into an config.h.
AM_CONFIG_HEADER(config.h)

dnl Get the host.  This requires install.sh, config.guess, config.sub.
dnl AC_CANONICAL_HOST
AC_MSG_CHECKING(cached information)
hostcheck="$host"
AC_CACHE_VAL(ac_cv_hostcheck, [ ac_cv_hostcheck="$hostcheck" ])
if test "$ac_cv_hostcheck" != "$hostcheck"; then
  AC_MSG_RESULT(changed)
  AC_MSG_WARN(config.cache exists!)
  AC_MSG_ERROR(you must do 'make distclean' first to compile for different host or different parameters.)
else
  AC_MSG_RESULT(ok)
fi


dnl Package name and version.
PACKAGE=hazel
AC_SUBST(PACKAGE)

dnl Checks for programs.
AC_PROG_CC(cl egcs gcc cc)
dnl AC_PROG_INSTALL

dnl Setup definition for host type.
AC_DEFINE_UNQUOTED(HOSTTYPE, "$host", [The canonical host type.])

dnl Some platform checks.
case "$host" in
        *cygwin* | *win32*)
        CFLAGS="$CFLAGS" # -mno-cygwin"
        LDFLAGS="$LDFLAGS -lws2_32 -mno-cygwin -mwindows"
        AC_DEFINE(HAZEL_HOST_WIN32, 1, [Hazel built on Win32.])
        ;;
        *solaris*)
        LDFLAGS="$LDFLAGS -lnsl -lsocket"
        AC_DEFINE(HAZEL_HOST_SOLARIS, 1, [Hazel built on Solaris.])
        ;;
        *linux*)
        AC_DEFINE(HAZEL_HOST_LINUX, 1, [Hazel built on Linux.])
        ;;
        *-sco*)
        AC_DEFINE(HAZEL_HOST_SCO, 1, [Hazel built on SCO.])
        ;;
        *freebsd*)
        AC_DEFINE(HAZEL_HOST_FREEBSD, 1, [Hazel built on FreeBSD.])
        ;;
        *irix*)
        AC_DEFINE(HAZEL_HOST_IRIX, 1, [Hazel built on IRIX.])
        ;;
        *darwin*)
        AC_DEFINE(HAZEL_HOST_DARWIN, 1, [Hazel built on Mac OS X.])
        macflag=1
        ;;
esac

dnl Checks for libraries.

dnl Checks for header files.
dnl AC_HEADER_DIRENT
dnl AC_HEADER_STDC
dnl AC_CHECK_HEADERS(unistd.h)

dnl Checks for typedefs, structures, and compiler characteristics.
dnl AC_C_CONST
dnl AC_TYPE_MODE_T
dnl AC_TYPE_SIZE_T
AC_STRUCT_TM
AC_STRUCT_TIMEZONE

dnl Checks for library functions.
dnl AC_TYPE_SIGNAL
AC_FUNC_STRFTIME
AC_FUNC_VPRINTF
AC_CHECK_FUNCS(memset strerror strstr strtol vsnprintf strdup)
AC_CHECK_FUNCS(flock getcwd uname clock geteuid crypt strptime)

dnl Optional disabling of file locking support for those platforms
dnl without it, or without a portable method.  This is a good example
dnl of an `enable' default, discovered after many hours of brute force.
AC_MSG_CHECKING(for file locking support)
AC_ARG_ENABLE(locking,
  [  --enable-locking         enable file locking (default=YES)],
  ,
  enable_locking=yes)
if test "$enable_locking" = "yes"; then 
  AC_MSG_RESULT(yes)
else
  AC_DEFINE_UNQUOTED(DISABLE_LOCKING, 1, [Set true to disable all file locking.])
  AC_MSG_RESULT(no)
fi
AC_SUBST(enable_locking)

dnl Optional disabling of static builds.
AC_MSG_CHECKING(whether static linking is desired)
AC_ARG_ENABLE(static,
  [  --enable-static          enable static linking (default=YES)],
  ,
  enable_static=yes)
if test "$enable_static" = "yes"; then 
  staticflags="-static -all-static"
  AC_MSG_RESULT(yes)
else
  staticflags=
  AC_MSG_RESULT(no)
fi
AC_SUBST(staticflags)

dnl Enable certain WIN32 cross-compile tweakage
AC_MSG_CHECKING(whether cross-compiling for win32)
AC_ARG_ENABLE(win32,
  [  --enable-win32           enable win32 cross-compile options (default=NO)],
  ,
  enable_win32=no)
if test "$enable_win32" = "yes"; then
  AC_MSG_RESULT(yes)
  AM_CONDITIONAL(WIN32CC, true)
else
  AC_MSG_RESULT(no)
  AM_CONDITIONAL(WIN32CC, false)
fi

dnl Option for disabling crypt() support.
AC_MSG_CHECKING(whether crypt() should be used)
AC_ARG_ENABLE(crypt,
  [  --enable-crypt           enable standard crypt() support (default=YES)],
  ,
  enable_crypt=yes)
if test "$enable_crypt" = "yes"; then
  AC_MSG_RESULT(yes)
  AM_CONDITIONAL(USECRYPT, true)
  CRYPTLIB="-lcrypt"
  AC_DEFINE_UNQUOTED(USECRYPT, 1, [Set true to enable crypt() support.])
else
  AC_MSG_RESULT(no)
  AM_CONDITIONAL(USECRYPT, false)
fi

dnl If we're on a Mac, we need to use the crypto library instead.
AC_MSG_CHECKING(whether we need the crypto library for Mac)
if test "$enable_crypt" = "yes" -a "$macflag" = 1; then
  AC_MSG_RESULT(yes)
  CRYPTLIB="-lcrypto"
else
  AC_MSG_RESULT(no)
fi
AC_SUBST(CRYPTLIB)

dnl Optional disabling of plugin support.
AC_MSG_CHECKING(for plugin support)
AC_ARG_ENABLE(plugins,
  [  --enable-plugins         enable plugins (default=YES)],
  ,
  enable_plugins=yes)
if test "$enable_plugins" = "yes"; then 
  case "$host" in
	*cygwin* | *win32*)
	LDFLAGS_PLUGINS="-export-dynamic -mwindows" # -rdynamic  
	;;
  	*solaris*)
	LDFLAGS_PLUGINS="-ldl -export-dynamic"
	AC_DEFINE(HAZEL_HOST_SOLARIS, 1, [Hazel built on Solaris.])
	;;
  	*-sco*)
	LDFLAGS="-Bexport -lsocket"
	LDFLAGS_PLUGINS="-Bexport -lsocket -ldl -export-dynamic"
	;;
  	*linux*)
	LDFLAGS=""
	LDFLAGS_PLUGINS="-rdynamic -ldl -export-dynamic"
	;;
  	*freebsd*)
	LDFLAGS=""
	LDFLAGS_PLUGINS="-rdynamic -export-dynamic"
	;;
  	*darwin*)
	LDFLAGS=""
	LDFLAGS_PLUGINS="-rdynamic -export-dynamic"
	;;
  esac
  PLUGINS_DIR="plugins"
  AC_MSG_RESULT(yes)
else
  # don't want to blank PLUGINS_DIR, else they're not included in make dist
  # so, we have to make sure we don't have --disable-plugins when making dist
#  PLUGINS_DIR="plugins"
  PLUGINS_DIR=""
  AC_DEFINE_UNQUOTED(DISABLE_PLUGINS, 1, [Set true to disable plugin calls.])
  AC_MSG_RESULT(no)
fi

dnl Substitute some defines.
AC_SUBST(PLUGINS_DIR)
AC_SUBST(LDFLAGS)
AC_SUBST(LDFLAGS_PLUGINS)

dnl See if a custom.h file is present.
dnl we don't use this no more
dnl AC_MSG_CHECKING(for custom.h)
dnl if test -r custom.h; then 
dnl   AC_MSG_RESULT(yes)
dnl else
dnl   AC_DEFINE_UNQUOTED(NO_CUSTOM_H, 1)
dnl   AC_MSG_RESULT(no)
dnl fi

dnl Make the Makefile
AC_CONFIG_FILES([Makefile])
AC_OUTPUT

