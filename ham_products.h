
/*******************************************************************/
/***** Header file for ham_products.c ******************************/
/*******************************************************************/

#ifndef HAM_PRODUCTS_H
#define HAM_PRODUCTS_H

/*******************************************************************/
/***** Headers *****************************************************/
/*******************************************************************/

#include "ham.h"
#include "ham_sys.h"

/*******************************************************************/
/***** Declarations ************************************************/
/*******************************************************************/

char *HAM_products_read_products_file(void);
char *HAM_products_write_products_file(void);
int   HAM_products_check_valid_tab(const char *file);
int   HAM_products_check_valid_csv(const char *file);
List *HAM_products_find_all_fields(void);
char *HAM_products_get_product_fields(void);

int   HAM_products_insert_fp(FILE *fp_new, Var *newproduct,
     Var *setpairs, List *updated);
List *HAM_products_update(Var *newproduct, char **result, bool_t delete);
char *HAM_products_image_import(const char *fn);
char *HAM_products_import(const char *fn, const char *format, bool_t overwrite);
char *HAM_products_export(const char *fn_new, const char *format);

#endif
