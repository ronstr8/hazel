/*******************************************************************/
/***** H4 Danscomp.com Client Plugin *******************************/
/*******************************************************************/

/* Standard headers */
#include <stdio.h>

/* Every plugin must include these header files. */
#include "defines.h"
#include "string.h"
#include "variables.h"

/* These are required for this particular plugin. */
#include "products.h"
#include "rules.h"
#include "store.h"


/*******************************************************************/
/***** Local Definitions *******************************************/
/*******************************************************************/

Var *DANSCOMP__UPSELLS = NULL;
Var *DANSCOMP__SPECIALS = NULL;

/*******************************************************************/
/***** Local Macros ************************************************/
/*******************************************************************/


/*******************************************************************/
/***** Local Structures ********************************************/
/*******************************************************************/


/*******************************************************************/
/***** Local Declarations ******************************************/
/*******************************************************************/

Var *C_danscomp__load_specials(void);
Var *C_danscomp__load_upsells(void);

/*******************************************************************/
/***** Plugin Version **********************************************/
/*******************************************************************/

const char *plugin_version(void)
{
	return "0.902" " " __DATE__ " " __TIME__ " " __FILE__;
/** 0.901 Fixed Hazel_datecmp calls to include exact date matches. **/
/** 0.902 Adjusted debugging to be less verbose
          Added abort if no BILL_CATCODE, to avoid checking and blocking
          further checks before it may have been loaded.
          Case-insensitized check for CATCODE.
**/
}

/*******************************************************************/
/***** Plugin Support Routines *************************************/
/*******************************************************************/


Var *C_danscomp__load_upsells(void)
{
	char         buffer[MY_MAX_STRING+1];
	Text        *rendered;
	TextString  *ts;
	List	    *elms;
	double       newprice;
	char        *p, *fn, *whatstr, *startdate, *enddate;
	Stream      *s;


	if (DANSCOMP__UPSELLS)
		return DANSCOMP__UPSELLS;

	fn = get_rules_pathname("upsell.rules");
	rendered = get_possibly_HZMLified_Rules(fn, TRUE);
	my_free(fn);

	if (!rendered)
		return NULL;

	DANSCOMP__UPSELLS = new_var(NULL);

	s = new_stream(64);
	for (ts = rendered->first; ts; ts = ts->next) {
		strncpy(buffer, ts->v, MY_MAX_STRING);
		buffer[MY_MAX_STRING] = 0;
		if ((p = strchr(buffer, '#')) != NULL)
			*p = MY_NULL_CHAR;
		trimr_ws(buffer);

		elms = Hazel_explode_into_list(buffer, ';', FALSE);
		if (Hazel_list_length(elms) < 4) {
			free_list(elms);
			continue;
		}
		
		whatstr   = value_as_string(list_fetch(elms, 0));
		newprice  = value_as_float(list_fetch(elms, 1), 0.00);
		startdate = value_as_string(list_fetch(elms, 2));
		enddate   = value_as_string(list_fetch(elms, 3));

		if ((Hazel_datecmp(startdate, NULL) <= 0) &&
				(Hazel_datecmp(enddate, NULL) >= 0)) {
			Var *what;

			what = new_var(whatstr);
			set_var(what, "SKUID", TYPE_STR, my_strdup(whatstr));
			set_var(what, "PRICE", TYPE_FLOAT, newprice);
			set_var(what, "ENDDATE", TYPE_STR, my_strdup(enddate));
			set_var(DANSCOMP__UPSELLS, whatstr, TYPE_VAR, what);

			stream_puts(s, whatstr); stream_putc(s, ';');
		}
		else
			hzdebug("%s: skipped %s start=>%d, end=>%d", __FILE__, whatstr, Hazel_datecmp(startdate, NULL), Hazel_datecmp(enddate, NULL));

		free_list(elms);
	}
	set_var(DICT_HAZEL, "DANSCOMP_UPSELLS", TYPE_STR, empty_stream(s));

	free_text(rendered);
	return DANSCOMP__UPSELLS;
}

