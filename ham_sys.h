
/*******************************************************************/
/***** Header file for ham_sys.c ***********************************/
/*******************************************************************/

#ifndef HAM_SYS_H
#define HAM_SYS_H

/*******************************************************************/
/***** Headers *****************************************************/
/*******************************************************************/

#include "ham.h"
#include "ham_auth.h"
#include "hazel.config.h"

/*******************************************************************/
/***** Definitions *************************************************/
/*******************************************************************/

#define HAM_USER_DELETED_PREFIX  "!!"

/*******************************************************************/
/***** Declarations ************************************************/
/*******************************************************************/

char *HAM_ensure_dir_exists(const char *path, bool_t openrx);
char *HAM_get_system_pathname(const char *fn);
char *HAM_get_user_pathname(int uid, const char *fn);

void  HAM_load_user_prefs(void);
void  HAM_save_user_prefs(void);

char *HAM_generate_backup_filename(const char *fn);

List *HAM_update_config(Var *newpairs, char **result);
Var  *HAM_load_config_field_help(const char *fieldname);

char *HAM_is_improperly_permed(void);

#endif
