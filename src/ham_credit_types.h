
/*******************************************************************/
/***** Header file for ham_credit_types.c ***********************/
/*******************************************************************/

#ifndef HAM_CREDIT_TYPES_H
#define HAM_CREDIT_TYPES_H

#define MAX_CREDIT_TYPE_FILE_LINE_LEN          MY_MAX_STRING

/*******************************************************************/
/***** Headers *****************************************************/
/*******************************************************************/

#include "ham.h"
#include "ham_sys.h"

/*******************************************************************/
/***** Declarations ************************************************/
/*******************************************************************/
char *HAM_credit_types_read_credit_types_file(void);
char *HAM_credit_types_write_credit_types_file(void);
List *HAM_credit_types_update(Var *credit_type, char **result, bool_t delete);

#endif
