

/********************************************************************/
/***** Common Includes **********************************************/
/********************************************************************/

#include "os.h"
#include "hzml.h"

/********************************************************************/
/***** Common Definitions *******************************************/
/********************************************************************/

extern void Hazel_deinitialize(void);

#ifndef DISABLE_PLUGINS

#ifndef WIN32
#include <dlfcn.h>
#endif

#ifndef RTLD_LAZY
#define RTLD_LAZY 0x00001
#endif

#define Hazel_dlhandle     void *
#define Hazel_dlinit()
#define Hazel_dlexit()

#ifdef WIN32
#define Hazel_dlsym(a,b)   GetProcAddress((a), (b))
#define Hazel_dlopen(a)    LoadLibrary((a))
#define Hazel_dlclose(a)   FreeLibrary((a))
#define Hazel_dlerror()    Hazel_Win32Strerror()
#else
#define Hazel_dlsym(a,b)   dlsym((a), (b))
#define Hazel_dlopen(a)    dlopen((a), RTLD_LAZY)
#define Hazel_dlclose(a)   dlclose((a))
#define Hazel_dlerror()    dlerror()
#endif

#endif

/* #define HAZEL_USE_hChildStdoutRdDup */

/********************************************************************/
/***** Platform-Specific Definitions ********************************/
/********************************************************************/

#ifdef HAZEL_HOST_WIN32
#endif

#ifdef HAZEL_HOST_LINUX
#endif

#ifdef HAZEL_HOST_SCO
#endif

#ifdef HAZEL_HOST_FREEBSD
#endif

#ifdef HAZEL_HOST_IRIX
#endif

/********************************************************************/
/***** WIN32 Definitions ********************************************/
/********************************************************************/

#ifdef WIN32


void Hazel_Win32Debug(void);
const char *Hazel_Win32Strerror(void);

/** Still haven't got this working; should try with CygWin. **/
#define WIN32_PIPES    1

/** Might as well use CygWin for this... **/
#undef  WIN32_PLUGINS

int   my_run_command_win32(const char *cmdline, Text *input,
			   Text *output, bool_t comment_wrap);

/* Micah's Date functions */

char *GetDate(void);

/* Micah's SMTP functions */

int   CloseWinsock(void);
int   OpenSMTPSocket(void);
int   GetSMTPLine(void);
int   PutSMTPLine(char *, unsigned int);
char *GetMYHOST(void);
void  QuitSMTP(void);
int   HazelMailer(char *, char *, char *, char *, char *);

BOOL  win32LastMod(const char *fn, LPFILETIME ft);
BOOL  create_child_process(char *cmdline);

/* Micah's Win32 defines and globals for SendMail */

#define NO_FLAGS_SET      0	/* Used with recv()/send()  */
#define MY_BUFF_LENGTH 1024	/* for temporary strings    */
#define MAILPORT         25	/* My hardcoded port number */

SOCKET      sock;			 /* Almighty socket */
SOCKADDR_IN inetaddr;		         /* Internet socket address */
PHOSTENT    phe;			 /* Pointer to a host structure */
char        szBuff[MY_BUFF_LENGTH+1];	 /* Buffer that holds network i/o */
char        szBuff2[MY_BUFF_LENGTH+1];   /* Another I/O Buffer */
char        SMTPHost[MY_BUFF_LENGTH+1];
char        HZRESULT[MY_BUFF_LENGTH+1];

/* Win32 Required Config File Fields */
char *required_config_fields[] =
{ "HAZEL_NAME", "HAZEL_SERNO", "CAT_DIR", "CGI_DIR", "DOC_DIR",
  "HTTP_CGI_BIN", "HTTP_DOC_ROOT", "START_PAGE", "MAIL_HOST",
  "STORE_NAME", "STORE_PHONE", "STORE_EMAIL", "STORE_HOMEPAGE", ""
};

#else  /** #ifdef WIN32 **/

/********************************************************************/
/***** UNIX Definitions *********************************************/
/********************************************************************/

#include <unistd.h>
#include <dirent.h>
#include <signal.h>
#include <errno.h>
#include <stdio.h>
#include <sys/utsname.h>
#include <sys/file.h>

/* UNIX Required Config File Fields */
char  *required_config_fields[] = {
     "HAZEL_NAME", "HAZEL_SERNO",\
     "CAT_DIR", "CGI_DIR", "DOC_DIR", "HTTP_CGI_BIN",\
     "HTTP_DOC_ROOT", "START_PAGE", "MAIL_PATH",\
     "STORE_NAME", "STORE_PHONE", "STORE_EMAIL", "STORE_HOMEPAGE", "" };

extern FILE  *popen(const char *command, const char *type);
extern int    pclose(FILE *stream);
extern void   trap_signal(int sig);

#ifndef HAVE_FLOCK
#include <fcntl.h>
#endif

#endif  /** #ifdef WIN32 **/



/********************************************************************/
/***** WIN32 Functions **********************************************/
/********************************************************************/

#ifdef WIN32

void  set_traps(void)			{ return; }
void  set_alarm(int *seconds)		{ return; }
char *my_uname(void)			{ return "win32"; }
char *my_uname_sysname(void)		{ return "win32"; }
char *my_uname_nodename(void)	 	{ return ""; }
char *my_uname_release(void)		{ return ""; }
char *my_uname_version(void)		{ return ""; }
char *my_uname_machine(void)		{ return "i386"; } /* what if you are running on IA64? */
char *my_uname_processor(void)		{ return "i386"; } /* what if you are running on IA64? */
int   fn_protect(const char *fn)	{ return 1; }
int   fn_protect_dir(const char *fn)	{ return 1; }
int   fn_make_executable(const char *fn, bool_t setuid) { return 1; }
int   fn_delete(const char *fn)		{ return DeleteFile(fn); }
int   fn_rmdir(const char *fn)		{ return DeleteFile(fn); }

int fn_size(const char *fn) 
{
     OFSTRUCT of;
     HFILE hf;
     long lSize;

     hf = OpenFile(fn, &of, OF_READ);

     if (hf == HFILE_ERROR)
	  return -1;

     lSize = GetFileSize((HANDLE) hf, NULL);
/*      lSize = _filelength(hf); */

     _lclose(hf);
     return (int) lSize;
}

int   fn_setuid(const char *fn)         { return -1; }
int   fn_world_writable(const char *fn) { return -1; }
int   fn_world_execable(const char *fn) { return -1; }
int   fn_user_execable(const char *fn)  { return -1; }

Text *fn_ls(const char *fn)
{
     WIN32_FIND_DATA   fd;
     HANDLE            fh;
     char             *dir;
     Text             *contents;

     dir = dupsprintf("%s/*.*", fn);

     fh = FindFirstFile(dir, &fd);
     if (fh == INVALID_HANDLE_VALUE) {
	  my_free(dir);
	  return NULL;
     }

     contents = new_text(NULL);

     while (FindNextFile(fh, &fd))
	  if (strsame(fd.cFileName, ".") || strsame(fd.cFileName, ".."))
	       ; /** don't include navigation directories **/
	  else
	       text_puts(contents, my_strdup(fd.cFileName));

     FindClose(fh);
     my_free(dir);

     return contents;
}

int fn_mkdir(const char *fn, bool_t rxopen)
{
     /** rxopen ignored in the Win32 version **/

     return _mkdir(fn);
}

int fn_rename(const char *oldname, const char *newname)
{
     return rename(oldname, newname);
}

#else /** #ifdef WIN32 **/

/********************************************************************/
/***** Unix Functions ***********************************************/
/********************************************************************/

FILE *fopen_delayed(const char *fn, const char *mode, int secs)
{

	FILE		*fp = NULL;
	int		ocnt = 0, maxopentries = 0;

	maxopentries =  ( secs > 0 && secs <= 120 ) ? secs : 50;

	while ( (++ocnt <= maxopentries) && !(fp = fopen(fn, mode)) )
		sleep (1);

	if (ocnt > maxopentries)
		cgidie("Timed out (%d) trying to open %s.", maxopentries, fn);

	return fp;
}

void set_traps(void)
{
     signal(SIGILL,  trap_signal);
     signal(SIGQUIT, trap_signal);
     signal(SIGSEGV, trap_signal);
     signal(SIGBUS,  trap_signal);
     signal(SIGINT,  trap_signal);
     signal(SIGTERM, trap_signal);
     signal(SIGALRM, trap_signal);
}

void set_alarm(int *seconds)
{
     int s;

     if (seconds == NULL)
	  s = get_timeout_seconds();
     else
	  s = *seconds;

     alarm(s);
}

/*
* Emulates uname -a
*/
char *my_uname(void)
{
     struct utsname  info;
     static char    *cached_uname = NULL;

     if (cached_uname)
	  return cached_uname;

     if (uname(&info) < 0)
	  cached_uname = "unknown";
     else
	  cached_uname = dupsprintf("%s\t %s\t %s\t %s\t %s",
		info.sysname, info.nodename,
		info.release, info.version, info.machine);

     return cached_uname;
}

/*
* Emulates uname -s
*/
char *my_uname_sysname(void)
{
     struct utsname  un;
     static char    *cached_uname = NULL;

     /* OS                           Output
      * ---------------------------  -------
      * Mac OS X                     Darwin
      * Debian Linux                 Linux
      * FreeBSD                      FreeBSD
      * Solaris                      SunOS
      */

     if (cached_uname)
	  return cached_uname;

     if (uname(&un) < 0)
	  cached_uname = "unknown";
     else
	  cached_uname = dupsprintf("%s", un.sysname);

     return cached_uname;
}

/*
* Emulates uname -n
*/
char *my_uname_nodename(void)
{
     struct utsname  un;
     static char    *cached_uname = NULL;

     if (cached_uname)
	  return cached_uname;

     if (uname(&un) < 0)
	  cached_uname = "unknown";
     else
	  cached_uname = dupsprintf("%s", un.nodename);

     return cached_uname;
}

/*
* Emulates uname -r
*/
char *my_uname_release(void)
{
     struct utsname  un;
     static char    *cached_uname = NULL;

     /* OS                           Output
      * ---------------------------  -------
      * Mac OS X 10.6 Snow Leopard   10.x.y
      * Mac OS X 10.5 Leopard        9.x.y
      * Mac OS X 10.4 Tiger          8.x.y
      * Debian Linux 5               2.6.x
      * Debian Linux 4               2.4.x
      * Debian Linux 3               2.2.x
      * FreeBSD 8                    8.x
      * FreeBSD 7                    7.x
      * FreeBSD 6                    6.x
      * FreeBSD 5                    5.x
      * FreeBSD 4                    4.x
      * Solaris 2.6                  5.6
      * Solaris 7                    5.7
      * Solaris 8                    5.8
      * Solaris 9                    5.9
      * Solaris 10                   5.10
      */

     if (cached_uname)
	  return cached_uname;

     if (uname(&un) < 0)
	  cached_uname = "unknown";
     else
	  cached_uname = dupsprintf("%s", un.release);

     return cached_uname;
}

