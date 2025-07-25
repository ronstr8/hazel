
/* Every plugin must include these header files. */
#include "defines.h"
#include "string.h"
#include "variables.h"

/* These are required for product-manipulating plugins. */
#include "products.h"
/* These are required for rulesy plugins. */
#include "rules.h"

const char *plugin_version(void) { return "1.002" " " __DATE__ " " __TIME__ " " __FILE__; }

int woe__parse_discount_sets(Var *sets);

int woe__get_selected_quantity_unoptioned(const char *skuid)
{
     Var  *v;
     int   q = 0;

     for (v = DICT_SELECTED; v; v = v->next)
	  if (striword(var_name(v), skuid))
	       q += var_as_integer(v, 0);

/*      hzdebug("woe__get_selected_quantity_unoptioned(%s) => %d;", skuid, q); */
     return q;
}

int plugin_tweak_products(Var *parms)
{
     static Var *sets;
     Var        *v, *v2, *set, *product;
     char       *skuidstr, *unoptioned;
     Text       *skuids;
     TextString *ts;
     int         breakpoint;
     double      breakprice;

     if (!sets) {
	  sets = new_var("[Group Discount Sets]");
	  if (!woe__parse_discount_sets(sets))
	       return PLUGIN_PASS;
     }

     for (v = sets->next; v; v = v->next) {
	  set = var_as_var(v);

	  skuidstr   = get_var_as_string(set, "SKUIDS");
	  breakpoint = get_var_as_integer(set, "BREAKPOINT", 0);
	  breakprice = get_var_as_float(set, "BREAKPRICE", 0.00);

/* 	  hzdebug("%s.skuids: %s", var_name(v), skuidstr); */
/* 	  hzdebug("%s.breakprice: %d", var_name(v), breakpoint); */
/* 	  hzdebug("%s.breakprice: %2.2f", var_name(v), breakprice); */

	  skuids = to_words(skuidstr, ';');

	  for (ts = skuids->first; ts; ts = ts->next)
	       breakpoint -= woe__get_selected_quantity_unoptioned(ts->v);

	  free_text(skuids);

	  if (breakpoint > 0)
	       continue;

	  for (v2 = DICT_SELECTED; v2; v2 = v2->next) {
	       product = get_product_root(var_name(v2));
	       if (!product)
		    continue;

	       unoptioned = get_var_as_string(product, "UNOPTIONED_SKUID");
	       if (!*unoptioned)
		    unoptioned = var_name(v2);

 	       hzdebug("C_woe:: %s unoptioned is %s;", var_name(v2), unoptioned);

	       if (!striword(skuidstr, unoptioned))
		    continue;

 	       hzdebug("C_woe:: %s gets breakprice %.2f;", var_name(v2), breakprice);
	       set_var(product, "PRICE", TYPE_F, breakprice);
	  }
     }

     return PLUGIN_PASS;
}


int woe__parse_discount_sets(Var *sets)
{
    char         buffer[MY_MAX_STRING+1];
    char        *fn, *dgroup;
    Var         *vgroup = NULL;
    ColonBlow    f;
    Text        *rendered;
    TextString  *ts;

    fn = get_rules_pathname("gdiscount.rules");
    rendered = get_possibly_HZMLified_Rules(fn, FALSE);
    my_free(fn);

    if (!rendered)
	return 0;

    for (ts = rendered->first; ts; ts = ts->next) {
	strncpy(buffer, ts->v, MY_MAX_STRING);
	buffer[MY_MAX_STRING] = 0;

	if (explode_colon(".", '#', buffer, &f))
	    continue;

	/* f.key is the discount group */
	/* f.val is the property:value pair */
	dgroup = UPPERCASE(f.key);
	vgroup = get_var_as_var(sets, dgroup);
	if (!vgroup)
	     set_var(sets, dgroup, TYPE_VAR, vgroup = new_var(dgroup));

	if (explode_colon(":", '#', f.val, &f))
	    continue;

	set_var(vgroup, UPPERCASE(f.key), TYPE_STR, my_strdup(f.val));
    }

    free_text(rendered);
    return 0;
}

/**

Egyptian.skuids:     AJ2173;AJ2153;AJ2183;AJ2193;AJ2163;AJ2203
Egyptian.breakpoint: 2
Egyptian.breakprice: 5.95

Reptiles.skuids:     AJ6413;AJ6423
Reptiles.breakpoint: 2
Reptiles.breakprice: 7.95

Fairies.skuids:      AH1232;AH1222;AH8982;AJ3352;AJ7852;AK3512;AK3502;AK3492
Fairies.breakpoint:  2
Fairies.breakprice:  15.95

Cobras.skuids:       AJ6413;AJ6423
Cobras.breakpoint:   2
Cobras.breakprice:   7.95

Tut.skuids:          AK1073;AK1063
Tut.breakpoint:      2
Tut.breakprice:      13.95


http://fazigu.org/~quinn/work/hazel/hazel.cgi?theme=ana&action=test&product_PG8532=1&product_PG8542=1&product_PG5792=1&product_PG5802=1
**/
