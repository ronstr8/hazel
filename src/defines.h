#ifndef HZ_DEFINES_H

#define HZ_DEFINES_H 1

/* Global definitions required for all Hazel files. */

/* symbolically very large and very small numbers */
/* used to represent maximum input values for ranges */
#define HAZEL_MAXINT  2000000000
#define HAZEL_MININT -2000000000

/* Include definitions written by `configure'. */
#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "text.h"
#include "variables.h"

#define COOKIE_USERFILE_BASE      16

#ifdef DISABLE_LOCKING
#define FSTR_LOCK " nolock"
#else
#ifdef HAVE_FLOCK
#define FSTR_LOCK " flock"
#else
#define FSTR_LOCK " fcntl"
#endif
#endif

#ifdef DISABLE_PLUGINS
#define FSTR_PLUGINS " noplugs"
#else
#define FSTR_PLUGINS ""
#endif

#define FEATURES FSTR_LOCK FSTR_PLUGINS

void show_version(int web);
void Hazel_initialize(void);

extern char HZML_Tag_Open;
extern char HZML_Tag_Close;

extern int fast_fgets;
extern int flock_sleep_seconds;
extern int flock_max_tries;

extern struct Var *DICT_CONFIG;
extern struct Var *DICT_SHOPPER;
extern struct Var *DICT_SHOPPER_RAW;
extern struct Var *DICT_TOTALS;
extern struct Var *DICT_URL;
extern struct Var *DICT_ARGS;
extern struct Var *DICT_PRODUCTS;
extern struct Var *DICT_SELECTED;
extern struct Var *DICT_NOTES;
extern struct Var *DICT_FIELDS;
extern struct Var *DICT_MATCHES;
extern struct Var *DICT_NAMES;
extern struct Var *DICT_PICKUPS;
extern struct Var *DICT_MIMETYPES;
extern struct Var *DICT_OPTIONS;
extern struct Var *DICT_MESSAGES;
extern struct Var *DICT_CURRENCY;
extern struct Var *DICT_INPUT;
extern struct Var *DICT_COOKIES;
extern struct Var *DICT_TWEAKS;
extern struct Var *DICT_HAZEL;
extern struct Var *DICT_VARIABLES;
extern struct Var *DICT_MIVS;
extern struct Var *DICT_LOOPNAMES;
extern struct Var *DICT_PLUGINS;
extern struct Var *DICT_SHOPPER_PR;
extern struct Var *DICT_SELECTED_PR;
extern struct Var *DICT_CURRENT_ORDER;
extern struct Var *DICT_AISLE;

/********************************************************************/
/***** Custom Return Values *****************************************/
/********************************************************************/

/* Return CUSTOM_PASS if further custom or standard actions should be */
/* taken.  This can be returned even if the custom function performed */
/* actions itself. */
#define CUSTOM_PASS        -1001

/* Return CUSTOM_HANDLED if everything was handled by the custom */
/* function.  This is (as of 19981006) the only return value which */
/* "matters", in that it will prevent standard actions from taking */
/* place. For example, if CUSTOM_HANDLED is returned from */
/* custom_fill_products, the products file will not be consulted. */
#define CUSTOM_HANDLED     -1002

#define custom_order_finished() CUSTOM_PASS 
#define custom_fill_products(a) CUSTOM_PASS

/********************************************************************/
/***** Plugin Return Values *****************************************/
/********************************************************************/

#define PLUGIN_PASS        -1001
#define PLUGIN_HANDLED     -1002
#define PLUGIN_FAILED       1001
#define PLUGIN_UNSUPPORTED  1002
#define PLUGIN_NOPLUGINS    1003
#define PLUGIN_DISABLED     1004
#define PLUGIN_INIT_FAILED  1005

/********************************************************************/
/***** Other Defaults ***********************************************/
/********************************************************************/

#endif