/*
* Emulates uname -v
*/
char *my_uname_version(void)
{
     struct utsname  un;
     static char    *cached_uname = NULL;

     if (cached_uname)
	  return cached_uname;

     if (uname(&un) < 0)
	  cached_uname = "unknown";
     else
	  cached_uname = dupsprintf("%s", un.version);

     return cached_uname;
}

/*
 * Emulates uname -m
 */
char *my_uname_machine(void)
{
     struct utsname  un;
     static char    *cached_uname = NULL;

     /* OS                           Architecture  Output
      * ---------------------------  ------------  -------
      * Mac OS X 10.6 Snow Leopard   64-bit Intel  i386
      * Mac OS X 10.6 Snow Leopard   32-bit Intel  i386
      * Mac OS X 10.5 Leopard        32-bit Intel  i386
      * Mac OS X 10.5 Leopard        32-bit PPC    Power Macintosh
      * Mac OS X 10.4 Tiger          32-bit Intel  i386
      * Mac OS X 10.4 Tiger          32-bit PPC    Power Macintosh
      * Debian Linux                 64-bit Intel  x86_64
      * Debian Linux                 32-bit Intel  i686 (or i586, i486)
      * FreeBSD 8                    64-bit Intel  amd64
      * FreeBSD 8                    32-bit Intel  i386
      * FreeBSD 7                    64-bit Intel  amd64
      * FreeBSD 7                    32-bit Intel  i386
      * FreeBSD 6                    64-bit Intel  amd64
      * FreeBSD 6                    32-bit Intel  i386
      * FreeBSD 5                    32-bit Intel  i386
      * FreeBSD 4                    32-bit Intel  i386
      * Solaris 8                    Ultra-SPARC   sun4u
      */

     if (cached_uname)
	  return cached_uname;

     if (uname(&un) < 0)
	  cached_uname = "unknown";
     else
	  cached_uname = dupsprintf("%s", un.machine);

     return cached_uname;
}

/*
 * Emulates uname -p
 */
char *my_uname_processor(void)
{
     struct utsname  un;
     static char    *cached_uname = NULL;

     /* OS                           Architecture  Output
      * ---------------------------  ------------  -------
      * Mac OS X 10.6 Snow Leopard   64-bit Intel  x86_64
      * Mac OS X 10.6 Snow Leopard   32-bit Intel  i386
      * Mac OS X 10.5 Leopard        32-bit Intel  i386
      * Mac OS X 10.5 Leopard        32-bit PPC    powerpc
      * Mac OS X 10.4 Tiger          32-bit Intel  i386
      * Mac OS X 10.4 Tiger          32-bit PPC    powerpc
      * Debian Linux                 64-bit Intel  unknown
      * Debian Linux                 32-bit Intel  unknown
      * FreeBSD 8                    64-bit Intel  amd64
      * FreeBSD 8                    32-bit Intel  i386
      * FreeBSD 7                    64-bit Intel  amd64
      * FreeBSD 7                    32-bit Intel  i386
      * FreeBSD 6                    64-bit Intel  amd64
      * FreeBSD 6                    32-bit Intel  i386
      * FreeBSD 5                    32-bit Intel  i386
      * FreeBSD 4                    32-bit Intel  i386
      */

     if (cached_uname)
	  return cached_uname;

     if (uname(&un) < 0)
	  cached_uname = "unknown";
     else
	  cached_uname = dupsprintf("%s", un.machine);

     return cached_uname;
}

int fn_protect(const char *fn)
{
     static bool_t  got_mode = FALSE;
     static mode_t  mode = S_IRUSR | S_IWUSR;
     mode_t         u_mode =  S_IRUSR | S_IWUSR, g_mode = 0, o_mode = 0;

     if (!got_mode) {
	  Var   *v;

	  v = get_var(DICT_CONFIG, "TRUST_GROUP");
	  if (v != NULL)
	       g_mode = var_as_boolean(v) ? (S_IRGRP | S_IWGRP) : 0;

	  v = get_var(DICT_CONFIG, "TRUST_OTHER");
	  if (v != NULL)
	       o_mode = var_as_boolean(v) ? (S_IROTH | S_IWOTH) : 0;

	  mode = u_mode | g_mode | o_mode;

	  got_mode = TRUE;
     }

     return chmod(fn, mode) ? 0 : 1;
}

int fn_protect_dir(const char *fn)
{
     static bool_t  got_mode = FALSE;
     static mode_t  mode = S_IRUSR | S_IWUSR | S_IXUSR;
     mode_t         u_mode =  S_IRUSR | S_IWUSR | S_IXUSR, g_mode = 0, o_mode = 0;

     if (!got_mode) {
	  Var   *v;

	  v = get_var(DICT_CONFIG, "TRUST_GROUP");
	  if (v != NULL)
	       g_mode = var_as_boolean(v) ? (S_IRGRP | S_IWGRP | S_IXGRP) : 0;

	  v = get_var(DICT_CONFIG, "TRUST_OTHER");
	  if (v != NULL)
	       o_mode = var_as_boolean(v) ? (S_IROTH | S_IWOTH | S_IXOTH) : 0;

	  mode = u_mode | g_mode | o_mode;

	  got_mode = TRUE;
     }

     return chmod(fn, mode) ? 0 : 1;
}

int fn_setuid(const char *fn)
{
     struct stat fs;

     if (stat(fn, &fs) != 0)
	  return -1;

     if ((fs.st_mode | S_ISUID) == fs.st_mode)
	  return 1;

     return 0;
}

int fn_make_executable(const char *fn, bool_t setuid)
{
     mode_t  mode = S_IXUSR | S_IXGRP | S_IXOTH | S_IRUSR | S_IRGRP | S_IROTH | S_IWUSR;

     if (setuid)
	  mode = mode | S_ISUID;

     return chmod(fn, mode) ? 0 : 1;
}

int fn_delete(const char *fn)
{
     return unlink(fn);
}

int fn_rmdir(const char *fn)
{
     return rmdir(fn);
}

int fn_rename(const char *oldname, const char *newname)
{
     return rename(oldname, newname);
}

int fn_world_writable(const char *fn)
{
     struct stat fs;

     if (stat(fn, &fs) != 0)
	  return -1;

     if ((fs.st_mode | S_IWOTH) == fs.st_mode)
	  return 1;

     return 0;
}

int fn_world_execable(const char *fn)
{
     struct stat fs;

     if (stat(fn, &fs) != 0)
	  return -1;

     if ((fs.st_mode | S_IXOTH) == fs.st_mode)
	  return 1;

     return 0;
}

int fn_user_execable(const char *fn)
{
     struct stat fs;

     if (stat(fn, &fs) != 0)
	  return -1;

     if ((fs.st_mode | S_IXUSR) == fs.st_mode)
	  return 1;

     return 0;
}

Text *fn_ls(const char *fn)
{
     DIR              *dp;
     struct dirent    *ep;
     char             *dir;
     Text             *contents;

     dir = (char *)fn;

     if (!(dp = opendir(dir)))
	  return NULL;

     contents = new_text(NULL);

     while ((ep = readdir(dp))) {
	  if (!ep->d_name)
	       ;
	  else if (strsame(ep->d_name, ".") || strsame(ep->d_name, ".."))
	       ; /** don't include navigation directories **/
	  else
	       text_puts(contents, my_strdup(ep->d_name));
     }

     closedir(dp);

     return contents;
}

char *fn_copy(const char *fn, const char *dest_dir) {
     FILE       *fp, *to;
     char        buffer[512], *err = NULL;
     char       *dest_fn, *r;
     size_t      n;
     
     if (!*fn) {
	  err = "specify a filename to copy.";
	  return err;
     }
     if (!*dest_dir) {
          err = "specify a destination directory";
          return err;
     }
     
     r = strrchr(fn, '/');
     if (r == NULL)
          err = "bad filename";
     dest_fn = strdup(r) + 1;
     
     if (!(fp = fopen(fn, "rb")))
          err = dupsprintf("cannot read file %s", fn);
     if (!(to = fopen(dupsprintf("%s/%s", dest_dir, dest_fn), "wb")))
	  err = dupsprintf("cannot write image file to %s/%s", dest_dir, dest_fn);

     if (err) {
	  if (fp)
	       fclose(fp);
	  if (to)
	       fclose(to);

	  return err;
     }
     
     /* copy the file */
     while ((n = fread(buffer, 1, 512, fp)))
          fwrite(buffer, 1, n, to);

     fclose(fp);
     fclose(to);
     
     return err;
}

int fn_mkdir(const char *fn, bool_t rxopen)
{
     mode_t  mode = S_IRUSR | S_IWUSR | S_IXUSR;
     int     r;

     if (rxopen)
	  mode = mode | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH;

     r = mkdir(fn, mode);
     if (r)
	  return r;

     /* should maybe adjust perms with something like fn_protect here, */
     /* but it would have to make sure the directories were executable */

     return r;
}

int fn_size(const char *fn)
{
     struct stat fs;

     if (stat(fn, &fs) != 0)
	  return -1;

     return (int)fs.st_size;
}

#endif /** #ifdef WIN32 **/


/********************************************************************/
/***** Common Functions *********************************************/
/********************************************************************/


/* 
 * check to see if a filename is a directory
 * 
 * return 1 if filename is a directory
 * return 0 if filename is NOT a directory
 */
int fn_dir(const char *fn)
{
     struct stat fs;

#if STAT_MACROS_BROKEN
# undef S_ISDIR
#endif

#if !defined S_ISDIR && defined S_IFDIR
# define S_ISDIR(Mode) (((Mode) & S_IFMT) == S_IFDIR)
#endif

     return ((stat(fn, &fs) == 0) && (S_ISDIR(fs.st_mode)));
}

char *Hazel_getenv(const char *key)
{
     char  *val;

     /** Like getenv(), but will return an empty string rather than
	 a NULL if the key does not exist in the environment.
     **/

     val = getenv(key);
     return val ? val : "";
}


int fn_delete_r(const char *fn)
{
     Text        *files;
     TextString  *ts;
     char        *eachfn;

     /** Intended for use when fn is a directory, and it and all its
	 contents should be deleted.

	 Return -1 if any of the files could not be deleted.
     **/

/*      hzdebug("fn_delete_r: fn = \"%s\";", fn); */

     files = fn_ls(fn);
     if (files) {
	  for (ts = files->first; ts; ts = ts->next) {
	       eachfn = dupsprintf("%s/%s", fn, ts->v);
/* 	       hzdebug("fn_delete_r: ts->v = \"%s\";", eachfn); */
	       fn_delete_r(eachfn);
	       my_free(eachfn);
	  }

	  free_text(files);

	  return fn_rmdir(fn);
     }
     else
	  return fn_delete(fn);
}

/********************************************************************/
/***** File Lock/Unlock *********************************************/
/********************************************************************/

#ifndef DISABLE_LOCKING

