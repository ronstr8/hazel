
/*******************************************************************/
/***** Header file for ham_auth.c **********************************/
/*******************************************************************/

#ifndef HAM_AUTH_H
#define HAM_AUTH_H

/*******************************************************************/
/***** Headers *****************************************************/
/*******************************************************************/

#include "ham.h"
#include "ham_sys.h"
#include "ham_web.h"

/*******************************************************************/
/***** Types  ******************************************************/
/*******************************************************************/

typedef struct HAM_Passwd_Entry HAM_Passwd_Entry;

struct HAM_Passwd_Entry {
     int      userid;
     char    *username;
     char    *password;
};

HAM_Passwd_Entry  *new_HAM_Passwd_Entry(void);
HAM_Passwd_Entry  *HAM_Passwd_Entry_deserialize(const char *line);
void               free_HAM_Passwd_Entry(HAM_Passwd_Entry  *entry);
/*******************************************************************/
/***** Declarations ************************************************/
/*******************************************************************/

void HAM_log_action_results(const char *action, List *values);
void HAM_log_action(const char *format, ...);

char    *HAM_install_lockfile_secret(void);
bool_t   HAM_install_lockfile_pass(void);
bool_t   HAM_install_lockfile_create(void);
bool_t   HAM_install_lockfile_exists(void);

char    *HAM_password_hash(const char *clear);
bool_t   HAM_password_matches(const char *clear, const char *obscured);
char    *HAM_random_password(size_t len);

HAM_Passwd_Entry  *HAM_get_passwd_entry(const char *username);
int                HAM_next_userid(void);
char *HAM_update_passwd_entry(HAM_Passwd_Entry *entry);
Text *HAM_get_passwd_lines(void);
char *HAM_purge_deleted_passwd_entries(void);

char *HAM_username_malformed(const char *username);
char *HAM_user_add(const char *username, const char *password, bool_t isgod);

int     HAM_attempt_login(const char *username, const char *password);
char   *HAM_cookie_bake(const char *username, const char *password);
char   *HAM_cookie_burn(void);
int     HAM_cookie_login(void);
bool_t  HAM_user_can(int uid, const char *action, const char *theme);
int     HAM_uid(void);
char   *HAM_challenge_user(const char *action, bool_t die);

bool_t  HAM_email_password(const char *username, const char *passclear);


#endif
