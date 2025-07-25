##libtoolize --ltdl && autoheader && automake && aclocal && autoconf
## Add --copy --force the first time to load requires libtoolize files.
##nlsdir = @NLSDIR@
##AUTOMAKE_OPTIONS = no-dependencies

AUTOMAKE_OPTIONS= no-dependencies foreign

ACLOCAL_AMFLAGS= -I m4

#SUBDIRS= libltdl plugins
SUBDIRS= @PLUGINS_DIR@
if WIN32CC
INCLUDES = -nostdinc -I/usr/i586-mingw32msvc/include/ -I/usr/lib/gcc-lib/i586-mingw32msvc/3.3.1/include/ -I/usr/include
else
INCLUDES = -I/usr/include # $(INCLTDL)
endif

TAR = tar

#CC_OPT= -O3
#CC_WARN= -Wall # -ansi -pedantic
#CC_DEBUG= -g -pg
LD_DEBUG= #-lefence
if WIN32CC
CC_WIN32=-DWIN32
LD_WIN32=-lws2_32
PUBEXT=exe
else
CC_WIN32=
LD_WIN32=
PUBEXT=cgi
endif

if USECRYPT
LD_CRYPT=@CRYPTLIB@
else
LD_CRYPT=
endif

PUBHOST= hazel@ftp.netsville.com:~/ftp/updates/hazel/H4
PUBHOST_HAM= hazel@ftp.netsville.com:~/ftp/updates/HAM
# cpu=@host_cpu@
# host_os= @host_os@
# host_vendor= @host_vendor@
# host_alias= @host_alias@
# host_cpu = @host_cpu@
HOSTCANON=@host_cpu@-@host_os@$(LIBC_HNAME)
PUBNAME= $(PACKAGE)-$(VERSION)-$(HOSTCANON).$(PUBEXT)
PUBNAME_HAM= ham-$(VERSION)-$(HOSTCANON).$(PUBEXT)

PACKAGE=@PACKAGE@
VERSION=@VERSION@

#DISTFILES=config.guess config.sub configure install-sh Makefile.in config.h.in
DISTEXT=tar.gz
DISTNAME=$(PACKAGE)-$(VERSION)
DISTUNCOMPRESS=gunzip

#GZIP= 
CC= @CC@
INSTALL= @INSTALL@
DEFS= @DEFS@

# The SSL directory below should be separate, configured by configure.
CFLAGS= @CFLAGS@ $(CC_DEBUG) $(CC_OPT) $(CC_WARN) $(INCLUDES) $(CC_WIN32)

BUILT_SOURCES = config.h
EXTRA_DIST = hazel.config regex_engine.c CHANGELOG.txt HAM.txt WIN32.txt FLOW.txt BUILDNOTES.txt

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

hazel_cgi_CPPFLAGS = @CPPFLAGS@
hazel_cgi_LDFLAGS = -export-dynamic @LDFLAGS_PLUGINS@
hazel_cgi_LDADD = $(LD_DEBUG) $(LD_WIN32) $(LD_CRYPT) $(top_builddir)/libhazel.la $(top_builddir)/librxspencer.la 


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

ham_cgi_CPPFLAGS = @CPPFLAGS@
ham_cgi_LDFLAGS = -export-dynamic @LDFLAGS_PLUGINS@
ham_cgi_LDADD = $(LD_DEBUG) $(LD_WIN32) $(LD_CRYPT) $(top_builddir)/libhazel.la $(top_builddir)/librxspencer.la

noinst_LTLIBRARIES = libhazel.la librxspencer.la

libhazel_la_SOURCES = \
        text.c text.h \
        variables.c variables.h

librxspencer_la_SOURCES = \
	regex_main.c regex.h regex_guts.h regex_util.c 

# Strip and other stuff.

install: macosx
	cp hazel.cgi ham.cgi /Library/Webserver/CGI-Executables

strip: all
	ls -l *.cgi*
	strip *.cgi*
	ls -l *.cgi*

canonical: strip
	cp hazel.cgi* $(PUBNAME)
	cp ham.cgi* $(PUBNAME_HAM)

publish: canonical
	scp $(PUBNAME) $(PUBHOST)/$(PUBNAME)
	scp $(PUBNAME_HAM) $(PUBHOST_HAM)/$(PUBNAME_HAM)