int fp_lock_debug(FILE *fp, int locktype, const char *fn)
{
     static int disabled = -1;

     if (disabled < 0)
	  disabled = get_var_as_boolean(DICT_CONFIG, "FLOCK_DISABLED") ? 1 : 0;

     if (disabled)
	  return -1;

     return fp_lock(fp, locktype);  /* we're not coming back from this to do anything below (meb) */

/*
     if (!disabled && result < 0) {
	  char  *typestr = NULL;

	  switch (locktype)
	  {
	  case FLOCK_WRITE:
	       typestr = "FLOCK_WRITE";
	       break;
	  case FLOCK_READ:
	       typestr = "FLOCK_READ";
	       break;
	  case FLOCK_UNLOCK:
	       typestr = "FLOCK_UNLOCK";
	       break;
	  default:
	       typestr = "???";
	  }

	  hzdebug("fp_lock_debug(%p, %s, \"%s\") => %d;",
		  fp, typestr, fn, result);
     }

     return result;

*/

}

int fp_lock(FILE *fp, int locktype)
{
     int          fd;
     int          try, result;
#ifdef HAVE_FLOCK
     int          operation;
#else
     struct flock lck;
#endif

     /** This function may eventually cgidie if a lock fails.  Right now,
	 it just returns 0 on success, -1 on failure, and 1 for an invalid
	 lock type.  Lock types are FLOCK_WRITE, FLOCK_READ, FLOCK_UNLOCK.

         ** update 20051013(meb): this function WILL cgidie if lock fails!
     */

     if (get_var_as_boolean(DICT_CONFIG, "FLOCK_DISABLED"))
	  return -1;

     fd = fileno(fp);
     try = 0;

     if (flock_sleep_seconds < 0)
	  flock_sleep_seconds = LOCK_SLEEP_SECONDS;

     if (flock_max_tries < 0)
	  flock_max_tries = MAX_LOCK_TRIES;

#ifdef HAVE_FLOCK

     if (locktype == FLOCK_WRITE)
	  operation = LOCK_EX | LOCK_NB; /* setup a write-lock... */
     else if (locktype == FLOCK_READ)
	  operation = LOCK_SH | LOCK_NB; /* setup a read-lock... */
     else if (locktype == FLOCK_UNLOCK)
	  operation = LOCK_UN; /* or unlock a previous lock... */
     else
	  return 1;

     while ((result = flock(fd, operation)) < 0) {
	  if (++try > flock_max_tries)
	       break;
	  sleep(flock_sleep_seconds);
     }
#else

     if (locktype == FLOCK_WRITE)
	  lck.l_type   = F_WRLCK; /* setup a write-lock... */
     else if (locktype == FLOCK_READ)
	  lck.l_type   = F_RDLCK; /* setup a read-lock... */
     else if (locktype == FLOCK_UNLOCK)
	  lck.l_type   = F_UNLCK; /* or unlock a previous lock... */
     else
	  return 1;

     lck.l_whence = SEEK_SET;   /* starting from the beginning... */

     /* 2010-03-25 (jfs) According to the spec, fcntl() return -1 on error
      * and not -1 on success for a F_SETLK action.
      */
     while ((result = fcntl(fd, F_SETLK, &lck)) == -1) {
	  if (++try > flock_max_tries)
	       break;
	  sleep(flock_sleep_seconds);
     }

#endif

     /* 2005-10-13 (meb) Hazel has no choice but to die here if locking fails
      * or very, very bad things will happen: blank orders, missing orders, 
      * files getting stepped on, incorrect order numbers and other nastiness.
      * Log as much as we can then die.
      */
     if (try > flock_max_tries || result != 0) {
        hzerror("fatal error: lock failed -- possible high load?, errno msg = [%s], try count = [%d], locktype = [%d], result = [%d], flock_sleep_secs = [%d], flock_max_tries = [%d]",
                      strerror(errno), try, locktype, result, flock_sleep_seconds, flock_max_tries);
        cgidie("Experiencing unusually high loads.  Please attempt CHECKOUT again.");
     }

/*
     if (result < 0)
	  hzerror("warning: lock failed (%d;%s)", result, strerror(errno));
*/

     return result;
}

#else

int fp_lock_debug(FILE *fp, int locktype, const char *fn) { return -1; }
int fp_lock(FILE *fp, int locktype)                       { return -1; }

#endif



/********************************************************************/
/***** System/File Query Routines ***********************************/
/********************************************************************/


char  *my_getcwd(void)
{
     char    *tmp;
     static char *cwd = NULL;

     /* This assumes nobody is changing the directory during the execution
	of Hazel, which is a valid assumption at this point.  970522 */

     if (cwd != NULL)
	  return cwd;

     tmp = stralloc(MY_MAX_STRING);

     if (getcwd(tmp, MY_MAX_STRING) == NULL) {
         cwd = "."; // XXX Questionable default.
     }
     else {
         cwd = my_strdup(tmp);
     }

     my_free(tmp);

     return cwd;
}


bool_t fn_touch(const char *fn)
{
     FILE  *fp;

     /** Open the given file for appending, then close it. **/

     fp = fopen(fn, "a");
     if (!fp)
	  return FALSE;

/*      fputs("", fp); */

     fclose(fp);
     return TRUE;
}

bool_t fn_exists(const char *fn, const char *mode)
{
     struct stat sb;

     return stat(fn, &sb) ? FALSE : TRUE;
}

time_t fn_lastmod(const char *fn)
{
     struct stat fs;

     /* To see error: hzdebug("fn_lastmod stat error = [%s]", strerror(errno)); */
     if (stat(fn, &fs) != 0)
      return -1;

     return (time_t)fs.st_mtime;
}


uid_t fn_owner(const char *fn)
{
     struct stat fs;

     if (stat(fn, &fs) != 0)
	  return -1;

     return fs.st_uid;
}

gid_t fn_group(const char *fn)
{
     struct stat fs;

     if (stat(fn, &fs) != 0)
	  return -1;

     return fs.st_gid;
}

/********************************************************************/
/***** System-Specific Line Reading Function ************************/
/********************************************************************/

char  *my_fgets(char *str, size_t size, FILE *stream)
{
     return fgets(str, size, stream);

     /* JFS 20091105 The following code is deprecated
     register int t = 0, c = 0, l = 0;

     if (fast_fgets)
	  return fgets(str, size, stream);

     while ((t < size) && ((c = getc(stream)) != EOF)) {
	  if (l == 13) {
	       if (c == 10)
		    str[t++] = c;
	       else
		    ungetc(c, stream); // read too far; put c back

	       break;
	  }

	  str[t++] = c;
	  if (c == 10)
	       break;

	  l = c;
     }

     if (t && (str[t-1] == 13))
	  str[t-1] = 10;

     str[t] = '\0';

     if ((t == 0) && (c == EOF))
	  return NULL;

     return str;
*/
}

/********************************************************************/
/***** Debugging and Benchmarking ***********************************/
/********************************************************************/

#ifdef WIN32
void Hazel_Win32Debug(void)
{
	     LPVOID lpMsgBuf;

	     FormatMessage( 
			     FORMAT_MESSAGE_ALLOCATE_BUFFER | 
			     FORMAT_MESSAGE_FROM_SYSTEM | 
			     FORMAT_MESSAGE_IGNORE_INSERTS,
			     NULL,
			     GetLastError(),
			     MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
			     (LPTSTR) &lpMsgBuf,
			     0,
			     NULL );

	     hzdebug("error = <%d> %s;", GetLastError(), lpMsgBuf);
}

const char *Hazel_Win32Strerror(void)
{
	     LPVOID lpMsgBuf;
	     static char errbuf[MY_MAX_STRING+1];

	     FormatMessage( 
			     FORMAT_MESSAGE_ALLOCATE_BUFFER | 
			     FORMAT_MESSAGE_FROM_SYSTEM | 
			     FORMAT_MESSAGE_IGNORE_INSERTS,
			     NULL,
			     GetLastError(),
			     MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
			     (LPTSTR) &lpMsgBuf,
			     0,
			     NULL );

	     snprintf(errbuf, MY_MAX_STRING,
		      "error = <%d> %s;", GetLastError(), lpMsgBuf);

	     return errbuf;
}

#endif

double my_clock(void)
{
     /* This is ISO C, and currently non-critical.  Return negative.  */

#ifdef HAVE_CLOCK
     return (double)clock() / (double)CLOCKS_PER_SEC;
#else
     return -1.00;
#endif
}

const char *record_error(void)
{
     char  *errstr = NULL;

     if (errno) {
	  errstr = dupsprintf("%s (errno = %d)", my_strerror(errno), errno);
	  set_var(DICT_CONFIG, "SYSERR", TYPE_STR, errstr);
     }
     else {
	  set_var(DICT_CONFIG, "SYSERR", TYPE_NULL);
     }

     return errstr ? errstr : "";
}

char  *my_strerror(int errnum)
{
#ifdef HAVE_STRERROR
     return strerror(errnum);
#else
     return "Unknown";
#endif
}

void my_exit(int status)
{
     /* If the status is greater than 2, then we trapped a signal and */
     /* shouldn't risk another one by trying to log the exit. */
     if (status <= 2)
	  write_session_log_line(status);

     fflush(stdout);

#ifndef DISABLE_PLUGINS
     shutdown_plugins();
#endif

#ifdef WIN32
     WSACleanup();
#endif

/*      Hazel_deinitialize(); */
      exit(status); 
}



/********************************************************************/
/***** Sending Mail *************************************************/
/********************************************************************/

#ifdef WIN32

int my_send_mail(Var *headers, Text *body)
{
     int result = 0;
     char *strbody;
     Text *input;
     TextString *ts;
     Var *tmp, *parms;
     char *mail_path, *cmdline;
     int rawmail;

     parms = create_var(NULL, "HEADERS", create_value(TYPE_VAR, headers),
			"BODY", create_value(TYPE_TEXT, body), NULL);
     if (poll_plugins("plugin_send_mail", parms) == PLUGIN_HANDLED)
	  return 0;

     if (get_var_as_boolean(DICT_CONFIG, "MAIL_HOST")) {
	  result = HazelMailer(get_var_as_string(headers, "From"),
			       NULL,
			       get_var_as_string(headers, "To"),
			       get_var_as_string(headers, "Subject"),
			       strbody = text_tostring(body));

	  my_free(strbody);
     } else if (get_var_as_boolean(DICT_CONFIG, "MAIL_PATH")) {

	  /* Retrieve the HEADERS and BODY values in case the plugin */
	  /* modified them. (Eg. modified the headers to reflect a   */
	  /* freshly encrypted body.) */
	  headers = get_var_as_var(parms, "HEADERS");
	  body = get_var_as_text(parms, "BODY");
	  /* We're leaking slight overhead for the new Var here. */

	  rawmail = get_var_as_integer(DICT_CONFIG, "EMAIL_HEADERS", 0);

	  input = new_text(NULL);

	  if (rawmail < 1) {
	       for (tmp = headers->next; tmp != NULL; tmp = tmp->next)
		    text_addstring(input, dupsprintf("%s: %s\r\n", tmp->name,
			 var_as_string(tmp)));
	  }

	  if (!rawmail)
	       text_addstring(input, my_strdup("\r\n"));

	  for (ts = body->first; ts != NULL; ts = ts->next)
	       text_addstring(input, my_strdup(ts->v));

	  mail_path = get_var_as_string(DICT_CONFIG, "MAIL_PATH");
	  if (!*mail_path)
	       return -1;

	  mail_path = hzmlsub(mail_path);

	  if (strchr(mail_path, ' '))
	       cmdline = my_strdup(mail_path);
	  else
	       cmdline = dupsprintf("%s -t", mail_path);

	  result = my_run_command(cmdline, input, NULL, TRUE);

	  free_text(input);
	  my_free(mail_path);
	  my_free(cmdline);
     }

     return result;
}

