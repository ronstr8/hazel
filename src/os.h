
#ifndef OS_H

#define OS_H 1

#define REQUIRE_REGISTRATION 0

#ifdef WIN32

#ifdef MSVC
#define HOSTTYPE "i386-win32-msvc"
#endif

#define WIN32_LEAN_AND_MEAN
#define INC_OLE2
#define MY_EOL "\r\n"
#define MY_SEP '\\'

#undef DISABLE_LOCKING
#define DISABLE_LOCKING 1

/**
#define S_IWOTH  0
#define S_IXOTH  0
**/
#define uid_t short
#define gid_t short

#define vsnprintf _vsnprintf
#ifndef HAVE_VSNPRINTF
#define HAVE_VSNPRINTF
#endif

#include <sys/types.h>
#include <windows.h>
#include <stdio.h> 
#include <largeint.h>
/** to avoid winsock.h redefining timeval **/
#define _SYS_SELECT_H	1
#define _TIMEVAL_DEFINED 1
#include <winsock.h>
#include <io.h>
#ifndef _pid_t
#define _pid_t pid_t
#endif
#include <process.h>
#include <errno.h>
#include <wchar.h>
#include <sys/types.h>
#include <malloc.h>

int   StartWinsock(void);

#else /** #ifdef WIN32 **/

#include <unistd.h>
#include <signal.h>
#include <sys/stat.h>
#define MY_EOL "\n"
#define MY_SEP '/'

#endif /** #ifdef WIN32 **/

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <time.h>

#define byteMark(a)   bytemark

#include "defines.h"
#include "client.h"
#include "cgi.h"
#include "hzml.h"

char  *my_fgets(char *str, size_t size, FILE *stream);

extern char *bytemark;
extern char *hazel_version;

#define MY_HOUR            3600
#define MY_DAY             86400

#define HAZEL_TIMEOUT_DEF  60
#define HAZEL_TIMEOUT_MIN  10
#define HAZEL_TIMEOUT_MAX  3600

#define HAZEL_TRAUMA_URL  "http://moo.netsville.com:7780/netsville/services/wwwhisper/trauma.cgi"
#define DEFAULT_HAZEL_TIMEOUT     60
#define MY_MAX_PATH               255
#define MY_SHELL_SPECIALS "&;|<>`"
#define MAX_LOCK_TRIES      20
#define LOCK_SLEEP_SECONDS  1

#ifndef SEEK_SET
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#endif

#ifndef min
#define min(a, b)   (((a) < (b)) ? (a) : (b))
#endif

#ifndef max
#define max(a, b)   (((a) > (b)) ? (a) : (b))
#endif

#define fn_safe(a)   (*(a) && (*(a) != '.') && (strstr((a), "..") == NULL))

void set_traps(void);
void trap_signal(int sig);
void set_alarm(int *seconds);

char *my_uname(void);
char *my_uname_sysname(void); /* emulates uname -s */
char *my_uname_nodename(void); /* emulates uname -n */
char *my_uname_release(void); /* emulates uname -r */
char *my_uname_version(void); /* emulates uname -v */
char *my_uname_machine(void); /* emulates uname -m */
char *my_uname_processor(void); /* emulates uname -p */
char *my_getcwd(void);
double my_clock(void);
void my_exit(int status);
const char *record_error(void);
char *my_strerror(int errnum);

#define FLOCK_UNLOCK 0
#define FLOCK_READ   1
#define FLOCK_WRITE  2
int fp_lock(FILE *fp, int locktype);
int fp_lock_debug(FILE *fp, int locktype, const char *fn);

char   *Hazel_getenv(const char *key);

int     fn_protect(const char *fn);
int     fn_protect_dir(const char *fn);
int     fn_delete(const char *fn);
int     fn_delete_r(const char *fn);
int     fn_rmdir(const char *fn);
int     fn_rename(const char *oldname, const char *newname);
bool_t  fn_exists(const char *fn, const char *mode);
bool_t  fn_touch(const char *fn);
int     fn_size(const char *fn);
int     fn_dir(const char *fn);
int     fn_setuid(const char *fn);
int     fn_world_writable(const char *fn);
int     fn_world_execable(const char *fn);
int     fn_user_execable(const char *fn);
char    *fn_copy(const char *fn, const char *dest_dir);
int     fn_mkdir(const char *fn, bool_t rxopen);
int     fn_make_executable(const char *fn, bool_t setuid);
FILE    *fopen_delayed(const char *fn, const char *mode, int secs);

Text   *fn_ls(const char *fn);

uid_t   fn_owner(const char *fn);
gid_t   fn_group(const char *fn);

time_t  fn_lastmod(const char *fn);

int     purge_user_files(void);
int 	wipe_cache_files(void);
int     purge_pending_orders(void);
int     purge_orders(void);

int     my_run_command(const char *cmdline, Text *input, Text *output, bool_t comment_wrap);
int     my_send_mail(Var *headers, Text *body);

#ifdef DISABLE_PLUGINS

#define init_plugins()         
#define poll_plugins(a, b)     PLUGIN_DISABLED
#define shutdown_plugins()     
#define render_HZML_plugin(a)  NULL
#define poll_plugin_versions() my_strdup("plugins disabled")

#else

int   init_plugins(void);
int   poll_plugins(const char *func, Var *parms);
void  shutdown_plugins(void);
char *render_HZML_plugin(TagDef *tag);
char *poll_plugin_versions(void);
Text *Hazel_fetch_plugin_pathnames(void);

#endif /* ifdef DISABLE_PLUGINS */

#endif