publishall: canonical freebsd4 irix solaris-sparc linux macosx
#	cp $(PUBNAME) ../binaries
	scp ../binaries/$(DISTNAME)* $(PUBHOST)

BUILDHOST_LINUXSTD=quinn@devel
BUILDPATH_LINUXSTD=src/hazel
BUILDARGS_LINUXSTD=

BUILDHOST_FREEBSD=quinn@jupiter
BUILDPATH_FREEBSD=work/hazel
BUILDARGS_FREEBSD=

BUILDHOST_FREEBSD3=quinn@univac
BUILDPATH_FREEBSD3=work/hazel
BUILDARGS_FREEBSD3=


BUILDHOST_IRIX=quinn@adam
BUILDPATH_IRIX=work/hazel
BUILDARGS_IRIX=--disable-static

BUILDHOST_SCO=quinn@dnl-america.com
BUILDPATH_SCO=work/hazel
BUILDARGS_SCO=

BUILDHOST_WIN32=quinn@216.42.80.187
BUILDPATH_WIN32=work/hazel
BUILDARGS_WIN32=

#BUILDHOST_MACOSX=quinn@bluemold
#BUILDPATH_MACOSX=work/hazel
#BUILDARGS_MACOSX=

BUILDHOST_MACOSX=vv@xanadu
BUILDPATH_MACOSX=work/hazel
BUILDARGS_MACOSX=--disable-plugins

BUILDHOST_SOLARIS_SPARC=quinn@cs.netsville.com
BUILDPATH_SOLARIS_SPARC=work/hazel
BUILDARGS_SOLARIS_SPARC=

linux: dist
	scp $(DISTNAME).$(DISTEXT) $(BUILDHOST_LINUXSTD):$(BUILDPATH_LINUXSTD)
	ssh $(BUILDHOST_LINUXSTD) "cd $(BUILDPATH_LINUXSTD) ; rm -f $(DISTNAME).tar ; $(DISTUNCOMPRESS) $(DISTNAME).$(DISTEXT) ; tar xvf $(DISTNAME).tar ; cd $(DISTNAME) ; touch * ; ./configure $(BUILDARGS_LINUXSTD); make clean ; make canonical"
	scp '$(BUILDHOST_LINUXSTD):$(BUILDPATH_LINUXSTD)/$(DISTNAME)/*$(VERSION)*.cgi' ../binaries

freebsd: dist
	scp $(DISTNAME).$(DISTEXT) $(BUILDHOST_FREEBSD):$(BUILDPATH_FREEBSD)
	ssh $(BUILDHOST_FREEBSD) "cd $(BUILDPATH_FREEBSD) ; rm -f $(DISTNAME).tar ; $(DISTUNCOMPRESS) $(DISTNAME).$(DISTEXT) ; tar xvf $(DISTNAME).tar ; cd $(DISTNAME) ; ./configure $(BUILDARGS_FREEBSD); make clean ; make canonical"
	scp '$(BUILDHOST_FREEBSD):$(BUILDPATH_FREEBSD)/$(DISTNAME)/*$(VERSION)*.cgi' ../binaries

freebsd3: dist
	scp $(DISTNAME).$(DISTEXT) $(BUILDHOST_FREEBSD3):$(BUILDPATH_FREEBSD3)
	ssh $(BUILDHOST_FREEBSD3) "cd $(BUILDPATH_FREEBSD3) ; rm -rf $(DISTNAME).tar $(DISTNAME); $(DISTUNCOMPRESS) $(DISTNAME).$(DISTEXT) ; tar xvf $(DISTNAME).tar ; cd $(DISTNAME) ; ./configure $(BUILDARGS_FREEBSD3); make clean ; make canonical"
	scp '$(BUILDHOST_FREEBSD3):$(BUILDPATH_FREEBSD3)/$(DISTNAME)/*$(VERSION)*.cgi' ../binaries

BUILDHOST_FREEBSD4=quinn@io
BUILDPATH_FREEBSD4=work/hazel
BUILDARGS_FREEBSD4=

io: freebsd4
univac: freebsd3

