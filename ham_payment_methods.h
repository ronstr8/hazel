
/*******************************************************************/
/***** Header file for ham_payment_methods.c ***********************/
/*******************************************************************/

#ifndef HAM_PAYMENT_METHODS_H
#define HAM_PAYMENT_METHODS_H

#define MAX_PAYMENT_METHOD_FILE_LINE_LEN          MY_MAX_STRING

/*******************************************************************/
/***** Headers *****************************************************/
/*******************************************************************/

#include "ham.h"
#include "ham_sys.h"

/*******************************************************************/
/***** Declarations ************************************************/
/*******************************************************************/
char *HAM_payment_methods_read_payment_methods_file(void);
char *HAM_payment_methods_write_payment_methods_file(void);
List *HAM_payment_methods_update(Var *payment_method, char **result, bool_t delete);

#endif
