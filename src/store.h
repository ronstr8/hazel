
#ifndef CONFIG_H

#define CONFIG_H 1

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#include "defines.h"
#include "cgi.h"
#include "os.h"

/* Hazel Script API Return Codes */

#define HAZEL_API_QUIT_WITH_SAVE      16385
#define HAZEL_API_QUIT_WITHOUT_SAVE   16386

#define CONFIG_FILENAME                  "hazel.config"
#define MAX_CONFIG_FILE_LINE_LEN          MY_MAX_STRING

char        *find_existing_config_fn(void);
char        *find_config(FILE **fp);

/* registration key definitions */
#define FULL_PRODUCT_LIMIT  1000000
#define BASE_PRODUCT_LIMIT  100
#define DEMO_PRODUCT_LIMIT  5

#define MAGIC_DAY         15999
#define MAGIC_TIME        1971022300
#define DEMO_TIME         MAGIC_TIME - 1

#define KEY_HARDGOODS  0
#define KEY_SOFTGOODS  1
#define KEY_SEARCH     2
#define KEY_OPTIONS    3
#define KEY_HARDGOODS_H3  4
#define KEY_SOFTGOODS_H3  5
#define KEY_PLUGIN  6

#define REG_ANY           1
#define REG_SOFTGOODS     2
#define REG_HARDGOODS     3
#define REG_CHECKOUT	  4

#define HZKEY_UNCHECKED   0
#define HZKEY_INVALID    -1
#define HZKEY_EXPIRED    -2
#define HZKEY_ERROR      -3
#define HZKEY_MISSING    -4
#define HZKEY_MISMATCH   -5
#define HZKEY_OK          1

struct KeyResult {
  int       type;

  char     *field;
  char     *seed;

  int       checked;
  char     *decrypted;

  int       sec_left;
  time_t    exp_date;
  int       products;

  char     *msg;
};

typedef struct KeyResult KeyResult;

const char  *describe_key_result(KeyResult *result);
void         free_key_result(KeyResult *kr);
KeyResult   *new_key_result(int type);
void         inspect_any_key(const char *serno, const char *key, KeyResult *result);

int     get_user_reap_threshold(void);
int     get_cookie_expire_period(void);
int     get_cart_cookie_expire_period(void);
int     get_pending_order_reap_threshold(void);

void    cgidie(char *format, ...);
void    cgidie404(char *format, ...);
void    cgimsg(char *format, ...);

void    logvprintf(char *fn, char *format, va_list ap);
void    hzerror(char *format, ...);
void    hzlog(char *format, ...);
void    hzdeprec(char *format, ...);

void    hzdebug(char *format, ...);

void    hzdebugst(char *format, ...);

void    write_session_log_line(int status);

int     get_timeout_seconds(void);

int     hazel_sort(const void *a, const void *b, int ascending);
bool_t  maybe_nag(void);
char   *registration_failed(int type);

int     product_limit(void);
int     is_unregistered_version(void);
time_t  trial_time_left(void);

#define verify_hardgoods_key(a)      verify_extended_key(KEY_HARDGOODS, (a))
#define verify_softgoods_key(a) verify_extended_key(KEY_SOFTGOODS, (a))
/** In H4, softgoods is included. **/
/** #define verify_softgoods_key(a) 1 **/

int     verify_search_key(KeyResult **kr);
int     verify_options_key(KeyResult **kr);

int     verify_extended_key(int type, KeyResult **kr);

void    actionSHOWREG(void);
void    explain_key_status(const char *desc, int exp);

char   *fill_config(void);
void    validate_config(void);


int     invalid_credit_card(char *cardnum);
int     invalid_credit_card_date(int exp_month, int exp_year);

const char *get_theme(void);
char   *get_theme_root(void);

char   *get_themed_pathname_only(const char *subdir, const char *fn);
char   *get_themed_pathname_or_default(const char *subdir, const char *fn);

char   *get_rules_pathname(const char *id);
char   *get_loops_pathname(const char *id);
char   *get_payment_methods_file_pathname(void);
char   *get_credit_types_file_pathname(void);
char   *get_shipping_methods_file_pathname(void);
char   *get_states_file_pathname(void);
char   *get_countries_file_pathname(void);
char   *get_template_pathname(const char *id);
char   *get_options_file_pathname(void);
char   *get_products_file_pathname(void);
char   *get_products_file_pathname_readonly(void);
char   *Hazel_get_pending_orders_path(const char *id);
char   *Hazel_get_trash_orders_path(const char *id);
char   *Hazel_get_orders_path(const char *id);
char   *Hazel_get_users_path(const char *id);

Text   *get_loop_text(char *src);

char   *get_servable_pathname(const char *fn);
bool_t  accept_template_filename(const char *fn);

void    write_script_data(int mode);
int     run_user_script(const char *script_name, const char *argstr,
		    Text *input, Text *output);
int     do_api_script(const char *script_name);
void    interpret_api_script_output(Text *output);

const char *v_cook_custom_message(const char *id, const char *def, bool_t hzml, va_list ap);
const char *cook_custom_message(const char *id, const char *def, bool_t hzml, ... );

void v_print_custom_message(const char *id, const char *def_template, const char *def_fmt, bool_t hzml, va_list ap);
void speak_custom_message(const char *id, const char *def_template, const char *def_fmt, bool_t hzml, ...);
void croak_custom_message(const char *id, const char *def_template, const char *def_fmt, bool_t hzml, ...);

#endif

