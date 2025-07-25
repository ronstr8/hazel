## Makefile.am
##	Hazel plugin automake template.
## --
## quinn@netsville.com

ACLOCAL_AMFLAGS = -I m4 --install

AC_CONFIG_AUX_DIR=..
AUTOMAKE_OPTIONS= no-dependencies foreign

CFLAGS= @CFLAGS@ -I.. -Wall
LIBS= @LIBS@ -L. -L..

BUILT_SOURCES = config.h
EXTRA_DIST = PLUGINS.txt MEMBERS.txt canonicalizeplugins.sh

HOSTCANON=@host_cpu@-@host_os@$(LIBC_HNAME)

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

MYSQL_LD    = -L. -L.. -L/usr/local/lib/mysql @MYSQL_LIBS@
MYSQL_RPATH = @MYSQL_RPATH@
MYSQL_INC   = -I/usr/local/include @MYSQL_INC@
INCLUDES    = -I/usr/local/include @MYSQL_INC@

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

lib_LTLIBRARIES = tag_hazelversion.la testplugin.la pancrypt.la members.la inventory.la C_danscomp.la C_stewmac.la C_shopirish.la C_woe.la C_onehotmama.la C_british.la C_zimmermann.la $(LTLIB_SMIME) $(LTLIB_MYSQL) $(LTLIB_PSPELL) $(LTLIB_SMJS) $(LTLIB_GPGENCRYPT)

# gpgencrypt plugin.

gpgencrypt_la_AM_CPPFLAGS = $(GPGME_CFLAGS)
gpgencrypt_la_LIBADD = $(GPGME_LIBS)
gpgencrypt_la_SOURCES = \
	gpgencrypt.c
gpgencrypt_la_LDFLAGS = -module

# Tag_hazelversion plugin.

tag_hazelversion_la_SOURCES = \
	tag_hazelversion.c
tag_hazelversion_la_LDFLAGS = -module

# Testplugin plugin.

testplugin_la_SOURCES = \
	testplugin.c
testplugin_la_LDFLAGS = -module

# C_danscomp custom client plugin
C_danscomp_la_SOURCES= C_danscomp.c
C_danscomp_la_LDFLAGS = -module

# Phil Zimmermann custom client plugin
C_zimmermann_la_SOURCES= C_zimmermann.c
C_zimmermann_la_LDFLAGS = -module

# C_british custom client plugin
C_british_la_SOURCES= C_british.c
C_british_la_LDFLAGS = -module

# C_stewmac custom client plugin
C_stewmac_la_SOURCES = C_stewmac.c
C_stewmac_la_LDFLAGS = -module

# C_shopirish custom client plugin
C_shopirish_la_SOURCES = C_shopirish.c
C_shopirish_la_LDFLAGS = -module

# C_woe custom client plugin
C_woe_la_SOURCES = C_woe.c
C_woe_la_LDFLAGS = -module

# C_onehotmama custom client plugin
C_onehotmama_la_SOURCES = C_onehotmama.c
C_onehotmama_la_LDFLAGS = -module

# Spidermonkey Javascript plugin

X_javascript_la_SOURCES = \
	X_javascript.c
X_javascript_la_LDFLAGS = -module -lsmjs

# Pancrypt plugin.

pancrypt_la_SOURCES = \
	pancrypt.c
pancrypt_la_LDFLAGS = -module

# Members plugin.

members_la_SOURCES = \
	members.c
members_la_LDFLAGS = -module

# pspell spellcheck plugin.

pspellcheck_la_SOURCES = \
	pspellcheck.c
pspellcheck_la_LDFLAGS = -module -lpspell

# Real-time inventory plugin.

inventory_la_SOURCES = \
	inventory.c
inventory_la_LDFLAGS = -module

# MySQL database plugin.

mysql_la_SOURCES = \
	mysql.c
mysql_la_CFLAGS = $(MYSQL_INC)
mysql_la_LDFLAGS = -module $(MYSQL_RPATH) $(MYSQL_LD)

# MySQL real-time inventory plugin.  (Folded into MySQL plugin.)

# S/MIME plugin.

smime_la_SOURCES = \
	smime.c
smime_la_LDFLAGS = -module -L/usr/local/ssl/lib -lcrypto -lssl


canonical: all
	./canonicalizeplugins.sh $(HOSTCANON)

