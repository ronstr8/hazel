
#ifndef PRODUCTS_H

#define PRODUCTS_H 1

#include <stdio.h>

#include "defines.h"
#include "cgi.h"
#include "rules.h"
#include "client.h"
#include "store.h"
#include "os.h"

/*******************************************************************/
/***** Definitions *************************************************/
/*******************************************************************/

#define MAX_SKU_LEN                 MY_MAX_TOKEN
#define MAX_PRODUCT_KEY_LEN         MY_MAX_TOKEN
#define MAX_PRODUCT_VAL_LEN         MY_MAX_STRING
#define MAX_PRODUCT_FILE_LINE_LEN   (MAX_PRODUCT_VAL_LEN + MAX_PRODUCT_KEY_LEN)
#define MAX_OPTION_FILE_LINE_LEN    MY_MAX_STRING

#define ALL_OPTIONS_FIELD           " ALL_OPTIONS"

#define MISSING_PRODUCT_TAG         "?MISSING"

#define OPTION_CODE_DELIMITER       '-'

/*
 * According to RFC 1738 the following chars are allowed in a URL
 * (not including alphanumeric):
         safe           = "$" | "-" | "_" | "." | "+"
         extra          = "!" | "*" | "'" | "(" | ")" | ","
         national       = "{" | "}" | "|" | "\" | "^" | "~" | "[" | "]" | "`"
         punctuation    = "<" | ">" | "#" | "%" | <">
 * The following chars are NOT allowed:
         reserved       = ";" | "/" | "?" | ":" | "@" | "&" | "="
 *
 * In addition to the above requirements Hazel reserves certain
 * characters including the plus sign (+), The angle bracket 
 * characters (<, >), the hash char (#), and the percent sign (%). 
 * The quote characters (", ', and `)  and the asterisk (*) 
 * are disallowed to prevent MySQL injection attacks. 
 * Hazel could theoretically allow spaces but she doesn't. 
 * 
 * Although dashes (-) are allowed, SKUIDs that contain a dash will 
 * still produce an error unless the option code delimiter is changed 
 * from the default. It must be set to one of the other valid SKUID chars.
 *
 * The pipe character (|) may also cause a error if the cart cookie
 * is enabled since it is the default SKUID delimiter. Similarly, the 
 * cart quantity delimiter is a carrot (^) by default which may cause
 * problems with SKUIDs that use that character. 
 */
#define SKUID_CHARS "$-_.!(),{}|\\^~[]"

/*******************************************************************/
/***** Declarations ************************************************/
/*******************************************************************/

void    fill_products(Var *requested);
int     fill_missing_products(Var *subset);
Var    *get_product_fp(FILE *fp);
void	unset_option_vals(void);
void	parse_option_vals(const char *line);
void    fill_options(void);
char   *get_option_group(char *code);

Var    *current_product(Var *sku);
Var    *set_current_product(Var *sku);
Var    *current_option(Var *opt);
Var    *set_current_option(Var *opt);
/* Var    *get_product_root(const char *sku); */

#define get_product_root(a) get_var_as_var(DICT_PRODUCTS, (a))

Var    *new_product(const char *sku);
Var    *new_or_existing_product(const char *sku);

long    get_selected_quantity(const char *sku);
void    set_selected_quantity(const char *sku, int q);

char   *get_selected_products_string(void);
int     get_selected_quantity_by_group(const char *group);

int     count_products(void);
void    sort_products(Var *v, const char *key, int ascending);

bool_t  is_valid_skuid(const char *sku);
char   *get_valid_skuid_chars(void);

char    get_option_code_delimiter(void);

#endif