freebsd4: dist
	scp $(DISTNAME).$(DISTEXT) $(BUILDHOST_FREEBSD4):$(BUILDPATH_FREEBSD4)
	ssh $(BUILDHOST_FREEBSD4) "cd $(BUILDPATH_FREEBSD4) ; false && rm -rf $(DISTNAME).tar $(DISTNAME); $(DISTUNCOMPRESS) $(DISTNAME).$(DISTEXT) ; tar xvf $(DISTNAME).tar ; cd $(DISTNAME) ; ./configure $(BUILDARGS_FREEBSD4); make clean ; make canonical"
	scp '$(BUILDHOST_FREEBSD4):$(BUILDPATH_FREEBSD4)/$(DISTNAME)/*$(VERSION)*.cgi' ../binaries

BUILDHOST_FREEBSD43=quinn@annie
BUILDPATH_FREEBSD43=src/hazel/
BUILDARGS_FREEBSD43= --enable-mysql --with-mysql-inc=/usr/local/include/mysql/ --with-mysql-libs=/usr/local/lib/mysql/  --with-mysql-rpath=/usr/local/lib/mysql/

rory: freebsd43

freebsd43: dist
	scp -1 $(DISTNAME).$(DISTEXT) $(BUILDHOST_FREEBSD43):$(BUILDPATH_FREEBSD43)
	ssh -1 $(BUILDHOST_FREEBSD43) "cd $(BUILDPATH_FREEBSD43) ; false && rm -rf $(DISTNAME).tar $(DISTNAME); $(DISTUNCOMPRESS) $(DISTNAME).$(DISTEXT) ; tar xvf $(DISTNAME).tar ; cd $(DISTNAME) ; ./configure $(BUILDARGS_FREEBSD43); make clean ; make canonical"
	scp -1 '$(BUILDHOST_FREEBSD43):$(BUILDPATH_FREEBSD43)/$(DISTNAME)/*$(VERSION)*.cgi' ../binaries
#	ssh -1 $(BUILDHOST_FREEBSD43) "rm -rf $(BUILDPATH_FREEBSD43)/hazel*"


irix: dist
	scp $(DISTNAME).$(DISTEXT) $(BUILDHOST_IRIX):$(BUILDPATH_IRIX)
	ssh $(BUILDHOST_IRIX) "cd $(BUILDPATH_IRIX) ; rm -f $(DISTNAME).tar ; $(DISTUNCOMPRESS) $(DISTNAME).$(DISTEXT) ; tar xvf $(DISTNAME).tar ; cd $(DISTNAME) ; ./configure $(BUILDARGS_IRIX); make clean ; make canonical"
	scp '$(BUILDHOST_IRIX):$(BUILDPATH_IRIX)/$(DISTNAME)/*$(VERSION)*.cgi' ../binaries

sco: dist
	ssh $(BUILDHOST_SCO) "mkdir $(BUILDPATH_SCO) ; chmod 700 $(BUILDPATH_SCO)"
	scp $(DISTNAME).$(DISTEXT) $(BUILDHOST_SCO):$(BUILDPATH_SCO)
	ssh $(BUILDHOST_SCO) "cd $(BUILDPATH_SCO) ; rm -f $(DISTNAME).tar ; $(DISTUNCOMPRESS) $(DISTNAME).$(DISTEXT) ; tar xvf $(DISTNAME).tar ; rm $(DISTNAME).tar ; cd $(DISTNAME) ; ./configure $(BUILDARGS_SCO); make clean ; make canonical"
	scp '$(BUILDHOST_SCO):$(BUILDPATH_SCO)/$(DISTNAME)/*$(VERSION)*.cgi' ../binaries
	ssh $(BUILDHOST_SCO) "rm -rf $(BUILDPATH_SCO)"

solaris-sparc: dist
	scp $(DISTNAME).$(DISTEXT) $(BUILDHOST_SOLARIS_SPARC):$(BUILDPATH_SOLARIS_SPARC)
	ssh $(BUILDHOST_SOLARIS_SPARC) "cd $(BUILDPATH_SOLARIS_SPARC) ; $(DISTUNCOMPRESS) $(DISTNAME).$(DISTEXT) ; tar xvf $(DISTNAME).tar ; cd $(DISTNAME) ; touch * ; ./configure $(BUILDARGS_SOLARIS_SPARC); make clean ; make canonical"
	scp '$(BUILDHOST_SOLARIS_SPARC):$(BUILDPATH_SOLARIS_SPARC)/$(DISTNAME)/*$(VERSION)*.cgi' ../binaries

