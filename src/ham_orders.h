#ifndef HAM_ORDERS_H

#define HAM_ORDERS_H

#include "ham.h"
#include "ham_sys.h"
#include "ham_web.h"
#include "products.h"
#include "os.h"

/*******************************************************************/
/***** Definitions *************************************************/
/*******************************************************************/

#define MAX_ORDER_FILE_LINE_LEN     MY_MAX_STRING

/*******************************************************************/
/***** Declarations ************************************************/
/*******************************************************************/

void  HAM_fill_orders(const char *oid);
char *HAM_orders_export(const char *fn_new, const char *format);
char *HAM_trash_order(const char *oid);
char *HAM_restore_order(const char *oid);
char *HAM_purge_deleted_orders(void);

#endif
