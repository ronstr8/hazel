ACLOCAL_AMFLAGS = -I m4

if HAVE_PLUGINS
SUBDIRS = plugins
endif

if WIN32CC
AM_CPPFLAGS = \
    -nostdinc \
    -I/usr/i586-mingw32msvc/include/ \
    -I/usr/lib/gcc-lib/i586-mingw32msvc/3.3.1/include/ \
    -I/usr/include
else
AM_CPPFLAGS =
endif

if USECRYPT
LD_CRYPT = @CRYPTLIB@
else
LD_CRYPT =
endif

EXTRA_DIST = \
    hazel.config \
    regex_engine.c \
    CHANGELOG.txt \
    HAM.txt \
    WIN32.txt \
    FLOW.txt \
    BUILDNOTES.txt

noinst_PROGRAMS = hazel.cgi ham.cgi

hazel_cgi_SOURCES = \
    hazel.c \
    hinit.c defines.h version.h \
    os.c os.h \
    cgi.c cgi.h \
    client.c client.h \
    store.c store.h \
    hzml.c hzml.h \
    products.c products.h \
    rules.c rules.h \
    search.c search.h \
    softgoods.c softgoods.h \
    state.c state.h \
    digest.c digest.h \
    http.c http.h

hazel_cgi_LDFLAGS = -export-dynamic @LDFLAGS_PLUGINS@
hazel_cgi_LDADD   = $(LD_CRYPT) \
    $(top_builddir)/libhazel.la \
    $(top_builddir)/librxspencer.la


ham_cgi_SOURCES = \
    ham.c ham.h hazel.config.h \
    ham_auth.c ham_auth.h \
    ham_countries.c ham_countries.h \
    ham_credit_types.c ham_credit_types.h \
    ham_hzml.c ham_hzml.h \
    ham_install.c ham_install.h \
    ham_options.c ham_options.h \
    ham_orders.c ham_orders.h \
    ham_payment_methods.c ham_payment_methods.h \
    ham_products.c ham_products.h \
    ham_sys.c ham_sys.h \
    ham_templates.c ham_templates.h \
    ham_rules.c ham_rules.h \
    ham_shipping_methods.c ham_shipping_methods.h \
    ham_states.c ham_states.h \
    ham_web.c ham_web.h \
    hinit.c defines.h version.h \
    os.c os.h \
    cgi.c cgi.h \
    client.c client.h \
    store.c store.h \
    hzml.c hzml.h \
    products.c products.h \
    rules.c rules.h \
    search.c search.h \
    softgoods.c softgoods.h \
    state.c state.h \
    digest.c digest.h \
    http.c http.h \
    csvparser.c csvparser.h

ham_cgi_LDFLAGS = -export-dynamic @LDFLAGS_PLUGINS@
ham_cgi_LDADD   = $(LD_CRYPT) \
    $(top_builddir)/libhazel.la \
    $(top_builddir)/librxspencer.la


noinst_LTLIBRARIES = libhazel.la librxspencer.la

libhazel_la_SOURCES = \
    text.c text.h \
    variables.c variables.h

librxspencer_la_SOURCES = \
    regex_main.c regex.h regex_guts.h regex_util.c

strip: all
	ls -l *.cgi*
	strip *.cgi*
	ls -l *.cgi*
