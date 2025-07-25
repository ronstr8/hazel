
/*******************************************************************/
/***** Header for all HAM-related Files ****************************/
/*******************************************************************/

#ifndef HAM_H
#define HAM_H

/*******************************************************************/
/***** Headers *****************************************************/
/*******************************************************************/

#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>

#include "defines.h"
#include "version.h"
#include "os.h"
#include "cgi.h"
#include "store.h"
#include "hzml.h"
#include "products.h"
#include "softgoods.h"
#include "client.h"
#include "rules.h"
#include "search.h"
#include "http.h"

#include "ham_auth.h"
#include "ham_countries.h"
#include "ham_credit_types.h"
#include "ham_hzml.h"
#include "ham_install.h"
#include "ham_orders.h"
#include "ham_payment_methods.h"
#include "ham_products.h"
#include "ham_options.h"
#include "ham_shipping_methods.h"
#include "ham_states.h"
#include "ham_templates.h"
#include "ham_rules.h"
#include "ham_sys.h"
#include "ham_web.h"

/*******************************************************************/
/***** Stubs *******************************************************/
/*******************************************************************/

#define HAM_croak	croak_custom_message

/*******************************************************************/
/***** Globals *****************************************************/
/*******************************************************************/

extern struct Var   *DICT_ORDERS;

/*******************************************************************/
/***** Definitions *************************************************/
/*******************************************************************/

#define HAM_UID_INSTALL -1
#define HAM_UID_ADMIN    0
#define HAM_UID_NOBODY  -2

#define HAM_INSTALL_LOCKFILE "ham.lock"

#define HAM_UPDATE_REQUEST_HOST "hazel.netsville.com"
#define HAM_UPDATE_REQUEST_BASE_CAT "/WebUps/hazel-cat/"
#define HAM_UPDATE_REQUEST_BASE_DOC "/WebUps/hazel-doc/"
#define HAM_UPDATE_REQUEST_BASE_HAM "/WebUps/hazel-cat/HAM/"

#define HAM_UPDATE_REQUEST_CGI_HOST "hazel.netsville.com"
#define HAM_UPDATE_REQUEST_CGI_PATH "/WebUps/cgi-bin/"

#define HAZEL_TRIAL_REQUEST_HOST    "hazel.netsville.com"
#define HAZEL_TRIAL_REQUEST_PATH    "/cgi-bin/store/hamtrial.cgi"

#define HAM_CRYPT2_SEED "jZTymBJ9HMAOca8Gw2SLniKvVRqCNflts7bpPhUgW4d1zFIxeQo30kDX65uEYr"

/*******************************************************************/
/***** Declarations ************************************************/
/*******************************************************************/

int     write_file_from_textarea(const char *fn, char *textarea);
char   *HAM_export_line_tab(List *fieldnames, Var *item);
char   *HAM_export_line_csv(List *fieldnames, Var *item);

#endif
