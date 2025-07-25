dnl configure.in
dnl	Template for autoconf configure script.
dnl     Process this file with autoconf to produce a configure script.
dnl --
dnl quinn@netsville.com

AC_INIT

dnl autoconf errored out for these checks.  maybe not used anymore?  (meb 20070908)
ifdef([m4_pattern_allow], [m4_pattern_allow([AC_LIBTOOL_DLOPEN])])
ifdef([m4_pattern_allow], [m4_pattern_allow([AC_PROG_LIBTOOL])])

# for gpgme plugin
ifdef([m4_pattern_allow], [m4_pattern_allow([AM_PATH_GPGME])])
ifdef([m4_pattern_allow], [m4_pattern_allow([AM_PATH_GPG_ERROR])])

AC_CONFIG_SRCDIR([testplugin.c])

dnl shared_ext=".so"  ## failed attempt to fix, reran libtoolize instead
dnl Automake support.
AC_LIBTOOL_TAGS([])
AC_PROG_LIBTOOL
AM_INIT_AUTOMAKE(hazel_plugins, 1.0)

dnl Checks for header files.
dnl AC_HEADER_STDC

dnl Checks for typedefs, structures, and compiler characteristics.
dnl AC_C_CONST
dnl AC_TYPE_SIZE_T

dnl Put all defines into an config.h.
AM_CONFIG_HEADER(config.h)

dnl Package name and version.
PACKAGE=hazel_plugins
AC_SUBST(PACKAGE)

# Checks for Largefile Support - for gpgme plugin (meb 20070912)
AC_SYS_LARGEFILE
# AC_FUNC_FSEEK0
AC_TYPE_OFF_T

# Checks for GPGME
# Checks for libraries.
AC_CHECK_HEADERS([locale.h gpgme.h], [], break)
AC_CHECK_FUNCS([setlocale])
AC_CHECK_LIB([gpgme], [gpgme_check_version])

#AM_PATH_GPGME("1.0.2",have_gpgme=yes,have_gpgme=no)
#AM_PATH_GPG_ERROR("1.0",have_gpg_error=yes,have_gpg_error=no)

dnl Enable GPGENCRYPT plugin if we have gpgme and gpg_error
AC_MSG_CHECKING(if we can compile the GPGENCRYPT plugin)
if test "x$have_gpgme" = "xyes" -a "x$have_gpg_error" = "xyes"; then
  AC_MSG_RESULT(yes)
else
  AC_MSG_RESULT(no)
fi
AM_CONDITIONAL(GPGENCRYPT, test x$have_gpgme = xyes -a x$have_gpg_error = xyes)

dnl Enable SMIME plugin support.
dnl This should check for location of SSL libs.
AC_MSG_CHECKING(for S/MIME support)
AC_ARG_ENABLE(smime,
  [  --enable-smime           enable S/MIME support],
  smime=true,
  smime=false)
if test "x$smime" = "xtrue"; then 
  AC_DEFINE_UNQUOTED(ENABLE_SMIME, 1, [Set true for S/MIME support.])
  AC_MSG_RESULT(yes)
else
  AC_MSG_RESULT(no)
fi
AC_SUBST(smime)
AM_CONDITIONAL(SMIME, test x$smime = xtrue)

dnl Enable Javascript plugin support.
AC_MSG_CHECKING(for Spidermonkey Javascript support)
AC_ARG_ENABLE(smjs,
  [  --enable-smjs            enable Spidermonkey Javascript support],
  smjs=true,
  smjs=false)
if test "x$smjs" = "xtrue"; then 
  AC_DEFINE_UNQUOTED(ENABLE_SMJS, 1, [Set true for Spidermonkey Javascript support.])
  AC_MSG_RESULT(yes)
else
  AC_MSG_RESULT(no)
fi
AC_SUBST(smjs)
AM_CONDITIONAL(SMJS, test x$smjs = xtrue)

dnl Enable pspell spell-checker plugin support.
AC_MSG_CHECKING(for PSPELL support)
AC_ARG_ENABLE(pspell,
  [  --enable-pspell          enable PSPELL support],
  pspell=true,
  pspell=false)
if test "x$pspell" = "xtrue"; then 
  AC_DEFINE_UNQUOTED(ENABLE_PSPELL, 1, [Set true for PSpell support.])
  AC_MSG_RESULT(yes)
else
  AC_MSG_RESULT(no)
fi
AC_SUBST(pspell)
AM_CONDITIONAL(PSPELL, test x$pspell = xtrue)

dnl Enable MySQL support.
dnl This should check for location of libs...
AC_MSG_CHECKING(for MySQL support)
AC_ARG_ENABLE(mysql,
  [  --enable-mysql           enable MySQL support],
  mysql=true,
  mysql=false)
if test "x$mysql" = "xtrue"; then 
  AC_DEFINE_UNQUOTED(ENABLE_MYSQL, 1, [Set true for MySQL support.])
  AC_MSG_RESULT(yes)
else
  AC_MSG_RESULT(no)
fi
AC_SUBST(mysql)
AM_CONDITIONAL(MYSQL, test x$mysql = xtrue)

dnl Where are the MySQL shared libs?
AC_MSG_CHECKING(for MySQL shared libraries)
AC_ARG_WITH(mysql-libs,
[  --with-mysql-libs=[LIB_PREFIX] MySQL local library path.],
[ with_mysql_libs=$withval],
[ with_mysql_libs=no ]
)
case "$with_mysql_libs" in
no)
  AC_MSG_RESULT(defaults)
  MYSQL_LIBS="-lmysqlclient -lz -lm"
  ;;
*)
  AC_MSG_RESULT($with_mysql_libs)
  MYSQL_LIBS="-L${with_mysql_libs} -lmysqlclient -lz -lm"
  ;;
esac
AC_SUBST(MYSQL_LIBS)

dnl Do we need an rpath for a MySQL build intended for a remote system?
AC_MSG_CHECKING(for MySQL remote library path)
AC_ARG_WITH(mysql-rpath,
[  --with-mysql-rpath=[LIB_PREFIX] MySQL remote library path.],
[ with_mysql_rpath=$withval],
[ with_mysql_rpath=no ]
)
case "$with_mysql_rpath" in
no)
  AC_MSG_RESULT(defaults)
  MYSQL_RPATH=""
  ;;
*)
  AC_MSG_RESULT($with_mysql_rpath)
  MYSQL_RPATH="-rpath ${with_mysql_rpath}"
  ;;
esac
AC_SUBST(MYSQL_RPATH)

dnl Where are the MySQL header files?
AC_MSG_CHECKING(for MySQL headers)
AC_ARG_WITH(mysql-inc,
[  --with-mysql-inc=[LIB_PREFIX] MySQL header files.],
[ with_mysql_inc=$withval],
[ with_mysql_inc=no ]
)
case "$with_mysql_inc" in
no)
  AC_MSG_RESULT(defaults)
  MYSQL_INC=""
  ;;
*)
  AC_MSG_RESULT($with_mysql_inc)
  MYSQL_INC="-I${with_mysql_inc}"
  ;;
esac
AC_SUBST(MYSQL_INC)

dnl Make the Makefile
AC_CONFIG_FILES([Makefile])
AC_OUTPUT