Var *C_danscomp__load_specials(void)
{
	char         buffer[MY_MAX_STRING+1];
	Text        *rendered;
	TextString  *ts;
	List	    *elms;
	double       newprice;
	char        *catcode;
	char        *p, *fn, *whatstr, *startdate, *enddate, *promocode;
	Stream      *s;


	if (DANSCOMP__SPECIALS)
		return DANSCOMP__SPECIALS;

	/** No use loading if we don't have a CATCODE at all **/
	catcode = get_var_as_string(DICT_SHOPPER, "BILL_CATCODE");
	if (!*catcode)
		return NULL;

	fn = get_rules_pathname("specialpricing.rules");
	rendered = get_possibly_HZMLified_Rules(fn, TRUE);
	my_free(fn);

	if (!rendered)
		return NULL;

	DANSCOMP__SPECIALS = new_var(NULL);

	s = new_stream(64);
	for (ts = rendered->first; ts; ts = ts->next) {
		strncpy(buffer, ts->v, MY_MAX_STRING);
		buffer[MY_MAX_STRING] = 0;
		if ((p = strchr(buffer, '#')) != NULL)
			*p = MY_NULL_CHAR;
		trimr_ws(buffer);

		elms = Hazel_explode_into_list(buffer, ';', FALSE);
		if (Hazel_list_length(elms) < 5) {
			free_list(elms);
			continue;
		}
		
		promocode = value_as_string(list_fetch(elms, 0));
		whatstr   = value_as_string(list_fetch(elms, 3));

		if (!strisame(promocode, catcode)) {
			hzdebug("%s: %s wants %s; skipping", __FILE__, whatstr, promocode);
			free_list(elms);
			continue;
		}
		else
			hzdebug("%s: %s wants %s; %s gets what %s wants", __FILE__, whatstr, promocode, whatstr, whatstr);


		startdate = value_as_string(list_fetch(elms, 1));
		enddate   = value_as_string(list_fetch(elms, 2));
		newprice  = value_as_float(list_fetch(elms, 4), 0.00);

		if ((Hazel_datecmp(startdate, NULL) <= 0) &&
				(Hazel_datecmp(enddate, NULL) >= 0)) {
			Var *what;

			what = new_var(whatstr);
			set_var(what, "SKUID", TYPE_STR, my_strdup(whatstr));
			set_var(what, "PRICE", TYPE_FLOAT, newprice);
			set_var(what, "ENDDATE", TYPE_STR, my_strdup(enddate));
			set_var(DANSCOMP__SPECIALS, whatstr, TYPE_VAR, what);

			stream_puts(s, whatstr); stream_putc(s, ';');
			hzdebug("%s: added %s", __FILE__, whatstr, startdate, enddate);
		}
		else
			hzdebug("%s: skipped %s start=>%d, end=>%d", __FILE__, whatstr, Hazel_datecmp(startdate, NULL), Hazel_datecmp(enddate, NULL));

		free_list(elms);
	}
	set_var(DICT_HAZEL, "DANSCOMP_SPECIALS", TYPE_STR, empty_stream(s));

	free_text(rendered);
	return DANSCOMP__SPECIALS;
}


/*******************************************************************/
/***** Hazel Plugin Hooks ******************************************/
/*******************************************************************/

int plugin_init(Var *params)
{
	DANSCOMP__UPSELLS = NULL;
	DANSCOMP__SPECIALS = NULL;

	C_danscomp__load_specials();
	C_danscomp__load_upsells();

	return PLUGIN_PASS;
}

int plugin_tweak_products(Var *parms)
{
     Var        *v, *what, *product, *requested;
     char       *specialstr, *upsellstr, *eachsku, *unoptioned;
     char       *whatstr, *endmsg, *promomsg;
     double      newprice;


     requested = get_var_as_var(parms, "REQUESTED");
     if (!requested)
	     return PLUGIN_PASS;

     C_danscomp__load_specials();
     specialstr = get_var_as_string(DICT_HAZEL, "DANSCOMP_SPECIALS");
     C_danscomp__load_upsells();
     upsellstr = get_var_as_string(DICT_HAZEL, "DANSCOMP_UPSELLS");


     for (v = requested; v; v = v->next) {
	     eachsku = var_name(v);
	     product = get_product_root(eachsku);
	     if (!product)
		     continue;

	     if (get_var_as_boolean(product, "PRE_DANSPLUG_PRICE"))
		     continue;

	     unoptioned = get_var_as_string(product, "UNOPTIONED_SKUID");
	     if (!*unoptioned)
		     unoptioned = eachsku;

	     if (striword(specialstr, unoptioned))
		     what = get_var_as_var(DANSCOMP__SPECIALS, unoptioned);
	     else if (strword(upsellstr, unoptioned))
		     what = get_var_as_var(DANSCOMP__UPSELLS, unoptioned);
	     else
		     what = NULL;

	     if (!what)
		     continue;

	     whatstr = var_name(what);
	     hzdebug("%s: yay!  tweaking %s (%s, actually)", __FILE__, whatstr, eachsku);

	     newprice = get_var_as_float(what,  "PRICE", 0.00);
	     endmsg   = get_var_as_string(what, "ENDDATE");
	     promomsg = get_var_as_string(what, "NOTE");

	     set_var(product, "PRE_DANSPLUG_PRICE", TYPE_F,
			     get_var_as_float(product, "PRICE", 0.00));
	     set_var(product, "PRICE", TYPE_F, newprice);
	     set_var(product, "DANSPLUG_ENDDATE", TYPE_STR, my_strdup(endmsg));
	     set_var(product, "DANSPLUG_NOTE", TYPE_STR, my_strdup(promomsg));
     }

     return PLUGIN_PASS;
}

