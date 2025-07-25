
/*******************************************************************/
/***** Header file for ham_install.c *******************************/
/*******************************************************************/

#ifndef HAM_INSTALL_H
#define HAM_INSTALL_H

/*******************************************************************/
/***** Headers *****************************************************/
/*******************************************************************/

#include "ham.h"
#include "ham_auth.h"
#include "ham_sys.h"
#include "ham_web.h"

/*******************************************************************/
/***** Declarations ************************************************/
/*******************************************************************/

bool_t HAM_route_install_action(const char *action);
bool_t HAM_has_been_installed(void);
List *HAM_update_HAM(const char *local, bool_t overwrite);
List *HAM_update_hazel_cat(const char *local, bool_t overwrite);
List *HAM_update_cgi(const char *cgi, unsigned int version, bool_t overwrite);

#endif
