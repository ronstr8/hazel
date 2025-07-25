
#include <stdio.h>
#include <string.h>

#include "defines.h"
#include "string.h"
#include "variables.h"
#include "store.h"
#include "search.h"

char *C_stewmac__canonicalize_SKUID(const char *skuid);

/* for testing purposes, gcc -o stewmac C_stewmac.c
int main(int argc, char **argv) { puts(C_stewmac__reformat_SKUID2(argv[1])); }
*/

/*
 * 20060512 meb: modded new_SearchQuery args to account for nonsearch_loop boolean (1.002)
 * 20060922 meb: allow for batch add of skuids and quantities (1.003)

                                                                                          */



const char *plugin_version(void) { return "1.003" " " __DATE__ " " __TIME__ " " __FILE__; }

int plugin_pre_action(Var *parms)
{
	Var         *p;
     char        *skuid, *skuid2, *spec, *qtyname, *allbadskus;
     char         badskubuf[MY_MAX_STRING+1];
     int          qty, curqty, matches;
     SearchQuery *query;


	skuid = get_var_as_string(DICT_INPUT, "SKUID");

	// if no single skuid, look for batch add skuids
	if (!*skuid) {
		badskubuf[0] = 0;
		for (p = DICT_INPUT->next; p; p = p->next) {
			if (stribeg(p->name, "BATCH_SKUID_")) {
				qtyname = dupsprintf("BATCH_QUANTITY_%s", p->name+12);

				skuid = get_var_as_string(DICT_INPUT, p->name);
				if (!*skuid) continue;
				skuid2 = C_stewmac__canonicalize_SKUID(skuid);
				qty = get_var_as_integer(DICT_INPUT, qtyname, 1);
				my_free(qtyname);

				spec = dupsprintf("+SKUID=%s", skuid2);
				query = new_SearchQuery(spec, 1, FALSE, TRUE);
				my_free(spec);

				matches = doSearch(query, FALSE);
				free_SearchQuery(query);

				// only add the product if it matches
				if (matches) {
					// include any existing items in the qty count
					curqty = 0;
					if ((curqty = get_selected_quantity(skuid2)) > 0) {
						qty = qty + curqty;
						set_selected_quantity(skuid2, qty);
					} else {
						set_selected_quantity(skuid2, qty);
					}
				} else {
					strncat(badskubuf, skuid2, MAX_SKU_LEN);
					strncat(badskubuf, ";", 1);
				}
			}
		}
		if (badskubuf[0]) {
			allbadskus = my_strdup(badskubuf);
			allbadskus = trimr(allbadskus, ';');
			speak_custom_message("INVALID_SKUID", "error", "Sorry, but these are not valid product codes: %s", TRUE, "%s", allbadskus, NULL);
			my_free(allbadskus);
		}

		return PLUGIN_PASS;
	}

     skuid2 = C_stewmac__canonicalize_SKUID(skuid);

     qty = get_var_as_integer(DICT_INPUT, "QTY", 1);

	// account for any items already in the cart
	curqty = 0;
	if ((curqty = get_selected_quantity(skuid2)) > 0) {
		qty = qty + curqty;
		set_selected_quantity(skuid2, qty);
	} else {
		set_selected_quantity(skuid2, qty);
	}

     spec = dupsprintf("+SKUID=%s", skuid2);
     query = new_SearchQuery(spec, 1, FALSE, TRUE);
     my_free(spec);

     matches = doSearch(query, FALSE);
     free_SearchQuery(query);

     if (!matches)
	  croak_custom_message("INVALID_SKUID", "error", "Sorry, but %s is not a valid product code.", TRUE, "%s", skuid2, NULL);
     my_free(skuid2);


     return PLUGIN_PASS;
}

char *C_stewmac__canonicalize_SKUID(const char *skuid)
{
     int   num;
     char *rest, *tmp;

	if (stribeg(skuid, "#"))
		skuid++;

     num = strtol(skuid, &rest, 10);
     if (rest) {
	  while ((*rest == '-') || isspace(*rest))
	       rest++;

	  for (tmp = rest; *tmp; tmp++)
	       *tmp = toupper(*tmp);
     }
     else {
	  rest = "";
     }

     return dupsprintf("%0.4d%s%s", num, *rest ? "-" : "", rest);
}

/*
char *C_stewmac__canonicalize_SKUID2(const char *skuid)
{
     int   num;
     char *rest, *str, *tmp;

     num = strtol(skuid, &rest, 10);
     str = (char *)malloc(strlen(skuid));

     if (!rest)
	  rest = "";

     while ((*rest == '-') || isspace(*rest))
	  rest++;

     for (tmp = rest; *tmp; tmp++)
	  *tmp = toupper(*tmp);

     sprintf(str, "\t%0.4d-%s", num, rest);
     return str;
}
*/

