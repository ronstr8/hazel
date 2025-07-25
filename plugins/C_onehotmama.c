
/*******************************************************************/
/***** H4 OneHotMama.com Client Plugin *****************************/
/*******************************************************************/

#include <stdio.h>

#include "defines.h"
#include "string.h"
#include "variables.h"
#include "store.h"

/*******************************************************************/
/***** Local Definitions *******************************************/
/*******************************************************************/


/*******************************************************************/
/***** Local Macros ************************************************/
/*******************************************************************/


/*******************************************************************/
/***** Local Structures ********************************************/
/*******************************************************************/


/*******************************************************************/
/***** Local Declarations ******************************************/
/*******************************************************************/


/*******************************************************************/
/***** Plugin Version **********************************************/
/*******************************************************************/

const char *plugin_version(void) {
     return "0.900" " " __DATE__ " " __TIME__ " " __FILE__;
}

/* const char *plugin_token(void) { return "members"; } */

/*******************************************************************/
/***** Hazel_login__Member Manipulations ***************************/
/*******************************************************************/

void C_onehotmama__write_order_details(void)
{
     FILE       *fp;
     Text       *rendered;
     char       *tmp, *fn, *orders_fn;

     tmp = get_var_as_string(DICT_CONFIG, "ORDERS_DB_DETAILS");
     if (!*tmp)
	  return;

     orders_fn = dupsprintf("%s/%s",
			    get_var_as_string(DICT_CONFIG, "CAT_DIR"), tmp);

     fn = get_template_pathname("order_details.txt");
     rendered = render_HZML_Invoice(fn);
     my_free(fn);

     if (!(fp = fopen(orders_fn, "a")))
	  cgidie("Failed to open orders database (%s) for appending.",
		 orders_fn);

     fp_lock_debug(fp, FLOCK_WRITE, orders_fn);

     text_fprint(fp, rendered);
     free_text(rendered);

     fp_lock_debug(fp, FLOCK_UNLOCK, orders_fn);
     fclose(fp);

     fn_protect(orders_fn);
     my_free(orders_fn);
}

int plugin_order_finished(Var *parms)
{

     C_onehotmama__write_order_details();     

     return PLUGIN_PASS;
}