int
HazelMailer(char *From, char *Replyto, char *To,
	    char *Subject, char *Message)
{
     int EmailLength, TotalEmailLength, MessageLength, MessageLengthi =
	  0, Count = 0, rawmail;
     char PrevChar, OutputLine[256], *Email;

     char *XMailerString = "Hazel Mailer";

/*  No NULLs allowed (except for Replyto) */
     if (From == NULL || To == NULL || Subject == NULL || Message == NULL) {
	  hzdebug("NULL input.");
	  return -1;
     }

     if (Replyto == NULL)
	  Replyto = From;

     strcpy(SMTPHost, get_var_as_string(DICT_CONFIG, "MAIL_HOST"));
     if (!(*SMTPHost)) {
	  hzdebug("No MAIL_HOST in config file.");
	  return -1;
     }

/*      // Open your Socket, baby... */
     OpenSMTPSocket();
     hzdebug("Opened socket to mail server.");

/*      // Get the first line from SMTP gateway... */
/*      // 220 eniac.vv.com ESMTP Sendmail 8.8.3/8.7.1 is ready to kick ass; */
     if (GetSMTPLine() != 220) {
	  hzdebug
	       ("Didn't get proper response from SMTP server.  Is your mail server operational?");
	  QuitSMTP();
	  CloseWinsock();
	  return -1;
     }
/*      // Send Greeting */
/*      // HELO univac.vv.com */
     sprintf(OutputLine, "HELO %s\r\n", GetMYHOST());
     PutSMTPLine(OutputLine, strlen(OutputLine));

/*      // Get next line from SMTP gateway... */
/*      // 250 eniac.vv.com Hello univac.vv.com [206.27.96.24], pleased to meet you */
     if (GetSMTPLine() != 250) {
	  hzdebug("The SMTP server didn't like my greeting.");
	  QuitSMTP();
	  CloseWinsock();
	  return -1;
     }
/*      // Send Sender information */
/*      // MAIL FROM: <webmaster@vv.com> */
     sprintf(OutputLine, "MAIL FROM: <%s>\r\n", From);
     PutSMTPLine(OutputLine, strlen(OutputLine));

/*      // Get next line from SMTP gateway */
/*      // 250 <webmaster@vv.com>... Sender ok */
     if (GetSMTPLine() != 250) {
	  hzdebug("The SMTP server didn't like your FROM address.");
	  QuitSMTP();
	  CloseWinsock();
	  return -1;
     }
/*      // Send recipient(s) -- one at a time */
/*      // RCPT TO: <firstperson@somewhere.com> */
/*      // RCPT TO: <secondperson@somewhere.com> */
/*      // RCPT TO: ...etc... */
     for (Email = To; *To; Email += (EmailLength + 1)) {
	  TotalEmailLength = strlen(Email);

/* 	  // Grab each To: email address in turn (space,comma,tab) are delims) */
	  if ((EmailLength = strcspn(Email, " ,\t")) != TotalEmailLength) {
	       Email[EmailLength] = '\0';

/* 	       // Remove other delims after the address */
	       while (strchr(" ,\t", Email[EmailLength + 1])
		      && (Email[EmailLength++] = '\0'));
	  }

	  sprintf(OutputLine, "RCPT TO: <%s>\r\n", Email);
	  PutSMTPLine(OutputLine, strlen(OutputLine));

/* 	  // Get next line from SMTP gateway */
/* 	  // 250 <firstperson@somewhere.com>... Recipient ok */
	  if (GetSMTPLine() != 250) {
	       hzdebug("The SMTP server didn't like recipient.");
	       QuitSMTP();
	       CloseWinsock();
	       return -1;
	  }
/* 	  // If following is TRUE, we've sent last address.  Exit. */
	  if (EmailLength == TotalEmailLength)
	       break;
     }

/*      // Send header that will signal beginning of actual message */
     sprintf(OutputLine, "DATA\r\n");
     PutSMTPLine(OutputLine, strlen(OutputLine));

/*      // Get next line from SMTP gateway */
/*      // 354 Enter mail, end with "." on a line by itself */
     if (GetSMTPLine() != 354) {
	  hzdebug("The SMTP server barfed when I sent DATA line.");
	  QuitSMTP();
	  CloseWinsock();
	  return -1;
     }
/*      // PROCESS HEADERS */
/*      // <Quinn;971201> Hacked to respect EMAIL_HEADERS. */

     rawmail = get_var_as_integer(DICT_CONFIG, "EMAIL_HEADERS", 0);

     if (rawmail < 1) {
/* 	  // Send Return-Path (dup From) Header */
	  sprintf(OutputLine, "Return-Path: %s\r\n", From);
	  PutSMTPLine(OutputLine, strlen(OutputLine));

/* 	  // Send From Header */
	  sprintf(OutputLine, "From: %s\r\n", From);
	  PutSMTPLine(OutputLine, strlen(OutputLine));

/* 	  // Send Reply-To Header */
	  sprintf(OutputLine, "Reply-To: %s\r\n", Replyto);
	  PutSMTPLine(OutputLine, strlen(OutputLine));

/* 	  // Send Current Date Header */
	  sprintf(OutputLine, "Date: %s\r\n", GetDate());
	  PutSMTPLine(OutputLine, strlen(OutputLine));

/* 	  // Send To Header */
	  sprintf(OutputLine, "To: %s\r\n", To);
	  PutSMTPLine(OutputLine, strlen(OutputLine));

/* 	  // Send Subject Header */
	  sprintf(OutputLine, "Subject: %s\r\n", Subject);
	  PutSMTPLine(OutputLine, strlen(OutputLine));

/* 	  // Send X-Mailer Header -- LAST HEADER!!! */
	  sprintf(OutputLine, "X-Mailer: %s\r\n", XMailerString);
	  PutSMTPLine(OutputLine, strlen(OutputLine));
     }

     if (!rawmail) {
	  strcpy(OutputLine, "\r\n");
	  PutSMTPLine(OutputLine, strlen(OutputLine));
     }
/*      // Buffer the message and send approx 1000 characters at a time */
     MessageLength = strlen(Message);
     while (MessageLengthi < MessageLength) {

/* 	  // there is another case here to ignore soft breaks in headers */
/* 	  // but I'm not allowing any other headers so I didn't include  */
/* 	  // this from BLAT source. */
	  switch (*Message) {
	  case '.':
	       if (PrevChar == '\n')/* 	// Send TWO dots if TRUE */
		    szBuff[Count++] = *Message;

	       szBuff[Count++] = *Message;

	       break;

	  case '\n':
	       szBuff[Count++] = '\r';
	       szBuff[Count++] = *Message;
	       break;

	  default:
	       szBuff[Count++] = *Message;
	       break;
	  }

/* 	  // Check if we've got about 1000 characters and if so,  */
/* 	  // push it out to the network.  I say "about" because */
/* 	  // if we had to send two dots, there could be 1001 */
/* 	  // chars. (or because of added returns '\r') */
	  if (Count >= 1000) {
	       szBuff[Count] = '\0';
	       PutSMTPLine(szBuff, strlen(szBuff));
	       Count = 0;
	  }

	  PrevChar = *Message;

	  Message++;		/* // Go to next character */
	  MessageLengthi++;	/* // Up message index */

     } /* End while (MessageLengthi < MessageLength) */

/*      // Send what's left in the buffer */
     szBuff[Count] = '\0';
     PutSMTPLine(szBuff, strlen(szBuff));

/*      // Send End-Of-Message Indicator */
     PutSMTPLine("\r\n.\r\n", 5);

/*      // Get last line from SMTP gateway */
/*      // 250 TAA27110 Message accepted for delivery */
     if (GetSMTPLine() != 250) {
	  hzdebug("The SMTP server didn't like your message.");
	  QuitSMTP();
	  CloseWinsock();
	  return -1;
     }
/*      // Done. */
     QuitSMTP();
     CloseWinsock();
     hzdebug("Closed socket to mail server.");
     return 0;
}