win32: dist
	scp $(DISTNAME).$(DISTEXT) $(BUILDHOST_WIN32):$(BUILDPATH_WIN32)
	ssh $(BUILDHOST_WIN32) "cd $(BUILDPATH_WIN32) ; rm -f $(DISTNAME).tar ; $(DISTUNCOMPRESS) $(DISTNAME).$(DISTEXT) ; tar xvf $(DISTNAME).tar ; cd $(DISTNAME) ; ./configure $(BUILDARGS_WIN32); make clean ; make canonical"
	scp '$(BUILDHOST_WIN32):$(BUILDPATH_WIN32)/$(DISTNAME)/*$(VERSION)*.cgi' ../binaries

macosx: dist
	scp $(DISTNAME).$(DISTEXT) $(BUILDHOST_MACOSX):$(BUILDPATH_MACOSX)
	ssh $(BUILDHOST_MACOSX) "cd $(BUILDPATH_MACOSX) ; rm -f $(DISTNAME).tar ; $(DISTUNCOMPRESS) $(DISTNAME).$(DISTEXT) ; tar xvf $(DISTNAME).tar ; cd $(DISTNAME) ; ./configure $(BUILDARGS_MACOSX); make clean ; make canonical"
	scp '$(BUILDHOST_MACOSX):$(BUILDPATH_MACOSX)/$(DISTNAME)/*$(VERSION)*.cgi' ../binaries
	ssh $(BUILDHOST_MACOSX) "rm -rf $(BUILDPATH_MACOSX)/hazel*"

BUILDHOST_NETBSD=hazel@jupiter.ieaccess.com
BUILDPATH_NETBSD=src/hazel/
BUILDARGS_NETBSD=

netbsd: dist
	scp $(DISTNAME).$(DISTEXT) $(BUILDHOST_NETBSD):$(BUILDPATH_NETBSD)
	ssh $(BUILDHOST_NETBSD) "cd $(BUILDPATH_NETBSD) ; rm -f $(DISTNAME).tar ; $(DISTUNCOMPRESS) $(DISTNAME).$(DISTEXT) ; tar xvf $(DISTNAME).tar ; cd $(DISTNAME) ; ./configure $(BUILDARGS_NETBSD); make clean ; make canonical"
	scp '$(BUILDHOST_NETBSD):$(BUILDPATH_NETBSD)/$(DISTNAME)/*$(VERSION)*.cgi' ../binaries
	ssh $(BUILDHOST_NETBSD) "rm -rf $(BUILDPATH_NETBSD)/hazel*"

BUILDHOST_FREEBSD5=quinn@wireless1.netsville.com
BUILDPATH_FREEBSD5=src/hazel/
BUILDARGS_FREEBSD5=

freebsd5: dist
	scp $(DISTNAME).$(DISTEXT) $(BUILDHOST_FREEBSD5):$(BUILDPATH_FREEBSD5)
	ssh $(BUILDHOST_FREEBSD5) "cd $(BUILDPATH_FREEBSD5) ; rm -f $(DISTNAME).tar ; $(DISTUNCOMPRESS) $(DISTNAME).$(DISTEXT) ; tar xvf $(DISTNAME).tar ; cd $(DISTNAME) ; ./configure $(BUILDARGS_FREEBSD5); make clean ; make canonical"
	scp '$(BUILDHOST_FREEBSD5):$(BUILDPATH_FREEBSD5)/$(DISTNAME)/*$(VERSION)*.cgi' ../binaries


BUILDHOST_FREEBSD52=quinn@69.55.65.133
BUILDPATH_FREEBSD52=src/hazel/
BUILDARGS_FREEBSD52=

ra: freebsd52

freebsd52: dist
	scp $(DISTNAME).$(DISTEXT) $(BUILDHOST_FREEBSD52):$(BUILDPATH_FREEBSD52)
	ssh $(BUILDHOST_FREEBSD52) "cd $(BUILDPATH_FREEBSD52) ; rm -f $(DISTNAME).tar ; $(DISTUNCOMPRESS) $(DISTNAME).$(DISTEXT) ; tar xvf $(DISTNAME).tar ; cd $(DISTNAME) ; ./configure $(BUILDARGS_FREEBSD52); make clean ; make canonical"
	scp '$(BUILDHOST_FREEBSD52):$(BUILDPATH_FREEBSD52)/$(DISTNAME)/*$(VERSION)*.cgi' ../binaries



