
/*******************************************************************/
/***** H4 Phil Zimmermann Client Plugin ****************************/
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

/*******************************************************************/
/***** Hazel Plugin Hooks ******************************************/
/*******************************************************************/


Var *C_zimmermann__enumerate_selected_vendors(void)
{
     char        *vendorid = NULL;
     Var         *v = NULL, *foundvendors = NULL, *productroot = NULL;

     fill_products(DICT_SELECTED);

     foundvendors = new_var(NULL);

     for (v = DICT_SELECTED->next; v; v = v->next) {
	  productroot = get_product_root(var_name(v));
	  if (!productroot)
	       continue;

	  vendorid = get_var_as_string(productroot, "VENDOR");
	  if (!*vendorid)
	       continue;

	  set_var(foundvendors, vendorid, TYPE_NULL);
     }

     return foundvendors;
}

void C_zimmermann__mail_vendor_invoices(void)
{
     char        *default_to = NULL;
     char        *shopper_email = NULL;
     char        *invoice_template_prefix = NULL;
     bool_t       default_encrypted = FALSE;
     char        *fn = NULL;
     Var         *foundvendors = NULL, *v = NULL;

     invoice_template_prefix = dupsprintf("%s/templates", get_theme_root());

     default_to = get_var_as_string(DICT_CONFIG, "STORE_EMAIL");

     shopper_email = get_var_as_string(DICT_SHOPPER, "BILL_EMAIL");
     if (!*shopper_email)
	  shopper_email = default_to;

     foundvendors = C_zimmermann__enumerate_selected_vendors();

     for (v = foundvendors->next; v; v = v->next) {
	  fn = dupsprintf("%s/vendor_invoice_%s.txt", invoice_template_prefix,
			  var_name(v));
	  mail_invoice(fn, default_to, shopper_email, default_encrypted);
	  my_free(fn);
     }

     nuke_var(foundvendors);
     my_free(invoice_template_prefix);

     return;
}

int plugin_order_finished(Var *parms)
{

     C_zimmermann__mail_vendor_invoices();

     return PLUGIN_PASS;
}
