AC_PREREQ([2.71])
AC_INIT([hazel_plugins],[1.0])

AC_CONFIG_SRCDIR([testplugin.c])
AC_CONFIG_HEADERS([config.h])
AC_CONFIG_AUX_DIR([..])
AC_CONFIG_MACRO_DIRS([m4])

AM_INIT_AUTOMAKE([foreign])

AC_PROG_CC

LT_INIT([dlopen])

AC_CANONICAL_HOST

AC_SYS_LARGEFILE
AC_TYPE_OFF_T

AC_CHECK_HEADERS([locale.h])
AC_CHECK_HEADER([gpgme.h],
    [AC_CHECK_LIB([gpgme], [gpgme_check_version],
        [have_gpgme=yes], [have_gpgme=no])],
    [have_gpgme=no])
AC_CHECK_FUNCS([setlocale])

AC_MSG_CHECKING([whether GPGENCRYPT plugin can be built])
AS_IF([test "x$have_gpgme" = xyes],
    [AC_MSG_RESULT([yes])],
    [AC_MSG_RESULT([no])])
AM_CONDITIONAL([GPGENCRYPT], [test "x$have_gpgme" = xyes])

AC_ARG_ENABLE([smime],
    [AS_HELP_STRING([--enable-smime], [enable S/MIME support])],
    [smime=$enableval],
    [smime=no])
AS_IF([test "x$smime" = xyes],
    [AC_DEFINE([ENABLE_SMIME], [1], [Set true for S/MIME support.])])
AM_CONDITIONAL([SMIME], [test "x$smime" = xyes])

AC_ARG_ENABLE([smjs],
    [AS_HELP_STRING([--enable-smjs], [enable Spidermonkey Javascript support])],
    [smjs=$enableval],
    [smjs=no])
AS_IF([test "x$smjs" = xyes],
    [AC_DEFINE([ENABLE_SMJS], [1], [Set true for Spidermonkey Javascript support.])])
AM_CONDITIONAL([SMJS], [test "x$smjs" = xyes])

AC_ARG_ENABLE([pspell],
    [AS_HELP_STRING([--enable-pspell], [enable pspell support])],
    [pspell=$enableval],
    [pspell=no])
AS_IF([test "x$pspell" = xyes],
    [AC_DEFINE([ENABLE_PSPELL], [1], [Set true for PSpell support.])])
AM_CONDITIONAL([PSPELL], [test "x$pspell" = xyes])

AC_ARG_ENABLE([mysql],
    [AS_HELP_STRING([--enable-mysql], [enable MySQL support])],
    [mysql=$enableval],
    [mysql=no])
AS_IF([test "x$mysql" = xyes],
    [AC_DEFINE([ENABLE_MYSQL], [1], [Set true for MySQL support.])])
AM_CONDITIONAL([MYSQL], [test "x$mysql" = xyes])

AC_ARG_WITH([mysql-libs],
    [AS_HELP_STRING([--with-mysql-libs=DIR], [MySQL library directory])],
    [MYSQL_LIBS="-L${withval} -lmysqlclient -lz -lm"],
    [MYSQL_LIBS="-lmysqlclient -lz -lm"])
AC_SUBST([MYSQL_LIBS])

AC_ARG_WITH([mysql-rpath],
    [AS_HELP_STRING([--with-mysql-rpath=DIR], [MySQL rpath for installed binaries])],
    [MYSQL_RPATH="-rpath ${withval}"],
    [MYSQL_RPATH=""])
AC_SUBST([MYSQL_RPATH])

AC_ARG_WITH([mysql-inc],
    [AS_HELP_STRING([--with-mysql-inc=DIR], [MySQL header directory])],
    [MYSQL_INC="-I${withval}"],
    [MYSQL_INC=""])
AC_SUBST([MYSQL_INC])

AC_CONFIG_FILES([Makefile])
AC_OUTPUT