BUILDHOST_FREEBSD48=quinn@sandi
BUILDPATH_FREEBSD48=src/hazel/
BUILDARGS_FREEBSD48= --enable-mysql --with-mysql-inc=/usr/local/include/mysql/ --with-mysql-libs=/usr/local/lib/mysql/  --with-mysql-rpath=/usr/local/lib/mysql/

sandi: freebsd48
woe: freebsd48

freebsd48: dist
	scp $(DISTNAME).$(DISTEXT) $(BUILDHOST_FREEBSD48):$(BUILDPATH_FREEBSD48)
	ssh $(BUILDHOST_FREEBSD48) "cd $(BUILDPATH_FREEBSD48) ; rm -f $(DISTNAME).tar ; $(DISTUNCOMPRESS) $(DISTNAME).$(DISTEXT) ; tar xvf $(DISTNAME).tar ; cd $(DISTNAME) ; ./configure $(BUILDARGS_FREEBSD48); make clean ; make canonical"
	scp '$(BUILDHOST_FREEBSD48):$(BUILDPATH_FREEBSD48)/$(DISTNAME)/*$(VERSION)*.cgi' ../binaries


BUILDHOST_FREEBSD49=quinn@signals
BUILDPATH_FREEBSD49=src/hazel/
BUILDARGS_FREEBSD49= --enable-mysql --with-mysql-inc=/usr/local/include/mysql/ --with-mysql-libs=/usr/local/lib/mysql/  --with-mysql-rpath=/usr/local/lib/mysql/

signals: freebsd49

freebsd49: dist
	scp $(DISTNAME).$(DISTEXT) $(BUILDHOST_FREEBSD49):$(BUILDPATH_FREEBSD49)
	ssh $(BUILDHOST_FREEBSD49) "cd $(BUILDPATH_FREEBSD49) ; rm -f $(DISTNAME).tar ; $(DISTUNCOMPRESS) $(DISTNAME).$(DISTEXT) ; tar xvf $(DISTNAME).tar ; cd $(DISTNAME) ; ./configure $(BUILDARGS_FREEBSD49); make clean ; make canonical"
	scp '$(BUILDHOST_FREEBSD49):$(BUILDPATH_FREEBSD49)/$(DISTNAME)/*$(VERSION)*.cgi' ../binaries

BUILDHOST_SHOPIRISH=quinn@shopirish.com
BUILDPATH_SHOPIRISH=src/hazel/
BUILDARGS_SHOPIRISH=
#BUILDARGS_SHOPIRISH= --enable-mysql --with-mysql-inc=/usr/local/include/mysql/ --with-mysql-libs=/usr/local/lib/mysql/  --with-mysql-rpath=/usr/local/lib/mysql/


shopirish: dist
	scp $(DISTNAME).$(DISTEXT) $(BUILDHOST_SHOPIRISH):$(BUILDPATH_SHOPIRISH)
	ssh $(BUILDHOST_SHOPIRISH) "cd $(BUILDPATH_SHOPIRISH) ; rm -f $(DISTNAME).tar ; $(DISTUNCOMPRESS) $(DISTNAME).$(DISTEXT) ; tar xvf $(DISTNAME).tar ; cd $(DISTNAME) ; ./configure $(BUILDARGS_SHOPIRISH); make clean ; make canonical"
	scp '$(BUILDHOST_SHOPIRISH):$(BUILDPATH_SHOPIRISH)/$(DISTNAME)/*$(VERSION)*.cgi' ../binaries

BUILDHOST_WOENEW=quinn@rori.netsville.com
BUILDPATH_WOENEW=src/hazel/
BUILDARGS_WOENEW=--enable-mysql --with-mysql-inc=/usr/local/include/mysql/ --with-mysql-libs=/usr/local/lib/mysql/  --with-mysql-rpath=/usr/local/lib/mysql/


woenew: dist
	scp $(DISTNAME).$(DISTEXT) $(BUILDHOST_WOENEW):$(BUILDPATH_WOENEW)
	ssh $(BUILDHOST_WOENEW) "cd $(BUILDPATH_WOENEW) ; rm -f $(DISTNAME).tar ; $(DISTUNCOMPRESS) $(DISTNAME).$(DISTEXT) ; tar xvf $(DISTNAME).tar ; cd $(DISTNAME) ; ./configure $(BUILDARGS_WOENEW); make clean ; make canonical"
	scp '$(BUILDHOST_WOENEW):$(BUILDPATH_WOENEW)/$(DISTNAME)/*$(VERSION)*.cgi' ../binaries


