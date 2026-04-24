
#ifndef CGI_H

#define CGI_H 1

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include <time.h>
#include <stdarg.h>

#include "defines.h"
#include "os.h"
#include "products.h"
#include "rules.h"
#include "hzml.h"
#include "text.h"

/* This probably should be an enum */
#define READ_COOKIE  0
#define BURN_COOKIE  1
#define NUKE_COOKIE  2

/* ASCII Record Separator */
#define MY_RS        30

/* MAX MIME RULE LINE LENGTH */
#define MAX_MIME_RULES_LINELEN    255

void    xprintf(char *format, ...);
void    xprintf404(char *format, ...);
void    fill_query(void);
void    scrub_query(void);
void    rewrite_multiple_input_values(void);
char   *Hazel_url_encode(const char *clear);
Var    *set_dict_shopper_safe(char *key, var_t type, ...);

char   *cookie_time(time_t seconds);

/* Reads in the Cookie HTTP field and parses it into DICT_COOKIES. */
/* Eventually, return number of cookies parsed.  Now, boolean if HTTP_COOKIE exists. */
int     digest_cookies(void);

void    get_mime_rules(void);
char   *get_mime_type(const char *fn);

int     is_secure_request(void);
bool_t  is_secure_action(const char *action);
bool_t  maybe_redirect_to_insecure(void);
bool_t  maybe_redirect_to_secure(void);
void    maybe_securify_url(void);

void    print_no_content(void);
void    print_redirection(const char *url);
char   *status_line(int code, const char *arg);
char   *window_target(const char *frame);

int     parse_passed_product_quantity(const char *skuid, const char *val);

#endif
