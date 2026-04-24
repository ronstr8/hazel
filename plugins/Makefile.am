## Makefile.am — Hazel plugin automake template.

ACLOCAL_AMFLAGS = -I m4

AM_CFLAGS = -I../src

MYSQL_LD    = @MYSQL_LIBS@
MYSQL_RPATH = @MYSQL_RPATH@
MYSQL_INC   = @MYSQL_INC@

AM_CPPFLAGS = $(MYSQL_INC)

EXTRA_DIST = PLUGINS.txt MEMBERS.txt canonicalizeplugins.sh

HOSTCANON = @host_cpu@-@host_os@

if GPGENCRYPT
LTLIB_GPGENCRYPT = gpgencrypt.la
else
LTLIB_GPGENCRYPT =
endif

if MYSQL
LTLIB_MYSQL = mysql.la
else
LTLIB_MYSQL =
endif

if SMIME
LTLIB_SMIME = smime.la
else
LTLIB_SMIME =
endif

if PSPELL
LTLIB_PSPELL = pspellcheck.la
else
LTLIB_PSPELL =
endif

if SMJS
LTLIB_SMJS = X_javascript.la
else
LTLIB_SMJS =
endif

lib_LTLIBRARIES = \
    tag_hazelversion.la \
    testplugin.la \
    pancrypt.la \
    members.la \
    inventory.la \
    C_danscomp.la \
    C_stewmac.la \
    C_shopirish.la \
    C_woe.la \
    C_onehotmama.la \
    C_british.la \
    C_zimmermann.la \
    $(LTLIB_SMIME) \
    $(LTLIB_MYSQL) \
    $(LTLIB_PSPELL) \
    $(LTLIB_SMJS) \
    $(LTLIB_GPGENCRYPT)

gpgencrypt_la_SOURCES = gpgencrypt.c
gpgencrypt_la_LDFLAGS = -module

tag_hazelversion_la_SOURCES = tag_hazelversion.c
tag_hazelversion_la_LDFLAGS = -module

testplugin_la_SOURCES = testplugin.c
testplugin_la_LDFLAGS = -module

C_danscomp_la_SOURCES  = C_danscomp.c
C_danscomp_la_LDFLAGS  = -module

C_zimmermann_la_SOURCES = C_zimmermann.c
C_zimmermann_la_LDFLAGS = -module

C_british_la_SOURCES   = C_british.c
C_british_la_LDFLAGS   = -module

C_stewmac_la_SOURCES   = C_stewmac.c
C_stewmac_la_LDFLAGS   = -module

C_shopirish_la_SOURCES = C_shopirish.c
C_shopirish_la_LDFLAGS = -module

C_woe_la_SOURCES       = C_woe.c
C_woe_la_LDFLAGS       = -module

C_onehotmama_la_SOURCES = C_onehotmama.c
C_onehotmama_la_LDFLAGS = -module

X_javascript_la_SOURCES = X_javascript.c
X_javascript_la_LDFLAGS = -module -lsmjs

pancrypt_la_SOURCES    = pancrypt.c
pancrypt_la_LDFLAGS    = -module

members_la_SOURCES     = members.c
members_la_LDFLAGS     = -module

pspellcheck_la_SOURCES = pspellcheck.c
pspellcheck_la_LDFLAGS = -module -lpspell

inventory_la_SOURCES   = inventory.c
inventory_la_LDFLAGS   = -module

mysql_la_SOURCES       = mysql.c
mysql_la_CFLAGS        = $(MYSQL_INC)
mysql_la_LDFLAGS       = -module $(MYSQL_RPATH) $(MYSQL_LD)

smime_la_SOURCES       = smime.c
smime_la_LDFLAGS       = -module -L/usr/local/ssl/lib -lcrypto -lssl

canonical: all
	./canonicalizeplugins.sh $(HOSTCANON)
