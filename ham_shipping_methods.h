
/*******************************************************************/
/***** Header file for ham_shipping_methods.c ***********************/
/*******************************************************************/

#ifndef HAM_SHIPPING_METHODS_H
#define HAM_SHIPPING_METHODS_H

#define MAX_SHIPPING_METHOD_FILE_LINE_LEN          MY_MAX_STRING

/*******************************************************************/
/***** Headers *****************************************************/
/*******************************************************************/

#include "ham.h"
#include "ham_sys.h"

/*******************************************************************/
/***** Declarations ************************************************/
/*******************************************************************/
char *HAM_shipping_methods_read_shipping_methods_file(void);
char *HAM_shipping_methods_write_shipping_methods_file(void);
List *HAM_shipping_methods_update(Var *shipping_method, char **result, bool_t delete);

#endif