char *GetDate(void)
{
     DWORD tzreturn;

     SYSTEMTIME curtime;
     TIME_ZONE_INFORMATION tzinfo;

     int hours, minutes;

     char *dateinfo = (char *) malloc(sizeof(char) * 128);
     char *days[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
     char *months[] =
	  { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep",
	    "Oct",
	    "Nov", "Dec"
	  };

     GetLocalTime(&curtime);
     tzreturn = GetTimeZoneInformation(&tzinfo);
     hours = (int) tzinfo.Bias / 60;
     minutes = (int) tzinfo.Bias % 60;

     if (tzreturn == TIME_ZONE_ID_STANDARD) {
	  hours += (int) tzinfo.StandardBias / 60;
	  minutes += (int) tzinfo.StandardBias % 60;
     } else {
	  hours += (int) tzinfo.DaylightBias / 60;
	  minutes += (int) tzinfo.DaylightBias % 60;
     }

/*      // rfc1036 & rfc822 acceptable format */
/*      // Mon, 29 Jun 94 02:15:23 GMT */
     sprintf(dateinfo, "%s, %.2d %s %.2d %.2d:%.2d:%.2d %+03d%02d",
	     days[curtime.wDayOfWeek],
	     curtime.wDay,
	     months[curtime.wMonth - 1],
	     curtime.wYear, curtime.wHour, curtime.wMinute, curtime.wSecond,
/* 	     // TimeZone Stuff Here */
	     -hours, -minutes);

     return dateinfo;
}


/* ******************* NETWORK FUNCTIONS ARE BELOW *********************** */
/* ******************* NETWORK FUNCTIONS ARE BELOW *********************** */


int OpenSMTPSocket(void)
{
     Text         *hosts;
     TextString   *ts;
     int           result = 0, custport = -1;
     char         *errmsg = "unknown";
     char          lasthost[49];

/*     Init Winsock */
/*     StartWinsock(); */

/*     Get a socket */

     if ((sock = socket(AF_INET, SOCK_STREAM, 0)) == INVALID_SOCKET) {
	  cgidie("Socket call failed (Winsock Error = %d).", CloseWinsock());
     }
/*     Fill the socket with network stuff */

     inetaddr.sin_family = AF_INET; /* for tcp, udp */

     custport = get_var_as_integer(DICT_CONFIG, "MAIL_PORT", -1);
     if (custport < 0)
	  custport = MAILPORT;

     inetaddr.sin_port = htons((unsigned int)custport);  /* for smtp */

     /****************************************************************/
     /*** Looping the mailhosts for Adam.  Begun 20-Nov-97 1315    ***/
     /****************************************************************/

     hosts = to_words(SMTPHost, ';');

     for (ts = hosts->first; ts != NULL; ts = ts->next) {
	  strncpy(lasthost, ts->v, 48);

/* 	  Get IP of mailhost (smtphost) to connect to (Localhost = NULL) */
	  if ((phe = gethostbyname(ts->v)) == NULL) {
	       errmsg = "ip lookup failed";
	       continue;
	  }
/* 	  Copy address info into sin struct */
	  memcpy((char FAR *) &(inetaddr.sin_addr), phe->h_addr,
		 phe->h_length);

/* 	  Connect to socket (smtphost) */
	  result = connect(sock, (PSOCKADDR) & inetaddr, sizeof(inetaddr));
	  if (result >= 0)
	       break;

	  errmsg = "socket connection failed";
	  memset((char FAR *) &(inetaddr.sin_addr), 0, phe->h_length);
     }

     if (result < 0)
	  cgidie
	       ("Connection to mailhost (last tried \"%s\") failed because \"%s\", error %d.",lasthost, errmsg, CloseWinsock());

     free_text(hosts);

     /****************************************************************/
     /*** Looping the mailhosts for Adam.  Done 20-Nov-97 1526     ***/
     /****************************************************************/ 
     return 1;
}

int GetSMTPLine(void)
{
     int count, charsread, morecharsread;
     char szInputLine[MY_BUFF_LENGTH], *szp;

/*      Read from Socket */
     charsread = recv(sock, szBuff, MY_BUFF_LENGTH, NO_FLAGS_SET);

/*      Check for errors */
     if (charsread == SOCKET_ERROR) {
	  cgidie("Network read error (Winsock Error %d); be sure the MAIL_HOST you specified (\"%s\") is accepting connections from this host (\"%s\").", CloseWinsock(), get_var_as_string(DICT_CONFIG, "MAIL_HOST"), GetMYHOST());
     }

/*      Top off the line we just read */
     szBuff[charsread + 1] = '\0';
     hzdebug("SRVR SAYS [%d]: [%s]", charsread, szBuff);

/*  Due to strange behavior of this mail server: 12.27.0.25.  Or maybe */
/*  this is in the protocol?  If we didn't get a return at the end, */
/*  we do another read.  Is two reads enough for all cases?  It better be! */
     if ((szBuff[charsread - 2] != '\r')
	 && (szBuff[charsread - 1] != '\n')) {
	  morecharsread = recv(sock, szBuff2, MY_BUFF_LENGTH, NO_FLAGS_SET);
	
/* 	  // Check for errors */
	  if (morecharsread == SOCKET_ERROR) {
	       cgidie("Network read error (Winsock Error %d); be sure the MAIL_HOST you specified (\"%s\") is accepting connections from this host (\"%s\").",
		      CloseWinsock(), get_var_as_string(DICT_CONFIG,
							"MAIL_HOST"),
		      GetMYHOST());
	  }
	  szBuff2[morecharsread + 1] = '\0';
	    
/* 	  // Concat strings together (if < MY_BUFF_LENGTH) */
	  if ((charsread + morecharsread + 1) < MY_BUFF_LENGTH)
	       strncat(szBuff, szBuff2, morecharsread + 1);
	  hzdebug("SRVR STILL SAYS [%d]: [%s]", morecharsread, szBuff2);
     }
    
/*      // Process the whole buffer */
     count = 0;
     while (szBuff[count] != '\0') {

/* 	  // Process a line of the buffer */
	  szp = szInputLine;	// Secondary buffer
	  while ((szBuff[count] != '\n') && (szBuff[count] != '\0')) {
	    
/* 	       // Put into secondary buffer */
	       *(szp++) = szBuff[count++];
	  }
	  ++count;		// Up the counter

/* 	  // Multi-line check */
	  if (szInputLine[3] != '-')
	       return atoi(szInputLine);

     } /* End while szBuff[count] != '\0' */

     /** 20020612: Added this to remove warnings of non-void function **/
     /**           not returning.  <quinn@netsville.com> **/
     return 500;
}

int PutSMTPLine(char *line, unsigned int nchars)
{
     int charssent;
     char linepiece[10];

     charssent = send(sock, line, nchars, NO_FLAGS_SET);
    
/*      // hzdebug("WE SAY [%d]: [%s]", nchars, line); */
     strncpy(linepiece, line, 9);
     linepiece[9] = '\0';
     hzdebug("WE SAY: [%s...]", linepiece);

     if (charssent == SOCKET_ERROR) {
	  cgidie("Network write error (Winsock Error %d); be sure the MAIL_HOST you specified (\"%s\") is accepting connections from this host (\"%s\").", CloseWinsock(), get_var_as_string(DICT_CONFIG, "MAIL_HOST"), GetMYHOST());
     }

     return charssent;
}

void QuitSMTP(void)
{
     PutSMTPLine("QUIT\r\n", 6);
}

int StartWinsock(void)
{
     WORD wVersionRequested = MAKEWORD(2, 0); /* Winsock 2.0 requested */
     WSADATA WSAData;

     if (WSAStartup(wVersionRequested, &WSAData))
	  hzerror("WSAStartup failed");

     return 0;
}

char *GetMYHOST(void)
{
     static char *p = NULL, szHost[MY_BUFF_LENGTH + 1];
     char *noname = "localhost.nodomain.com";

     if (p != NULL)
	  return p;

     if (gethostname(szHost, MY_BUFF_LENGTH) < 0)
	  return noname;

     p = szHost;
     return p;
}

/* // Close up the Network (return last error before close) */

int CloseWinsock(void)
{
     int Err = WSAGetLastError();

     closesocket(sock);

     return Err;
}

#else /** #ifdef WIN32 **/

int my_send_mail(Var *headers, Text *body)
{
     Text        *input;
     TextString  *ts;
     Var         *tmp, *parms;
     char        *mail_path, *cmdline;
     int          result, rawmail;

     if (0) {
	  parms = create_var(NULL, "HEADERS", create_value(TYPE_VAR, headers),
			     "BODY", create_value(TYPE_TEXT, body), NULL);
	  if (poll_plugins("plugin_send_mail", parms) == PLUGIN_HANDLED)
	       return 0;

	  /* Retrieve the HEADERS and BODY values in case the plugin */
	  /* modified them. (Eg. modified the headers to reflect a   */
	  /* freshly encrypted body.) */
	  headers = get_var_as_var(parms, "HEADERS");
	  body    = get_var_as_text(parms, "BODY");
	  /* We're leaking slight overhead for the new Var here. */
     }

     rawmail = get_var_as_integer(DICT_CONFIG, "EMAIL_HEADERS", 0);

     input = new_text(NULL);

     if (rawmail < 1)  {
	  for (tmp = headers->next; tmp != NULL; tmp = tmp->next)
	       text_addstring(input, dupsprintf("%s: %s\r\n", tmp->name,
						var_as_string(tmp)));
     }

     if (!rawmail)
	  text_addstring(input, my_strdup("\r\n"));

     for (ts = body->first; ts != NULL; ts = ts->next)
	  text_addstring(input, my_strdup(ts->v));

     mail_path = get_var_as_string(DICT_CONFIG, "MAIL_PATH");
     if (!*mail_path)
	  return -1;

     mail_path = hzmlsub(mail_path);

     if (strchr(mail_path, ' '))
	  cmdline = my_strdup(mail_path);
     else
	  cmdline = dupsprintf("%s -t", mail_path);

     result  = my_run_command(cmdline, input, NULL, TRUE);

     free_text(input);
     my_free(mail_path);
     my_free(cmdline);

     return result;
}

#endif /** #ifdef WIN32 **/

/********************************************************************/
/***** Pipe Routines ************************************************/
/********************************************************************/

char *Hazel_cmdline_forbidden(const char *cmdline)
{
     if (get_var_as_boolean(DICT_TWEAKS, "BLESSCMDLINE"))
	  return NULL;

     if (!strpbrk(cmdline, MY_SHELL_SPECIALS))
	  return NULL;

     return dupsprintf("\"%s\" contains a forbidden shell character",
          cmdline);
}


#ifdef WIN32_PIPES

char *get_stdin_fn(void)
{
     char *udir, *fn, *cid;

     cid = (char *) get_client_id_string();
     if (!*cid)
	  return 0;

     udir = Hazel_get_users_path(NULL);
     fn = dupsprintf("%s/user%s.stdin", udir, cid);
     my_free(udir);

     return fn;
}

char *get_stdout_fn(void)
{
     char *udir, *fn, *cid;

     cid = (char *) get_client_id_string();
     if (!*cid)
	  return 0;

     udir = Hazel_get_users_path(NULL);
     fn = dupsprintf("%s/user%s.stdout", udir, cid);
     my_free(udir);

     return fn;
}

int my_run_command(const char *cmdline, Text * input, Text * output,
		   bool_t comment_wrap)
{
     char *mode, *fn = NULL, *output_fn = NULL, *errstr = NULL;
     FILE *pp, *fp = NULL, *output_fp = NULL;

     /* run_command("cmdline", {input}, {output}) */

     /* If output is not NULL, open in read mode and save output there. */
     /* Otherwise, open the pipe (writing input, if not NULL, to its    */
     /* stdin) and ignore output.                                       */
     /* If the pipe cannot be opened, return 1. (file not found)        */
     /* If the cmdline contains special shell characters, write a       */
     /* warning with hzerror and return -1.                              */
     /* Return 0 on success.                                            */

     /* All the cmdline memory is leaked in this routine.  Eh. */
     cmdline = strsub(cmdline, "'", "\"");

/*     hzdebug("cmdline = \"%s\";", cmdline); */

     if (striwordend(cmdline, "PL") || striwordend(cmdline, "PERL")) {
	  char *perlpath;

	  perlpath = get_var_as_string(DICT_CONFIG, "PERL_PATH");
	  if (*perlpath)
	       cmdline = dupsprintf("%s %s", perlpath, cmdline);
     }

     if (striwordend(cmdline, "PHP") || striwordend(cmdline, "PHTML")) {
	  char *phppath;

	  phppath = get_var_as_string(DICT_CONFIG, "PHP_PATH");
	  if (*phppath)
	       cmdline = dupsprintf("%s %s", phppath, cmdline);
     }


/*      hzdebug("cmdline = %s;", cmdline); */

     if ((errstr = Hazel_cmdline_forbidden(cmdline))) {
          hzdebug("my_run_command: %s", errstr);
	  hzerror("my_run_command: %s", errstr);
	  my_free(errstr);

	  return -1;
     }

     if (get_var_as_boolean(DICT_TWEAKS, "NOPIPECOMMENTS"))
	  comment_wrap = FALSE;

     if (get_var_as_boolean(DICT_CONFIG, "WIN32_RUN_COMMAND"))
	  return my_run_command_win32(cmdline, input, output, comment_wrap);

     if (comment_wrap)
	  xprintf("\r\n<!--\r\n");

     fflush(stdin);
     fflush(stdout);

     /** Write out a file with the contents of stdin if it exists. */
     if (input) {
	  fn = get_stdin_fn();
	  fp = fopen(fn, "wt");
	  if (fp) {
	       text_fprint(fp, input);
	       fclose(fp);
	  } else {
	       hzdebug("failed to write stdin file %s", fn);
	       hzerror("failed to write stdin file %s", fn);
          }
     }

     if (output) {
	  mode = "rt";
	  pp = _popen(cmdline, mode);
     }
     else {
	  mode = "wt";
	  pp = _popen(cmdline, mode);
     }

     Hazel_Win32Debug();
     hzdebug("_popen: mode = %s; pp = %p;", mode, pp);

     if (!pp) {
	  if (comment_wrap)
	       xprintf("\r\n-->\r\n");
	  return 1;
     }
     /* inside of a _popen all calls to standard out are futile so any 
     hzdebug() and hzerror() calls below are not going anywhere. */

     if (output) {
	  char buffer[MY_MAX_STRING + 1];

	  while (my_fgets(buffer, MY_MAX_STRING, pp)) {
	       hzdebug(">>> %s;", buffer);
	       text_addstring(output, my_strdup(buffer));
	  }

	  output_fn = get_stdout_fn();
	  output_fp = fopen(output_fn, "rt");
	  if (output_fp) {
	       while (my_fgets(buffer, MY_MAX_STRING, output_fp)) {
		    hzdebug(">>> %s;", buffer);
		    text_addstring(output, my_strdup(buffer));
	       }
	       fclose(output_fp);
	  } else {
	       hzdebug("failed to read stdout file %s", output_fn);
	       hzerror("failed to read stdout file %s", output_fn);
          }
     } else if (input) {
	  text_fprint(pp, input);
     }

     _pclose(pp);
     
     if (output && text_length(output) == 0) {
           hzdebug("possible error: %s returned no output", cmdline);
     }
     
     if (!get_var_as_boolean(DICT_CONFIG, "WIN32_KEEP_STD_FILES")) {
	  if (input && fn) {
	       fn_delete(fn);
	       my_free(fn);
	  } else if (output && output_fn) {
	       fn_delete(output_fn);
	       my_free(output_fn);
	  }
     }

     if (comment_wrap)
	  xprintf("\r\n-->\r\n");

     return 0;
}

int my_run_command_win32(const char *cmdline, Text *input, 
        Text *output, bool_t comment_wrap)
{
     char *errstr = NULL;
     TextString *ts;

     HANDLE hChildStdinRd, hChildStdinWr, hChildStdinWrDup, hChildStdoutRd,
	    hSaveStdin, hSaveStdout, hChildStdoutWr;
     HANDLE hStdout;
#ifdef HAZEL_USE_hChildStdoutRdDup
     HANDLE hChildStdoutRdDup, hInputFile;
#endif
     DWORD dwRead, dwWritten;
     CHAR chBuf[MY_MAX_STRING];

     SECURITY_ATTRIBUTES saAttr;
     BOOL fSuccess;

     if ((errstr = Hazel_cmdline_forbidden(cmdline))) {
	  hzerror("my_run_command_win32: %s", errstr);
	  my_free(errstr);

	  return -1;
     }

     if (get_var_as_boolean(DICT_TWEAKS, "NOPIPECOMMENTS"))
	  comment_wrap = FALSE;

     if (comment_wrap)
	  xprintf("\r\n<!--\r\n");

/*      // Set the bInheritHandle flag so pipe handles are inherited. */

     saAttr.nLength = sizeof(SECURITY_ATTRIBUTES);
     saAttr.bInheritHandle = TRUE;
     saAttr.lpSecurityDescriptor = NULL;

/*      // The steps for redirecting child's STDOUT: */
/*      //     1.  Save current STDOUT, to be restored later. */
/*      //     2.  Create anonymous pipe to be STDOUT for child. */
/*      //     3.  Set STDOUT of parent to be write handle of pipe, */
/*      //         so it is inherited by child. */

/*      // Save the handle to the current STDOUT. */

     hSaveStdout = GetStdHandle(STD_OUTPUT_HANDLE);

/*      // Create a pipe for the child's STDOUT. */

     if (!CreatePipe(&hChildStdoutRd, &hChildStdoutWr, &saAttr, 0)) {
	  hzerror("my_run_command: Stdout pipe creation failed%s", MY_EOL);
	  return -1;
     }
/*      // Set a write handle to the pipe to be STDOUT. */

     if (!SetStdHandle(STD_OUTPUT_HANDLE, hChildStdoutWr)) {
	  hzerror("my_run_command: Redirecting STDOUT failed");
	  return -1;
     }

#ifdef HAZEL_USE_hChildStdoutRdDup

/*      // Duplicate the read handle to the pipe so it is not inherited.  */

     fSuccess = DuplicateHandle(GetCurrentProcess(), hChildStdoutRd, GetCurrentProcess(), &hChildStdoutRdDup, 0, FALSE,	/* // not inherited  */
				DUPLICATE_SAME_ACCESS);
     if (!fSuccess) {
	  hzerror("my_run_command: STDOUT DuplicateHandle failed");
	  return -1;
     }

     CloseHandle(hChildStdoutRd);

#endif

/*      // The steps for redirecting child's STDIN: */
/*      //     1.  Save current STDIN, to be restored later. */
/*      //     2.  Create anonymous pipe to be STDIN for child. */
/*      //     3.  Set STDIN of parent to be read handle of pipe, so */
/*      //         it is inherited by child. */
/*      //     4.  Create a noninheritable duplicate of write handle, */
/*      //         and close the inheritable write handle. */

/*      // Save the handle to the current STDIN. */

     hSaveStdin = GetStdHandle(STD_INPUT_HANDLE);

/*      // Create a pipe for the child's STDIN. */

     if (!CreatePipe(&hChildStdinRd, &hChildStdinWr, &saAttr, 0)) {
	  hzerror("my_run_command: Stdin pipe creation failed%s", MY_EOL);
	  return -1;
     }
/*      // Set a read handle to the pipe to be STDIN. */

     if (!SetStdHandle(STD_INPUT_HANDLE, hChildStdinRd)) {
	  hzerror("my_run_command: Redirecting Stdin failed");
	  return -1;
     }
/*      // Duplicate the write handle to the pipe so it is not inherited.  */

     fSuccess = DuplicateHandle(GetCurrentProcess(), hChildStdinWr, GetCurrentProcess(), &hChildStdinWrDup, 0, FALSE,	/* // not inherited  */
				DUPLICATE_SAME_ACCESS);
     if (!fSuccess) {
	  hzerror("my_run_command: STDIN DuplicateHandle failed");
	  return -1;
     }

     CloseHandle(hChildStdinWr);

/*      // Now create the child process.  */

     hzdebug("my_run_command: Creating process for \"%s\" ... ", cmdline);


     if (!create_child_process((char *) cmdline)) {
	  hzerror("my_run_command: Create process failed");
	  return -1;
     }

     hzdebug("my_run_command: Process created!");

/*      // After process creation, restore the saved STDIN and STDOUT.  */

     hzdebug("my_run_command: Resetting STDIN handle...");

     if (!SetStdHandle(STD_INPUT_HANDLE, hSaveStdin)) {
	  hzdebug("my_run_command: Re-redirecting Stdin failed%s", MY_EOL);
	  return -1;
     }

     hzdebug("my_run_command: Resetting STDOUT handle...");

     if (!SetStdHandle(STD_OUTPUT_HANDLE, hSaveStdout)) {
	  hzerror("my_run_command: Re-redirecting Stdout failed%s", MY_EOL);
	  return -1;
     }
/*      // Write to pipe that is the standard input for a child process.  */

     if (input != NULL) {
	  hzdebug("my_run_command: Writing to process ...");

	  for (ts = input->first; ts != NULL; ts = ts->next) {
	       if (!WriteFile
		   (hChildStdinWrDup, ts->v, strlen(ts->v), &dwWritten, NULL))
		    break;
	  }
     }

     if (!CloseHandle(hChildStdinWrDup)) {
	  hzerror("my_run_command: Close pipe failed%s", MY_EOL);
	  return -1;
     }
/*      // Read from pipe that is the standard output for child process. */


     hzdebug("my_run_command: Closing old STDOUT handle before reading ...");

     hStdout = GetStdHandle(STD_OUTPUT_HANDLE);
     if (!CloseHandle(hChildStdoutWr)) {
	  hzerror("my_run_command: Closing write-handle failed");
	  return -1;
     }

     if (output != NULL) {
	  hzdebug("my_run_command: Reading from process ...");

	  while (1) {
	       hzdebug("my_run_command: Reading a line ...");
#ifdef HAZEL_USE_hChildStdoutRdDup
	       if (!ReadFile(hChildStdoutRdDup, chBuf, MY_MAX_STRING, &dwRead, NULL)) {
#else
	       if (!ReadFile(hChildStdoutRd, chBuf, MY_MAX_STRING, &dwRead, NULL)) {
#endif
		    hzdebug("my_run_command: ReadFile returned false");
		    break; 
	       }
	       else if (dwRead == 0) {
		    hzdebug("my_run_command: dwRead came back 0");
		    break;
	       }

	       hzdebug("my_run_command: Got it! (\"%s\") Adding to output...",
		       chBuf);

	       text_addstring(output, my_strdup(chBuf));
	  }
     }

     if (comment_wrap)
	  xprintf("\r\n-->\r\n");

     return 0;
}

void get_exename_from_cmdline(char *cmdline, char *exename)
{
     char *first_space, *last_slash, *r;

     first_space = strchr(cmdline, ' ');
     if (first_space != NULL)
	  *first_space = 0;

     for (r = cmdline, last_slash = NULL; *r; r++)
	  if ((*r == '\\') || (*r == '/') || (*r == ':'))
	       last_slash = r;

     if (last_slash != NULL)
	  strcpy(exename, last_slash + 1);
     else
	  strcpy(exename, cmdline);

     if (first_space != NULL)
	  *first_space = ' ';
}

BOOL create_child_process(char *cmdline)
{
	PROCESS_INFORMATION piProcInfo;
	STARTUPINFO siStartInfo;
	LPPROCESS_INFORMATION PI;
	LPSTARTUPINFO SI;
	BOOL result;
	static char defdir[MAX_PATH]="",exename[MAX_PATH]="",exepath[MAX_PATH]="";

	SI = malloc(sizeof(STARTUPINFO));
	ZeroMemory(SI, sizeof(STARTUPINFO));
	PI = malloc(sizeof(PROCESS_INFORMATION));
	ZeroMemory(PI, sizeof(PROCESS_INFORMATION));

	SI->cb = sizeof(STARTUPINFO);
	SI->lpDesktop = NULL;
	SI->lpReserved = NULL;
	SI->lpReserved2 = NULL;
	SI->cbReserved2 = 0;
/*     SI->lpDesktop = NULL;  */
/*     SI->lpTitle = "Hazel API Process"; */
	SI->dwFlags = 0;

/*	SI->dwFlags = STARTF_USESHOWWINDOW | STARTF_USESTDHANDLES; */
	SI->wShowWindow = SW_HIDE;

	PI->hProcess = NULL;

	chrsub(cmdline, '/', '\\');
	chrsub(cmdline, '\'', '\"');

	get_exename_from_cmdline(cmdline, exename);

/*	hzdebug("*** cmdline = \"%s\"; exename = \"%s\";", cmdline, exename); */

	if (striend(exename, "EXE") || striend(exename, "BAT"))
		exepath[0] = 0;
	else if (striend(exename, "PL") || striend(exename, "PERL"))
		strcpy(exepath, "c:\\perl\\bin\\perl.exe");
	else
		hzerror("failed to find executable for command");


	/* hzdebug("*** exename = \"%s\"; defdir = \"%s\"; exepath = \"%s\";", exename, defdir, exepath); */

	if (*exepath)
		strcat(exepath, " "); 
	strcat(exepath, cmdline);


/*
	strncpy(exepath, "\\InetPub\\Scripts\\foo.bat", MAX_PATH);
	strncpy(exepath, "printenv.pl", MAX_PATH);
	strncpy(exepath, "TestCGI.exe", MAX_PATH);
*/
	hzdebug("create_child_process: exepath = \"%s\";", exepath);

	result = CreateProcess(
			NULL, /* path to executable */
			exepath,	/* command line  */
			NULL,	/* process security attributes  */
			NULL,	/* primary thread security attributes  */
			TRUE,	/* handles are inherited  */
/*			CREATE_NEW_CONSOLE,	*/
			0,	/* creation flags  */
			NULL,	/* use parent's environment  */
			NULL,	/* use parent's current directory  */
			SI,     /*  STARTUPINFO pointer  */
			PI      /* receives process info */
			);

	if (!result)
		Hazel_Win32Debug();
     
     return result;
}


#else /** #ifdef WIN32_PIPES **/

int my_run_command(const char *cmdline, Text *input, Text *output,
		   bool_t comment_wrap)
{
     char        *mode, *errstr = NULL;
     FILE        *pp;

     /* run_command("cmdline", {input}, {output}) */

     /* If output is not NULL, open in read mode and save output there. */
     /* Otherwise, open the pipe (writing input, if not NULL, to its    */
     /* stdin) and ignore output.                                       */
     /* If the pipe cannot be opened, return 1. (file not found)        */
     /* If the cmdline contains special shell characters, write a       */
     /* warning with hzerror and return -1.                              */
     /* Return 0 on success.                                            */

     if ((errstr = Hazel_cmdline_forbidden(cmdline))) {
	  hzerror("my_run_command: %s", errstr);
	  my_free(errstr);

	  return -1;
     }

     if (get_var_as_boolean(DICT_TWEAKS, "NOPIPECOMMENTS"))
	  comment_wrap = FALSE;

     if (comment_wrap)
	  xprintf("\r\n<!--\r\n");

     fflush(stdin);
     fflush(stdout);

     if (output) {
	  mode = "r";
	  pp = popen(cmdline, mode);
     }
     else {
	  mode = "w";
	  pp = popen(cmdline, mode);
     }

     if (pp == NULL) {
	  if (comment_wrap)
	       xprintf("\r\n-->\r\n");

	  return 1;
     }
     
     /* inside of a _popen all calls to standard out are futile so any 
        hzdebug() and hzerror() calls below don't go anywhere. */

     if (*mode == 'r') {
	  char  buffer[MY_MAX_STRING+1];

	  while (my_fgets(buffer, MY_MAX_STRING, pp))
	       text_addstring(output, my_strdup(buffer));
     } else if (input) {
	  text_fprint(pp, input);
     }

     pclose(pp);

     if (output && text_length(output) == 0) {
          hzdebug("possible error: %s returned no output", cmdline);
     }

     if (comment_wrap)
	  xprintf("\r\n-->\r\n");

     return 0;
}

#endif

/********************************************************************/
/***** Shared Library Support ***************************************/
/********************************************************************/

#ifdef STATIC_PLUGINS

/**
   If plugins aren't working properly and you want to link your plugin
   function directly into the binary, leave DISABLE_PLUGINS undefined and
   define the STATIC_PLUGINS macro, along with a STATIC_PLUGIN_* macro
   for whichever plugin hooks you're defining.

   The functions will be called explicitly rather than dlopened.
*/

int    init_plugins(void)              { return 1; }
void   shutdown_plugins(void)          { return; }

char  *poll_plugin_versions(void)
{
#ifdef STATIC_PLUGIN_VERSION
	return my_strdup(plugin_version());
#else
	return my_strdup("unknown static plugin version");
#endif
}

int poll_plugins(const char *func, Var *parms)
{
     int result = PLUGIN_PASS;

/**
   Built from the README-plugins.txt file with this one-liner:

   grep :: plugins/README-plugins.txt  | perl -ne 'next unless m/(plugin_\w+)/; print "\r\n#ifdef STATIC_\U$1"; print "\r\nelse if (strsame(func, \"$1\")) {\r\n result = $1(parms);\r\n }\r\n#endif\r\n";'

*/

     if (0) {
	  /* foo */
     }

#ifdef STATIC_PLUGIN_INIT
     else if (strsame(func, "plugin_init")) {
	  result = plugin_init(parms);
     }
#endif

#ifdef STATIC_PLUGIN_SHUTDOWN
     else if (strsame(func, "plugin_shutdown")) {
	  result = plugin_shutdown(parms);
     }
#endif

#ifdef STATIC_PLUGIN_WELCOME
     else if (strsame(func, "plugin_welcome")) {
	  result = plugin_welcome(parms);
     }
#endif

#ifdef STATIC_PLUGIN_LOGIN
     else if (strsame(func, "plugin_login")) {
	  result = plugin_login(parms);
     }
#endif

#ifdef STATIC_PLUGIN_LOGOUT
     else if (strsame(func, "plugin_logout")) {
	  result = plugin_logout(parms);
     }
#endif

#ifdef STATIC_PLUGIN_BIRTH
     else if (strsame(func, "plugin_birth")) {
	  result = plugin_birth(parms);
     }
#endif

#ifdef STATIC_PLUGIN_READ_PRODUCTS
     else if (strsame(func, "plugin_read_products")) {
	  result = plugin_read_products(parms);
     }
#endif

#ifdef STATIC_PLUGIN_TWEAK_PRODUCTS
     else if (strsame(func, "plugin_tweak_products")) {
	  result = plugin_tweak_products(parms);
     }
#endif

#ifdef STATIC_PLUGIN_READ_OPTIONS
     else if (strsame(func, "plugin_read_options")) {
	  result = plugin_read_options(parms);
     }
#endif

#ifdef STATIC_PLUGIN_FILTER_CART
     else if (strsame(func, "plugin_filter_cart")) {
	  result = plugin_filter_cart(parms);
     }
#endif

#ifdef STATIC_PLUGIN_PRE_ACTION
     else if (strsame(func, "plugin_pre_action")) {
	  result = plugin_pre_action(parms);
     }
#endif

#ifdef STATIC_PLUGIN_PRE_VALIDATE
     else if (strsame(func, "plugin_pre_validate")) {
	  result = plugin_pre_validate(parms);
     }
#endif

#ifdef STATIC_PLUGIN_POST_ACTION
     else if (strsame(func, "plugin_post_action")) {
	  result = plugin_post_action(parms);
     }
#endif

#ifdef STATIC_PLUGIN_ORDER_FINISHED
     else if (strsame(func, "plugin_order_finished")) {
	  result = plugin_order_finished(parms);
     }
#endif

#ifdef STATIC_PLUGIN_SEND_MAIL
     else if (strsame(func, "plugin_send_mail")) {
	  result = plugin_send_mail(parms);
     }
#endif

#ifdef STATIC_PLUGIN_ENCRYPT_MAIL
     else if (strsame(func, "plugin_encrypt_mail")) {
	  result = plugin_encrypt_mail(parms);
     }
#endif

#ifdef STATIC_PLUGIN_SEARCH
     else if (strsame(func, "plugin_search")) {
	  result = plugin_search(parms);
     }
#endif

#ifdef STATIC_PLUGIN_TALLY_DISCOUNT
     else if (strsame(func, "plugin_tally_discount")) {
	  result = plugin_tally_discount(parms);
     }
#endif

#ifdef STATIC_PLUGIN_TALLY_SHIPPING
     else if (strsame(func, "plugin_tally_shipping")) {
	  result = plugin_tally_shipping(parms);
     }
#endif

#ifdef STATIC_PLUGIN_TALLY_TAX
     else if (strsame(func, "plugin_tally_tax")) {
	  result = plugin_tally_tax(parms);
     }
#endif

#ifdef STATIC_PLUGIN_TALLY_SURCHARGE
     else if (strsame(func, "plugin_tally_surcharge")) {
	  result = plugin_tally_surcharge(parms);
     }
#endif

#ifdef STATIC_PLUGIN_TALLY_CREDIT
     else if (strsame(func, "plugin_tally_credit")) {
	  result = plugin_tally_credit(parms);
     }
#endif

#ifdef STATIC_PLUGIN_CHPASS
     else if (strsame(func, "plugin_chpass")) {
	  result = plugin_chpass(parms);
     }
#endif

#ifdef STATIC_PLUGIN_DEFINE_TAG
     else if (strsame(func, "plugin_define_tag")) {
	  result = plugin_define_tag(parms);
     }
#endif

#ifdef STATIC_PLUGIN_DO_HZML_TAG
     else if (strsame(func, "plugin_do_hzml_tag")) {
	  result = plugin_do_hzml_tag(parms);
     }
#endif

#ifdef STATIC_PLUGIN_ENCRYPT_ORDER
     else if (strsame(func, "plugin_encrypt_order")) {
	  result = plugin_encrypt_order(parms);
     }
#endif

#ifdef STATIC_PLUGIN_INCREMENT_ORDER_ID
     else if (strsame(func, "plugin_increment_order_id")) {
          result = plugin_increment_order_id(parms);
     }
#endif

#ifdef STATIC_PLUGIN_WRITE_CLIENT
     else if (strsame(func, "plugin_write_client")) {
          result = plugin_write_client(parms);
     }
#endif

#ifdef STATIC_PLUGIN_READ_CLIENT
     else if (strsame(func, "plugin_read_client")) {
          result = plugin_read_client(parms);
     }
#endif

#ifdef STATIC_PLUGIN_PURGE_USER_FILES
     else if (strsame(func, "plugin_purge_user_files")) {
          result = plugin_purge_user_files(parms);
     }
#endif

#ifdef STATIC_PLUGIN_DELETE_CLIENT_FILES
     else if (strsame(func, "plugin_delete_client_files")) {
          result = plugin_delete_client_files(parms);
     }
#endif

#ifdef STATIC_PLUGIN_CLIENT_EXISTS
     else if (strsame(func, "plugin_client_exists")) {
          result = plugin_client_exists(parms);
     }
#endif

     return result;
}

#else /** #ifdef STATIC_PLUGINS **/

#ifndef DISABLE_PLUGINS


/** #warning "Use libtool/stable (1.3) instead of 1.4" **/
/** #warning "On SCO, binary must be linked with -Bexport" **/

int Hazel_plughash(const char *plugtok)
{
     int         hash = 0;
     char       *p;

     for (p = (char *)plugtok; *p; p++)
	  hash += (int)*p;

     return hash;
}

Text *Hazel_fetch_plugin_pathnames(void)
{
     char  *okext, *plugin, *plugins, *suff;
     Text  *allfiles, *allplugs = NULL;
     TextString *ts;

     okext = get_var_as_string(DICT_CONFIG, "PLUGIN_EXTENSIONS");
     if (!*okext)
	  okext = "la;dll;so";

     plugins = dupsprintf("%s/plugins",
			  get_var_as_string(DICT_CONFIG, "CGI_DIR"));

     allfiles = fn_ls(plugins);
     if (!allfiles) {
	  my_free(plugins);
	  return NULL;
     }

     for (ts = allfiles->first; ts; ts = ts->next) {
	  suff = strsuff(ts->v);
	  if (!suff || !striword(okext, suff))
	      continue;

	  plugin = dupsprintf("%s/%s", plugins, ts->v);

	  if (!allplugs)
	       allplugs = new_text(plugin);
	  else
	       text_puts(allplugs, plugin);
     }

     free_text(allfiles);
     return allplugs;
}

char *Hazel_plugin_is_licensed(Hazel_dlhandle handle, int *result)
{
     char*   (*g)(void);
     char        *msg, *date_str;
     KeyResult   *kr;
     int          magic_product_limit;
     char        *pluginmsg = NULL;
     int          passed = 1;
     char        *duptoken, *pfieldname, *pkey;
     char        *ptoken = NULL, *hazelserno;

     g = Hazel_dlsym(handle, "plugin_token");
     if (!g) {
	  *result = 1;
	  return my_strdup("license token undefined");
     }
     ptoken = (*g)();
     if (!ptoken) {
	  *result = 1;
	  return my_strdup("license token undefined");
     }

     kr = new_key_result(KEY_PLUGIN);
     hazelserno = get_var_as_string(DICT_CONFIG, "HAZEL_SERNO");

     duptoken = my_strdup(ptoken);
     UPPERCASE(duptoken);
     pfieldname = dupsprintf("PLUGIN_KEY_%s", duptoken);
     pkey = get_var_as_string(DICT_CONFIG, pfieldname);

     if (*pkey) {

	  inspect_any_key(hazelserno, pkey, kr);
	  msg = (char *)describe_key_result(kr);
	  magic_product_limit =
	       ((Hazel_plughash(duptoken) % 10) + 1) * BASE_PRODUCT_LIMIT;
			 
	  if (kr->checked == HZKEY_EXPIRED) {
	       date_str = my_timesub("%m/%d/%Y", &(kr->exp_date),
				     TIMESUB_LOCAL);
	       pluginmsg = dupsprintf("%s expired since %s",
				      pfieldname, date_str);
	       my_free(date_str);

	       passed = 0;
	  }
	  else if (kr->checked != HZKEY_OK) {
	       pluginmsg = dupsprintf("%s is %s",
				      pfieldname, msg);
	       passed = 0;
	  }
	  else if (kr->products != magic_product_limit) {
	       pluginmsg = dupsprintf("%s mismatch (%d vs. %d)",
				      pfieldname,
				      kr->products, magic_product_limit);
	       passed = 0;
	  }
	  else if ((kr->checked == HZKEY_OK)
		   && ((kr->exp_date == MAGIC_TIME)
		       || (kr->exp_date == DEMO_TIME))) {

	       passed = 1;
	  }
	  else {
	       date_str = my_timesub("%m/%d/%Y", &(kr->exp_date),
				     TIMESUB_LOCAL);
	       pluginmsg = dupsprintf("%s will expire %s",
				      pfieldname, date_str);
	       my_free(date_str);

	       passed = -1;
	  }
     }
     else {
	  pluginmsg = dupsprintf("%s missing", pfieldname);
	  passed = 0;
     }
     

     my_free(pfieldname);
     my_free(duptoken);
     free_key_result(kr);
     
     *result = passed;
     return pluginmsg;
}

int init_plugins(void)
{
     char             *plugin = NULL;
     int               result = 0;
     Hazel_dlhandle    handle;
     int               (*f)(void);
     Text             *allfiles;
     TextString       *ts;
     char             *pluginlicmsg;
     int               pluginok = 0;


     /** init_plugins(char *func, Var *parms)
	 Open all plugins in the plugin directory.
     */

     if (get_var_as_boolean(DICT_CONFIG, "DISABLE_PLUGINS"))
	  return PLUGIN_DISABLED;

     Hazel_dlinit();

     allfiles = Hazel_fetch_plugin_pathnames();
     if (!allfiles)
	  return result;

     for (ts = allfiles->first; ts; ts = ts->next) {
	  plugin = ts->v;

	  /** open the plugin **/
	  handle = Hazel_dlopen(plugin);
	  if (!handle) {
	       hzdebug("plugin open failed for %s: %s",
		       plugin, Hazel_dlerror());
	       
	       continue;
	  }

	  /** verify its license key **/
	  pluginlicmsg = Hazel_plugin_is_licensed(handle, &pluginok);
	  if (!pluginok) {
	       hzdebug("plugin license check failed for %s: %s",
		       plugin, pluginlicmsg);

	       if (pluginlicmsg)
		    my_free(pluginlicmsg);

	       Hazel_dlclose(handle);
	       continue;
	  }

	  /** initialize it **/
	  f = Hazel_dlsym(handle, "plugin_init");
	  if (!f) {
               hzdebug("plugin init failed for %s", plugin);
    	       Hazel_dlclose(handle);
    	       continue;
  	  } else if (f && (*f)() == PLUGIN_INIT_FAILED) {
	       hzdebug("plugin init failed for %s", plugin);

	       Hazel_dlclose(handle);
	       continue;
	  }

	  /** all good, add handle to plugin dictionary **/
	  set_var(DICT_PLUGINS, ts->v, TYPE_VOID, (void *)handle);
	  result++;
     }

     free_text(allfiles);

     return result;
}

int poll_plugins(const char *func, Var *parms)
{
     char           *error;
     int             result = PLUGIN_PASS;
     Hazel_dlhandle  handle;
     int            (*f)(Var *parms);
     Var            *v;

     /** poll_plugins(char *func, Var *parms)

     Iterate through this catalog's plugins, attempting
     to call the functions `func' in each with a parameter list
     composed of the given `parms'.
     */

     if (get_var_as_boolean(DICT_CONFIG, "DISABLE_PLUGINS"))
	  return PLUGIN_DISABLED;

     for (v = DICT_PLUGINS->next; v; v = v->next) {
	  handle = (Hazel_dlhandle)var_as_void(v);

	  f = Hazel_dlsym(handle, func);
	  if (!f) {
	       ;
	  } else if ((error = (char *)Hazel_dlerror())) {
	       hzdebug("dlerror:   %s::%s: %s", var_name(v), func, error);
	  } else if ((result = (*f)(parms)) == PLUGIN_HANDLED) {
	       break;
	  } else if (result == PLUGIN_UNSUPPORTED) {
/* 	       hzdebug("%s::%s => PLUGIN_UNSUPPORTED, polling halted", */
/* 		    var_name(v), func); */
	       break;
	  } else if (result == PLUGIN_FAILED) {
	       hzdebug("%s::%s => PLUGIN_FAILED, continuing",
		    var_name(v),func);
	  }
     }

     return result;
}


void shutdown_plugins(void)
{
/*      Hazel_dlhandle     handle; */
/*      Var            *v; */

     /** free_plugins(void)

     Free up each plugin loaded.
     */

     if (get_var_as_boolean(DICT_CONFIG, "DISABLE_PLUGINS"))
	  return;

     poll_plugins("plugin_shutdown", NULL);

/*      for (v = DICT_PLUGINS->next; v; v = v->next) { */
/* 	  hzdebug("shutdown_plugins: %s", var_name(v)); */
/* 	  handle = (Hazel_dlhandle *)var_as_void(v); */
/* 	  Hazel_dlclose(handle); */
/*      } */

     Hazel_dlexit();
}

/*
 * Grab text listing versions and license status for all plugins.
 *
 * Return char pointer to list of version and license status
 */
char *poll_plugin_versions(void)
{
     Stream           *s = NULL;
     const char       *(*f)(void);
     char             *plugin;
     Hazel_dlhandle    handle;
     Text             *allfiles;
     TextString       *ts;
     int               pluginok = 0;
/*      char             *r, *pluginfn; */
     char             *errmsg = NULL, *vermsg = NULL;

     if (get_var_as_boolean(DICT_CONFIG, "DISABLE_PLUGINS"))
	  return my_strdup("plugins disabled");

     allfiles = Hazel_fetch_plugin_pathnames();
     if (!allfiles)
	  return my_strdup("no plugins");

     for (ts = allfiles->first; ts; ts = ts->next) {
	  plugin = ts->v;

	  if (s)
	       stream_puts(s, MY_EOL);
	  else
	       s = new_stream(128);

	  handle = Hazel_dlopen(plugin);
	  if (!handle) {
	       errmsg = dupsprintf("dlopen failed: %s", Hazel_dlerror());
	       pluginok = 0;
	  } else {
	       errmsg = Hazel_plugin_is_licensed(handle, &pluginok);
	       if (pluginok > 0) {
		    my_free(errmsg);
		    errmsg = NULL;
	       }

	       f = Hazel_dlsym(handle, "plugin_version");
	       if (f)
		    vermsg = my_strdup((*f)());

	       Hazel_dlclose(handle);
	  }

	  if (!vermsg) {
	       char  *r;

	       r = strrchr(plugin, '/');
	       if (r)
		    vermsg = my_strdup(r+1);
	       else
		    vermsg = my_strdup(plugin);
	  }

	  stream_printf(s, "%-50s %s %s", vermsg ? vermsg : "n/a",
			pluginok ? "(ok)" : "(err)", errmsg? errmsg : "");

	  if (vermsg)
	       my_free(vermsg);
	  if (errmsg)
	       my_free(errmsg);

	  vermsg = errmsg = NULL;
     }

     free_text(allfiles);

     return s ? empty_stream(s) : my_strdup("no plugins");
}


#endif  /* #ifndef DISABLE_PLUGINS */
#endif  /* #ifdef  STATIC_PLUGINS */

