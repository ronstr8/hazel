
#ifndef STATE_H
#define STATE_H 1

#include "defines.h"
#include "os.h"
#include "client.h"

#define HAZEL_COOKIE_NAME "hazelcookie"
#define CART_COOKIE_NAME "hazelcart"
#define CART_COOKIE_DELIMITER '|'
#define CART_COOKIE_QUANTITY_DELIMITER '^'

/** State.c exposes only a few mechanisms, so that we can keep much of **/
/** the actual state-tracking encapsulated here.  The only entry point **/
/** to the state-detecting mechanism is via find_passed_client(). **/
char *find_passed_client(void);

/** The populate_url_namespace() function will encode a uid into the **/
/** PATH_INFO part of %HZU_MAIN, for propogation into other %HZU which **/
/** include the URL to Hazel. **/
void maybe_repopulate_url_namespace(void);
void populate_url_namespace(void);
void initialize_action_url(void);

/** 20081118 JFS - these functions are now called from validate_config() 
 ** in store.c one time at init and set global variables. */
/** 20090708 JFS - they're called directly again O(1) **/
char *get_hazel_cookie_name(void);
char *get_hazel_cart_cookie_name(void);
char  get_hazel_cart_cookie_delimiter(void);
char  get_hazel_cart_cookie_quantity_delimiter(void);
/** hazelcookie() encapsulates the `hazelcookie' format, while  **/
/** bake_multidomain_cookie() allows baking other cookies from  **/
/** within Hazel, accounting for alternative domains (ie. SSL.) **/
/** 20080117 meb - added hazelcartcookie(), like hazelcookie, but for cart cookie **/
char *hazelcookie(int action);
char *hazelcartcookie(int action);
char *bake_multidomain_cookie(const char *n, const char *v, const char *d);

/** These are stubs for the defunct addr.db ip/browser database. **/
#define maybe_untag_client()   FALSE
#define maybe_tag_client()     FALSE
#define untag_client()         1

/** Whether or not the given path info is intended to be a served page. **/
bool_t Hazel_is_servable_path_info(const char *path_info);

#endif /** STATE_H **/
