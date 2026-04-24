
/*******************************************************************/
/***** Header file for ham_countries.c ***********************/
/*******************************************************************/

#ifndef HAM_COUNTRIES_H
#define HAM_COUNTRIES_H

#define MAX_COUNTRY_FILE_LINE_LEN          MY_MAX_STRING

/*******************************************************************/
/***** Headers *****************************************************/
/*******************************************************************/

#include "ham.h"
#include "ham_sys.h"

/*******************************************************************/
/***** Declarations ************************************************/
/*******************************************************************/
char *HAM_countries_read_countries_file(void);
char *HAM_countries_write_countries_file(void);
List *HAM_countries_update(Var *country, char **result, bool_t delete);

#endif
