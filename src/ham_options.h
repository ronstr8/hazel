
/*******************************************************************/
/***** Header file for ham_options.c *******************************/
/*******************************************************************/

#ifndef HAM_OPTIONS_H
#define HAM_OPTIONS_H

#define MAX_OPTION_FILE_LINE_LEN          MY_MAX_STRING

/*******************************************************************/
/***** Headers *****************************************************/
/*******************************************************************/

#include "ham.h"
#include "ham_sys.h"

/*******************************************************************/
/***** Declarations ************************************************/
/*******************************************************************/
char *HAM_options_read_options_file(void);
char *HAM_options_write_options_file(void);
List *HAM_options_update(Var *option, char **result, bool_t delete);
List *HAM_options_update_option_group(Var *optgroup, char **result, bool_t delete);

#endif
