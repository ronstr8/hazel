
/* Every plugin must include these header files. */
#include "defines.h"
#include "string.h"
#include "variables.h"

/* These are required for product-manipulating plugins. */
#include "products.h"

const char *plugin_version(void) { return "0.900" " " __DATE__ " " __TIME__ " " __FILE__; }


#define PDISCOUNT1 "0.75;HF003;HF004;HF007;HF008;HF016;HF017;HF026;HF029;HF030;HF031;HF033;HF034;HF036;HF057;HF065;HF066;HF070;CF041;CF051"
#define PPD1_PRICE "PPD1_PRICE"

int plugin_tweak_products(Var *parms)
{
     Var     *v, *product;
     char    *pdstr, *unoptioned, *discounted;
     double   discount, oldprice, newprice;

     pdstr = get_var_as_string(DICT_CONFIG, "PDISCOUNT1");
     if (!*pdstr)
	  return PLUGIN_PASS;

     /* Take first semicolon-delimited element as discount, put the */
     /* rest in discounted as list of SKUID to be discounted. */
     discount = strtod(pdstr, &discounted);

     for (v = DICT_PRODUCTS->next; v; v = v->next) {
	  product = var_as_var(v);
	  if (!product)
	       continue;

	  /* skip if we've already discounted this one */
	  if (get_var_as_boolean(product, PPD1_PRICE))
	       continue;

	  unoptioned = get_var_as_string(product, "UNOPTIONED_SKUID");
	  if (!*unoptioned)
	       unoptioned = var_name(v);

	  if (!striword(discounted, unoptioned))
	       continue;

	  oldprice = get_var_as_float(product, "PRICE", 0.00);
	  newprice = my_roundup(oldprice * discount);

	  set_var(product, "PRICE", TYPE_F, newprice);
	  set_var(product, PPD1_PRICE, TYPE_F, oldprice);
     }

     return PLUGIN_PASS;
}
