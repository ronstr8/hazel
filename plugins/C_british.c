
/*******************************************************************/
/***** H4 BritishImports.com Client Plugin *************************/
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

     return "2.000" " " __DATE__ " " __TIME__ " " __FILE__;

     /** 1.001: If ORDERS_DB_UPS begins with a /, use full path. **/
     /** 2.000: Modularized the write routine to accomodate writing
	 any number of extra files specifying config field and template. **/
}

/* const char *plugin_token(void) { return "members"; } */

/*******************************************************************/
/***** Hazel_login__Member Manipulations ***************************/
/*******************************************************************/


void C_british__write_order_details(const char *cfgname, const char *tmplfn)
{
     FILE       *fp;
     Text       *rendered;
     char       *tmp=NULL, *fn=NULL, *orders_fn=NULL;

     tmp = get_var_as_string(DICT_CONFIG, cfgname);
     if (!*tmp)
	  return;

     fn = get_template_pathname(tmplfn);
     if (!fn_exists(fn, "r")) {
	  hzerror("%s: %s does not exist", __FILE__, fn);
	  my_free(fn);

	  return;
     }

     if (strbeg(tmp, "/"))
	  orders_fn = my_strdup(tmp);
     else
	  orders_fn = dupsprintf("%s/%s", get_var_as_string(DICT_CONFIG,
							    "CAT_DIR"), tmp);

     rendered = render_HZML_Invoice(fn);
     my_free(fn);

     if ((fp = fopen(orders_fn, "a"))) {

	  fp_lock_debug(fp, FLOCK_WRITE, orders_fn);

	  text_fprint(fp, rendered);
	  free_text(rendered);

	  fp_lock_debug(fp, FLOCK_UNLOCK, orders_fn);
	  fclose(fp);

	  fn_protect(orders_fn);
     }
     else
	  hzerror("%s: failed to append %s", __FILE__, orders_fn);

     my_free(orders_fn);
}

int plugin_order_finished(Var *parms)
{

     C_british__write_order_details("ORDERS_DB_UPS", "order_format_ups.txt");
     C_british__write_order_details("ORDERS_DB_FEDEX",
				    "order_format_fedex.txt");

     return PLUGIN_PASS;
}
