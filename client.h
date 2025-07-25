
#ifndef CLIENT_H

#define CLIENT_H 1


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "defines.h"
#include "os.h"
#include "store.h"
#include "cgi.h"
#include "state.h"

/* Markers in user* files (and dossier files for members plugin), */
/* indicating the first and last DICT_SHOPPER records read from disk. */
#define FIRST_READ_CLIENT_FIELD  "_FIRST_READ_CLIENT_FIELD"
#define LAST_READ_CLIENT_FIELD   "_LAST_READ_CLIENT_FIELD"

#define MAX_CLIENT_ID_LEN        64

#define SECURE_COOKIE_SWITCH_TOKEN "secure"

/** These methods create and validate client-id **/
char *new_client_id(void);
char *new_client_id_md5(const char *);
char *is_invalid_client_id(const char *client);

int          client_exists(const char *id);
void         allocate_new_client(void);

bool_t       identify_client(void);
void         initialize_client(void);
void         set_client_http_data(void);

char        *read_history(void);
void         write_history(char *info);
void         save_previous_non_hazel_referer(void);
void         clear_previous_non_hazel_referer(void);
char        *previous_non_hazel_referer(void);
char        *referer_not_hazel(void);
char        *secondlevel_and_beyond(const char *uri);

bool_t       is_cmdline_action(void);

const char  *get_client_id(void);
const char  *get_client_id_string(void);

bool_t  preread_client(const char *client);
void    delete_preread_client(void);

Text   *read_client_raw(const char *client);
bool_t  read_client(void);
bool_t  read_client_from_id_into(const char *client,
				 Var *ns_shopper, Var *ns_selected);

void    write_client(void);
void    wipe_client(void);
void    wipe_client_region(const char *startkey, const char *endkey);
bool_t  maybe_delete_client(void);

void read_client_from_text(Text *lines, Var *ns_shopper, Var *ns_selected);
void write_client_to_text(Text *lines, bool_t foracookie);

void         burn_cookie(void);
bool_t       maybe_burn_cookie(void);

void         weed_selected(void);
void         nuke_selected(void);
void         nuke_shopper_dict(void);
void         nuke_userfile_client_data(void);

bool_t       ship_same_as_bill(void);

char        *get_http_user_id(void);

void   mail_invoice(const char *fn, const char *to_field, const char *reply_to_field, bool_t encrypt);  

void   save_invoice(void);
Text  *render_HZML_Invoice(const char *fn);

void   save_pending_order(void);

#define maybe_save_pending_order() save_pending_order()

const char *get_order_id(void);
void        maybe_set_order_id(void);
int         increment_order_id(void);

void forget_client(void);

char *remote_user_hash(void);

Text *process_email_template(Text *rendered, Var *headers,
			     bool_t delete_found_headers);

bool_t Hazel_writable_userfiles(void);

#endif
