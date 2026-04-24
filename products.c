
#include "products.h"

/*******************************************************************/
/* Local Definitions ***********************************************/
/*******************************************************************/

typedef struct ProductLine ProductLine;

struct ProductLine {
    char  *key;
    char  *val;
};
int    get_product_line(FILE *fp, ProductLine *data, bool_t skuid);

#define PRODLINE_NOMATCH        0 /* no colon, no pair */
#define PRODLINE_NOMATCH_EOF   -1 /* EOF, stop reading (no match) */
#define PRODLINE_MATCH          2 /* found pair (value may be empty) */
#define PRODLINE_MATCH_SKUID    3 /* found SKUID */
#define PRODLINE_MATCH_EOF      1 /* EOF, stop reading (got a pair) */

void    maybe_hzmlify_products(Var *subset);

Var    *new_missing_product(const char *skuid);
Var    *new_optioned_product(const char *skuid);

int     grab_custom_products(char *script, Var *requested);
int     do_custom_products(Var *requested);
int     do_custom_products_tweak(Var *requested);
int     do_plugin_products(Var *requested);
int     do_plugin_products_tweak(Var *requested);

int     do_alt_products(Var *requested);
Var    *get_delimited_file_header(FILE *fp, char d);
Var    *import_delimited_product(char *s, Var *fields, const char *delim, const char *skuid_str);

bool_t  check_skuid_valid(const char *skuid, const char *valid_chars);

/* The scope of these offends my encapsulating sensibilities,  */
/* but it saves me the trouble of writing my own sort routine. */
Var *Current_SKUID_Context = NULL;

/*******************************************************************/
/* Product Routines  ***********************************************/
/*******************************************************************/

/* create a new product and add it to DICT_PRODUCTS */
Var *new_product(const char *skuid)
{
    Var  *new_product = NULL;

    new_product = new_var("SKUID");
    var_value_set(new_product, TYPE_STR, my_strdup(skuid));

    /*if (strstr(skuid, "0001")) hzdebug("setting %s to %p;", skuid, new_product);*/
    set_var(DICT_PRODUCTS, skuid, TYPE_VAR, new_product);

    return new_product;
}

Var *new_or_existing_product(const char *skuid)
{
    Var  *product = NULL;

    product = get_product_root(skuid);
    if (product != NULL)
	return product;

    /*if (strstr(skuid, "0001")) hzdebug("new_or_existing_product: %s", skuid);*/
    return new_product(skuid);
}

/*******************************************************************/
/* Product Information Gathering Routines  *************************/
/*******************************************************************/

void fill_products(Var *requested)
{
    FILE        *fp = NULL;
    char        *fn = NULL, *tmp_str = NULL, *r = NULL;
    Var         *subset = NULL, *root = NULL, *q = NULL;
    ProductLine  f;
    int          result = 0, found = 0, looking_for = 0;
    int          p_scanned = 0, p_allowed = 0;

    subset = new_var("[FILTERED_PRODUCTS]");

    result = verify_options_key(NULL);

    for (q = requested->next; q != NULL; q = q->next) {
	if (get_product_root(q->name))
	    continue;

	/* set subset entry to 0 when found, to signify "not wanted"  */
	set_var(subset, q->name, TYPE_NUM, 1);
	looking_for++;

	if (!result)
	    continue;

	r = strchr(q->name, get_option_code_delimiter());
	if (r == NULL)
	    continue;

	tmp_str = strdupuntil(q->name, r);
	if (!get_var(requested, tmp_str) && !get_product_root(tmp_str)) {
	    looking_for++;
	    set_var(subset, tmp_str, TYPE_NUM, 1);
	}
	my_free(tmp_str);
    }

    /* Go to fill_products_done for possible tweaking. Might as well,
     * since a double-tweak could likewise occur if fill_products is
     * called again with unfound products mixed with found ones.
     */
    if (!looking_for)
	 goto fill_products_done;

    /* hardcoded stuff such as tab-delimited files */
    if (do_alt_products(subset))
	goto fill_products_done;

    /* custom scripts, plugin modules */
    if (do_custom_products(subset))
	goto fill_products_done;

    /* the old-fashioned (file-based) way */
    fn = get_products_file_pathname_readonly();
    if (!(fp = fopen_delayed(fn, "r", 50)))
	cgidie("The products file (%s) could not be opened.", fn);
    my_free(fn);

    p_scanned = 0;
    p_allowed = product_limit();

    while (1) {
	result = get_product_line(fp, &f, root ? FALSE : TRUE);

	if (result == PRODLINE_NOMATCH)
	    continue;
	else if (result == PRODLINE_NOMATCH_EOF)
	    break;
	else if (result == PRODLINE_MATCH_SKUID) {
	    char   *skuid = NULL;

	    skuid = f.val;
	    if (p_scanned++ > p_allowed)
		cgidie("This catalog's license allows a maximum of %d products. \
Contact Netsville at 1.888.NETSVILLE for instructions on obtaining a license to \
add additional products.", p_allowed);

	    if (!is_valid_skuid(skuid))
	        cgidie("Hazel has encountered an invalid SKUID (\"%s\")", skuid);

	    if (!get_var_as_boolean(subset, skuid)) {
		if (found >= looking_for)
		    break;
		else
		    root = NULL;
	    } else {
		root = new_product(skuid);

		set_var(subset, skuid, TYPE_NUM, 0);
		set_var(root, "QUANTITY", TYPE_NUM, get_selected_quantity(skuid));

		found++;
	    }
	} else if (root != NULL) {
	    if (*f.val)
		set_var(root, f.key, TYPE_STR, my_strdup(f.val));
	    else
		set_var(root, f.key, TYPE_NULL);
	}

	if (result == PRODLINE_MATCH_EOF)
	    break;
    }

    if (fp)
	fclose(fp);

fill_products_done:
    /* Build optioned products and insert dummy info for missing ones.
     * This we only do for the filtered subset, since some of those
     * may not have been found. */
    (void)fill_missing_products(subset);

    if (!get_var_as_boolean(DICT_TWEAKS, "FILL_PRODUCTS_RAW")) {
	 /* The next two we do for the entire requested set (not just the
	  * filtered subset) as the requested list may have come from
	  * get_product_fp, in which case we have raw product info, but
	  * possibly not tweaks and so forth. Maybe should add a
	  * _NEEDS_TWEAKED special field to those products, or the
	  * reverse for those which have already been tweaked? */

	 /* See if some script wants to edit the product data. Useful for
	  * adjusting product prices without resorting to sometimes
	  * confusing custom discount acrobatics. */
	 do_custom_products_tweak(requested);

	 /* Possibly HZML-render product fields. */
	 maybe_hzmlify_products(requested);
    }

    nuke_var(subset);
}

void maybe_hzmlify_products(Var *subset)
{
     char        *s = NULL, *hzmlified = NULL;
     Var         *q = NULL, *p = NULL, *wurrent = NULL;
     Text        *fields = NULL;
     TextString  *ws = NULL;

     s = get_var_as_string(DICT_CONFIG, "HZML_PRODUCT_FIELDS");
     if (!*s)
        return;

     UPPERCASE(s);

     fields = to_words(s, ';');
     if (!fields->first) {
	  free_text(fields);
	  return;
     }

     for (q = subset->next; q; q = q->next) {
	  p = get_product_root(q->name);
	  if (!p)
	       continue;

	  wurrent = current_product(NULL);
	  set_current_product(p);

	  for (ws = fields->first; ws; ws = ws->next) {
	       hzmlified = render_HZML_String(get_var_as_string(p, ws->v));
	       set_var(p, ws->v, TYPE_STR, hzmlified);
	  }

	  set_current_product(wurrent);
     }

     free_text(fields);
}

Var *get_product_fp(FILE *fp)
{
    char        *skuid;
    Var         *root;
    ProductLine  f;
    int          result = 0;

    /** This routine reads in a single product from an open FILE which
	is expected to be positioned at the beginning of an SKUID record.

	It was created for use by the search engine to avoid multiple
	product file reads to fetch matching SKUID data.
    */

    result = get_product_line(fp, &f, TRUE);
    if (result != PRODLINE_MATCH_SKUID)
	return NULL;

    skuid = f.val;

    if (get_product_root(skuid))
	 return NULL;

/*     if (strstr(skuid, "0001")) hzdebug("get_product_fp: %s", skuid); */
    root = new_product(skuid);
    set_var(root, "SKUID",    TYPE_STR, my_strdup(skuid));
    set_var(root, "QUANTITY", TYPE_NUM, get_selected_quantity(skuid));

    while (1) {
	result = get_product_line(fp, &f, FALSE);
	if (result == PRODLINE_NOMATCH)
	    continue;
	else if (result == PRODLINE_NOMATCH_EOF)
	    break;
	else if (result == PRODLINE_MATCH_SKUID)
	    break;



	if (*f.val)
	    set_var(root, f.key, TYPE_STR, my_strdup(f.val));
	else
	    set_var(root, f.key, TYPE_NULL);

	if (result == PRODLINE_MATCH_EOF)
	    break;
    }

    return root;
}

Var *new_missing_product(const char *skuid)
{
    Var         *root;
    static char *skunf_msg = NULL;

    if (skunf_msg == NULL) {
	Var   *q;
	char  *def_msg;

	if ((q = get_var(DICT_CONFIG, "MISSING_SKUID_MSG")) != NULL) {
	    def_msg = var_as_string(q);

	    hzdeprec("deprecated: MISSING_SKUID_MSG config field; use MISSING_SKUID field in custom.rules instead.");
	} else {
	    def_msg = "Missing SKUID %s";
	}

	skunf_msg = my_strdup(cook_custom_message("MISSING_SKUID", def_msg, FALSE, NULL));
    }

    if (strstr(skuid, "0001")) {
        hzdebug("new_missing_product: %s", skuid);
    }
    root = new_product(skuid);

    set_var(root, "NAME", TYPE_STR, strsub(skunf_msg, "%s", skuid));
    set_var(root, "PRICE", TYPE_F, 0.00);
    set_var(root, "QUANTITY", TYPE_INT, 0);
    set_var(root, MISSING_PRODUCT_TAG, TYPE_INT, 1);

    /* Missing SKUID debug:  Show contents of DICT_SELECTED and DICT_SHOPPER when 'Missing SKUID' occurs
     * (meb: 12/25/2007)                                                                                 */
    if (get_var_as_integer(DICT_CONFIG, "MISSING_SKUID_DEBUG", 0) > 0) {
        Var   *p = NULL;
        char  *pstr = NULL, *tmp = NULL;
        long   q = 0;
        hzdebug("--START OF MISSING SKUID DEBUG--");
        hzdebug("Selected Products:");
        for (p = DICT_SELECTED->next; p; p = p->next) {
            q = var_as_integer(p, 0);
            hzdebug("\tskuid: [%s] qty: [%ld]", p->name, q);
        }
        hzdebug("Userfile Variables:");
        for (p = DICT_SHOPPER->next; p; p = p->next) {
            pstr = var_as_string(p);
            tmp  = my_strdup(pstr);
            hzdebug("\tname: [%s] value: [%s]", p->name, escape_nl(tmp));
            my_free(tmp);
        }
        hzdebug("--END OF MISSING SKUID DEBUG--%s", MY_EOL);
    }

    return root;
}

/* 
 * For any products with SKUID info not found in the
 * products list, check if it is a valid optioned 
 * product and add it, otherwise do nothing but 
 * increment the found_messing count and return. 
 * 
 * Return 0 if no missing products were found
 * else return the number of missing products found.
 */
int fill_missing_products(Var *subset)
{
    Var *q = NULL, *p = NULL;
    int  valid_options_key = 0;
    int  found_missing = 0;

    valid_options_key = verify_options_key(NULL);

    for (q = subset->next; q != NULL; q = q->next) {
        if (get_product_root(q->name) != NULL)
            continue;

        found_missing += 1;
	if (valid_options_key && ((p = new_optioned_product(q->name)) != NULL))
	    set_var(p, "QUANTITY", TYPE_NUM, get_selected_quantity(q->name));
        /* jfs 20081126 - Don't add a dummy product, just do nothing */
        /*else
	    new_missing_product(q->name);*/
    }

    return found_missing;
}

/*******************************************************************/
/* Optioned Product Routines ***************************************/
/*******************************************************************/

/*
#define get_option_price(a) get_var_as_float(DICT_OPTIONS, (a), 0.0)
#define get_option_desc(a)  get_var_as_string(DICT_OPTIONS, (a), 0.0)
*/

/* 
 * Gets the option code delimiter. Default (-) defined in products.h
 * Relaxed the restriction that the option code delimiter must be a
 * valid SKUID char.
 *
 * Returns the option code delimiter char.
 */
char get_option_code_delimiter(void)
{
    char *option_code_delimiter;
    
    option_code_delimiter = get_var_as_string(DICT_CONFIG, "OPTION_CODE_DELIMITER");
    if (*option_code_delimiter && strlen(option_code_delimiter) == 1)
         return *option_code_delimiter;

    return OPTION_CODE_DELIMITER;
}

void unset_option_vals(void)
{
	unset_var(DICT_HAZEL, "OPTGROUP");
	unset_var(DICT_HAZEL, "CODE");
	unset_var(DICT_HAZEL, "PRICEMOD");
	unset_var(DICT_HAZEL, "WEIGHTMOD");
	unset_var(DICT_HAZEL, "DESC");
}

void parse_option_vals(const char *line)
{
	char *pricemod=NULL, *weightmod=NULL, *desc=NULL;
        char *p=NULL;

        /* "+1.2;x2.0@option desc" =>  "+1.2"(pricemod) "x2.0"(weightmod) "option desc"(desc) */
        if ((p = strchr(line, '@')) != NULL) {
                desc = trim_ws(strdupuntil(p+1, strchr(line, '\0')));
		set_var(DICT_HAZEL, "DESC", TYPE_STR, my_strdup(desc));
        } else {
		unset_var(DICT_HAZEL, "DESC");
	}
	
        if ((p = strchr(line, ';')) != NULL && strchr(line, '@') != NULL) {
	        weightmod = trim_ws(strdupuntil(p+1, strchr(line, '@')));
		set_var(DICT_HAZEL, "WEIGHTMOD", TYPE_STR, my_strdup(weightmod));
        } else {
		unset_var(DICT_HAZEL, "WEIGHTMOD");
	}
	
        if ((p = strchr(line, ';')) != NULL && strchr(line, '@') != NULL) {
		pricemod = strdupuntil(line, p);
		set_var(DICT_HAZEL, "PRICEMOD", TYPE_STR, my_strdup(pricemod));
        } else if ((p = strchr(line, '@')) != NULL) {
		pricemod = strdupuntil(line, p);
		set_var(DICT_HAZEL, "PRICEMOD", TYPE_STR, my_strdup(pricemod));
	} else {
		unset_var(DICT_HAZEL, "PRICEMOD");
	}
}

bool_t is_single_named_option_loaded(char *option_name, char *group_name) {
    Text        *words, *poptions;
    TextString  *ts, *gstr;
    double       base_price, opt_pct, opt_pct_aft = 1.00, opt_flat, new_price;
    double       base_weight, opt_weight_flat, opt_weight_pct;
    double       opt_weight_pct_aft, new_weight;
    char        *d, *r, *tmp_str, *base_skuid, *ostr;
    char        *oinfo, *price_str, *weight_str, *suffix_ptr;
    Var         *root, *base_info, *option_group, *gvar;
    int          total_odescs = 0;
    bool_t       missing_options = TRUE;

    if (group_name == NULL) {
        group_name = ALL_OPTIONS_FIELD;
    }

    option_group = get_var_as_var(DICT_OPTIONS, group_name);

    if (option_group == NULL) {
	    return FALSE;
    }

    oinfo = get_var_as_string(option_group, ts->v);

    return (oinfo != NULL) && *oinfo;
}

void fill_options_by_name(Text *option_names) {
    Stream      *odesc;
    Text        *words, *poptions;
    TextString  *ts, *gstr;
    double       base_price, opt_pct, opt_pct_aft = 1.00, opt_flat, new_price;
    double       base_weight, opt_weight_flat, opt_weight_pct;
    double       opt_weight_pct_aft, new_weight;
    char        *d, *r, *tmp_str, *base_skuid, *ostr;
    char        *oinfo, *price_str, *weight_str, *suffix_ptr;
    Var         *root, *base_info, *option_group, *gvar;
    int          total_odescs = 0;
    bool_t       missing_options = TRUE;

    for (ts = ts->next; ts != NULL; ts = ts->next) {
        oinfo = NULL;

        if (poptions != NULL) {
            for (gstr = poptions->first; gstr != NULL; gstr = gstr->next) {
                gvar = get_var_as_var(DICT_OPTIONS, gstr->v);
                if (gvar == NULL) {
                    continue;
                }
                else if (*(oinfo = get_var_as_string(gvar, ts->v))) {
                    break;
                }
            }
        }
        else {
            oinfo = get_var_as_string(option_group, ts->v);

            if ((oinfo == NULL) || !*oinfo) {
                missing_options = TRUE;
                break;
            }
        }
    }
}

void fill_options(void)
{
    FILE          *fp;
    char           buffer[MY_MAX_STRING+1];
    char          *tmp_str, *r;
    Var           *default_group, *current_group;
    ColonBlow      f;
    static bool_t  loaded = FALSE;

    if (loaded)
	return;

    if (poll_plugins("plugin_read_options", NULL) == PLUGIN_HANDLED) {
	loaded = TRUE;
	return;
    }

    fp = fopen(get_options_file_pathname(), "r");
    if (fp == NULL)
	return;

    default_group = new_var(ALL_OPTIONS_FIELD);
    current_group = default_group;
    set_var(DICT_OPTIONS, ALL_OPTIONS_FIELD, TYPE_VAR, current_group);

    while (my_fgets(buffer, MY_MAX_STRING, fp)) {
	if ((buffer[0] == '[') && (r = strrchr(buffer, ']'))) {
	    if (buffer[1] != '/') {
		tmp_str = UPPERCASE(strdupuntil(buffer+1, r));
		current_group = new_var(tmp_str);
		set_var(DICT_OPTIONS, tmp_str, TYPE_VAR, current_group);
		my_free(tmp_str);
	    } else {
		current_group = default_group;
	    }

	    continue;
	}

	if (explode_colon(":", '#', buffer, &f))
	    continue;

	set_var(default_group, f.key, TYPE_STR, my_strdup(f.val));

	if (current_group != default_group)
	    set_var(current_group, f.key, TYPE_STR, my_strdup(f.val));
    }
    
    fclose(fp);
    loaded = TRUE;
}


/*
* Take a passed in option code and return its corresponding option group
* or a blank string if no group is found.
*
* return NULL on error.
*/
char *get_option_group(char *code)
{
	FILE       *fp = NULL;
    char       *group = NULL, *fn = NULL, *buffer = NULL, *r = NULL;
	bool_t      gotone = FALSE;
	ColonBlow   f;

	fn = get_options_file_pathname();

	buffer = stralloc(MAX_OPTION_FILE_LINE_LEN);
	if (!buffer) {
	        my_free(fn);
		return NULL;
	} else if (!(fp = fopen(fn, "r"))) {
	        my_free(fn);
	        my_free(buffer);
		return NULL;
	}

	while (my_fgets(buffer, MAX_OPTION_FILE_LINE_LEN, fp)) {
		if ((buffer[0] == '[') && (r = strrchr(buffer, ']')) && (buffer[1] != '/')) {
			group = UPPERCASE(strdupuntil(buffer+1, r));
		}
		explode_colon(":", '#', buffer, &f);
		if (strisame(f.key, code)) {
			gotone = TRUE;
			break;
		}
	}
	fclose(fp);

	set_var(DICT_HAZEL, "OPTGROUP", TYPE_STR, group);

	return gotone ? group : "";
}

Var *new_optioned_product(const char *skuid)
{
    Stream      *odesc;
    Text        *words, *poptions;
    TextString  *ts, *gstr;
    double       base_price, opt_pct, opt_pct_aft = 1.00, opt_flat, new_price;
    double       base_weight, opt_weight_flat, opt_weight_pct;
    double       opt_weight_pct_aft, new_weight;
    char        *d, *r, *tmp_str, *base_skuid, *ostr;
    char        *oinfo, *price_str, *weight_str, *suffix_ptr;
    Var         *root, *base_info, *option_group, *gvar;
    int          total_odescs = 0;
    bool_t       missing_options = TRUE;

   
    if ((suffix_ptr = strchr(skuid, get_option_code_delimiter())) == NULL)
	return NULL;

    words = to_words(skuid, get_option_code_delimiter());
    ts = words->first;

    if (ts == NULL) {
	free_text(words);
	return NULL;
    }

    base_skuid = ts->v;
    base_info  = get_product_root(base_skuid);

    if (base_info == NULL) {
	free_text(words);
	return NULL;
    }

    fill_options();

    option_group = get_var_as_var(DICT_OPTIONS, ALL_OPTIONS_FIELD);
    if (option_group == NULL) {
	/* no options loaded, die */
	free_text(words);
	return NULL;
    }

    /*****************************************************************/
    /***** Support for name conflicts. *******************************/
    /*****************************************************************/

    tmp_str = UPPERCASE(get_var_as_string(base_info, "OPTIONS"));
    if (*tmp_str)
	poptions = to_words(tmp_str, ';');
    else
	poptions = NULL;

    /*****************************************************************/
    /***** End *******************************************************/
    /*****************************************************************/

    odesc = new_stream(0);
    total_odescs = 0;

    base_price  = get_var_as_float(base_info, "PRICE", 0.00);
    base_weight = get_var_as_float(base_info, "WEIGHT", 0.00);

    opt_pct = 0.00;
    opt_pct_aft = 1.00;
    opt_flat = 0;
    opt_weight_pct = 0.00;
    opt_weight_pct_aft = 1.00;
    opt_weight_flat = 0;

    for (ts = ts->next; ts != NULL; ts = ts->next) {
	oinfo = NULL;

	if (poptions != NULL) {
	    for (gstr = poptions->first; gstr != NULL; gstr = gstr->next) {
		gvar = get_var_as_var(DICT_OPTIONS, gstr->v);
		if (gvar == NULL) {
		    continue;
		}
		else if (*(oinfo = get_var_as_string(gvar, ts->v))) {
		    break;
		}
	    }
	}
	else
	    oinfo = get_var_as_string(option_group, ts->v);

	if ((oinfo == NULL) || !*oinfo) {
	    missing_options = TRUE;
	    break;
	}

	missing_options = FALSE;

	/* Make a mutable copy of the options info. */
	tmp_str = my_strdup(oinfo);

	/* Grab and append any description. */
	if ((d = strchr(tmp_str, '@')) != NULL) {
	    if (total_odescs++)
		stream_printf(odesc, ", %s", triml_ws(d+1));
	    else
		stream_puts(odesc, triml_ws(d+1));
		
	    /* Snip it off. */
	    *d = 0;
	}

	if ((r = strchr(tmp_str, ';')) != NULL) {
	    *r = 0;
	    weight_str = trim_ws(r+1);
	    price_str = trim_ws(tmp_str);
	}
	else {
	    price_str = trim_ws(tmp_str);
	    weight_str = NULL;
	}

	switch (*price_str) {
	case 'x':
	case 'X':
	    opt_pct  += atof(triml_ws(price_str + 1));
	    break;

	case '*':
	    opt_pct_aft *= atof(triml_ws(price_str + 1));
	    break;

	case '-':
	    opt_flat -= atof(triml_ws(price_str + 1));
	    break;

	case '+':
	    opt_flat += atof(triml_ws(price_str + 1));
	    break;

	default:
	    opt_flat += atof(price_str);
	    break;
	}

	if (weight_str != NULL) {
	    switch (*weight_str) {
	    case 'x':
	    case 'X':
		opt_weight_pct  += atof(triml_ws(weight_str + 1));
		break;

	    case '*':
		opt_weight_pct_aft *= atof(triml_ws(weight_str + 1));
		break;
	    case '-':
		opt_weight_flat -= atof(triml_ws(weight_str + 1));
		break;
	    case '+':
		opt_weight_flat += atof(triml_ws(weight_str + 1));
		break;
	    default:
		opt_weight_flat += atof(weight_str);
		break;
	    }
	}

	/* Free the scratch copy. */
	my_free(tmp_str);
    }

    if (missing_options) {
	free_text(words);
	free_stream(odesc);

	return NULL;
    }


/*     if (strstr(skuid, "0001")) hzdebug("new_optioned_product: %s", skuid); */
    root  = new_product(skuid);
    copy_var(base_info, root, TRUE);

    /* Set this for proper price calculation later. */

    set_var(root, "_OPT_BASE_PRICE", TYPE_F, base_price);
    set_var(root, "_OPT_PCT", TYPE_F, opt_pct);
    set_var(root, "_OPT_PCT_AFT", TYPE_F, opt_pct_aft);
    set_var(root, "_OPT_FLAT", TYPE_F, opt_flat);

    /* do the price */
    if (opt_pct)
	new_price = my_roundup(base_price * opt_pct);
    else
	new_price = base_price;
    new_price += opt_flat;

    if (opt_pct_aft)
	new_price = my_roundup(new_price * opt_pct_aft);

    if (new_price < 0.00)
	new_price = base_price;

    /* do the weight */
    if (opt_weight_pct)
	new_weight = my_roundup(base_weight * opt_weight_pct);
    else
	new_weight = base_weight;
    new_weight += opt_weight_flat;

    if (opt_weight_pct_aft)
	new_weight = my_roundup(new_weight * opt_weight_pct_aft);
    if (new_weight < 0.00)
	new_weight = base_weight;

    /* Save the unoptioned attributes. */
    set_var(root, "UNOPTIONED_SKUID", TYPE_STR, my_strdup(get_var_as_string(base_info, "SKUID")));
    set_var(root, "UNOPTIONED_NAME", TYPE_STR, my_strdup(get_var_as_string(root, "NAME")));
    set_var(root, "UNOPTIONED_PRICE", TYPE_STR, my_strdup(get_var_as_string(root, "PRICE")));
    set_var(root, "UNOPTIONED_WEIGHT", TYPE_STR, my_strdup(get_var_as_string(root, "WEIGHT")));
    set_var(root, "OPTIONED_SUFFIX", TYPE_STR, my_strdup(suffix_ptr+1));


    /* Defile them! */
    set_var(root, "PRICE", TYPE_F, new_price);
    set_var(root, "WEIGHT", TYPE_F, new_weight);
    set_var(root, "QUANTITY", TYPE_NUM, get_selected_quantity(skuid));

    /* Stringify the optioned description and store it as OPTION_NOTES on */
    /* the new product. */
    ostr = empty_stream(odesc);
    set_var(root, "OPTIONED_NOTES", TYPE_STR, my_strdup(ostr));

    /* Mutate the name unless VIRGIN_OPTIONED_NAMES is true. */
    if (!get_var_as_boolean(DICT_CONFIG, "VIRGIN_OPTIONED_NAMES")) {
	tmp_str = dupsprintf("%s (%s)", get_var_as_string(root, "NAME"), ostr);
	set_var(root, "NAME", TYPE_STR, tmp_str);
    }

    my_free(ostr);
    free_text(words);

    return root;
}

/*******************************************************************/
/* Product Information Accessors ***********************************/
/*******************************************************************/

/*
Var *get_product_root(const char *skuid)
{
     return get_var_as_var(DICT_PRODUCTS, skuid);
}
*/

Var *current_product(Var *skuid)
{
    extern Var *Current_SKUID_Context;

    if (skuid != NULL)
	return set_current_product(skuid);

    return Current_SKUID_Context;
}


Var *set_current_product(Var *skuid)
{
    extern Var *Current_SKUID_Context;

    Current_SKUID_Context = skuid;
    return Current_SKUID_Context;
}

long get_selected_quantity(const char *skuid)
{
    /** Return the quantity of the given SKU selected by the shopper.  This
	will have to be modified to provide for multiple user-selected options
	in the future.  Namely, "OPTIONS" and "COMMENTS".  The format of the
	userdata file will probably be like so:

	SELECTED_INDEX:SKUID~QUANTITY~OPTIONS~COMMENTS

	Well, maybe not.  Anyway...
    */

    if (skuid == NULL)
	return 0;
   
    return get_var_as_integer(DICT_SELECTED, skuid, 0);
}


void set_selected_quantity(const char *skuid, int q)
{
    Var  *v = NULL;

    /** Set the quantity of the given SKU selected by the shopper, setting
	both the DICT_SELECTED structure and the product's QUANTITY field
	if its info has already been loaded.

	This should /not/ be called after the tally_order routine, as it
	will result in an inconsistent shopper display.
    */

    if (skuid == NULL)
	return;

    set_var(DICT_SELECTED, skuid, TYPE_INT, q);
    if ((v = get_product_root(skuid)) != NULL)
	set_var(v, "QUANTITY", TYPE_INT, q);
}

/* Return a semicolon-delimited string of all selected SKUID. */
char *get_selected_products_string(void)
{
    Var     *p = NULL;
    Stream  *s = NULL;

    for (p = DICT_SELECTED->next; p != NULL; p = p->next) {
	if (s == NULL) {
	    s = new_stream(255);
	    stream_add_string(s, p->name);
	} else {
	    stream_add_string(s, ";");
	    stream_add_string(s, p->name);
	}
    }

    return (s == NULL) ? my_strdup("") : empty_stream(s);
}

/*
 * Return the total quantity selected belonging to the
 * given product group.
 */
int get_selected_quantity_by_group(const char *group)
{
    Var     *p = NULL, *r = NULL;
    int      count = 0;
    char    *skuid = NULL;

    /* Get products information. */
    fill_products(DICT_SELECTED);

    for (p = DICT_SELECTED->next; p != NULL; p = p->next) {
	skuid = (char *)var_name(p);
	r = get_product_root(skuid);

	if (r == NULL)
	    continue; /* this is probably a problem */
	else if (striword(get_var_as_string(r, "GROUP"), group))
	    count += get_selected_quantity(p->name);
    }

    return count;
}

/*******************************************************************/
/***** Totals and Counting Routines ********************************/
/*******************************************************************/

int count_products(void)
{
    FILE        *fp = NULL;
    char        *fn = NULL;
    ProductLine  f;
    int          result = 0, count = 0;

    fn = get_products_file_pathname_readonly();
    if (!(fp = fopen_delayed(fn, "r", 50))) {
        hzdebug("failed to open products file, timeout occurred.");

	return -1;
    }

    my_free(fn);

    while (1) {
	result = get_product_line(fp, &f, TRUE);

	if (result < 0)
	    break;
	else if (result == 0)
	    continue;
	else
	    count++;
    }

    fclose(fp);

    return count;
}

/**********************************************************************/
/***** Sorting ********************************************************/
/**********************************************************************/

void sort_products(Var *v, const char *key, int ascending)
{
    int       i = 0, j = 0, r = 0, k = 0;
    size_t    length = 0;
    Var      *p, **varray, **vsorted;
    char    **array, **sorted;

    if (!v)
	return;

    length = var_length(v);
    if (!length)
	return;

    array  = my_malloc(sizeof(char *) * length);
    sorted = my_malloc(sizeof(char *) * length);

    varray  = my_malloc(sizeof(Var *) * length);
    vsorted = my_malloc(sizeof(Var *) * length);

    fill_products(v);

    for (p = v->next, i = 0; p != NULL; p = p->next, i++) {
 	array[i] = my_strdup(get_HZML_DBREF_Info(p->name, key));
	varray[i] = p;
	sorted[i] = NULL;
	vsorted[i] = NULL;
    }

    for (i = 0; i < length; i++) {
	for (j = 0; j < length; j++) {
	    if (sorted[j] == NULL) {

		sorted[j] = array[i];
		vsorted[j] = varray[i];
		break;
	    } else {
		r = hazel_sort(array[i], sorted[j], ascending);
		if (ascending ? (r < 0) : (r >= 0)) {
		    for (k = length-2; k >= j; k--) {
			sorted[k+1] = sorted[k];
			vsorted[k+1] = vsorted[k];
		    }
		    sorted[j] = array[i];
		    vsorted[j] = varray[i];

		    break;
		}
	    }
	}
    }

    for (p = v, i = 0; i < length; i++) {
        p->next = vsorted[i];
        vsorted[i]->prev = p;

        p = vsorted[i];
        p->next = NULL;
    }

    for (i = 0; i < length; i++)
	my_free(array[i]);

    my_free(array);
    my_free(sorted);

    /** 20020911: Free these arrays of pointers. **/
    my_free(varray);
    my_free(vsorted);

    return;
}

/*******************************************************************/
/***** API Routines ************************************************/
/*******************************************************************/

int do_alt_products(Var *requested)
{
    char    *fn = NULL, *tmp_str = NULL;
    char     buffer[MAX_PRODUCT_FILE_LINE_LEN+1], 
             skuid_str[MAX_SKU_LEN+1], dstr[2];
    int     d = 0, skuid_index = 0;
    FILE    *fp = NULL;
    Var     *fields = NULL;

    /* TODO: Need to muchly boost the line length limit here, 
     * maybe a special routine to read in a line of unlimited 
     * length as a stream. */

    d = get_var_as_integer(DICT_CONFIG, "PRODUCTS_FILE_DELIMITER", -1);
    if (d < 0)
	return 0;

    fn = get_products_file_pathname_readonly();
    if (!(fp = fopen_delayed(fn, "r", 50)))
	cgidie("The products file (%s) could not be opened.", fn);
    my_free(fn);

    /*hzerror("getting delimited file header");*/
    fields = get_delimited_file_header(fp, (char)d);
    if (fields == NULL)
	return 0;

    /*hzerror("checking for skuid index");*/
    skuid_index = get_var_as_integer(fields, "SKUID", -1);
    if (skuid_index < 0) {
	nuke_var(fields);
	return 0;
    }
    /*hzerror("skuid index is %d", skuid_index);*/

    /* make a string out of the delimiter character for strtok */
    dstr[0] = d;
    dstr[1] = 0;

    /*hzerror("delimiter string = \"%s\"", dstr);*/

    while (fgets(buffer, MAX_PRODUCT_FILE_LINE_LEN, fp)) {
        /*hzerror("buffer = \"%s\"", buffer);*/
	if (skuid_index == 0) {
	    tmp_str = buffer;
	} else {
	    tmp_str = strnth(buffer, skuid_index, (char )d);
	    if (tmp_str == NULL) {
		/* This could indicate a broken products file, in which 
		 * case we should probably return failure.
		 * Instead, just cruise over it. */

		continue;
	    }
	}

        /*hzerror("strnth = \"%s\"", tmp_str);*/

	skuid_str[0] = 0;
	if (prodntok(tmp_str, (char)d, skuid_str, MAX_SKU_LEN) < 1) {
	    /* Empty skuid? */
	    continue;
	}

        /*hzerror("skuid_str = \"%s\"", skuid_str);*/

        /* This is not the droid we're looking for. */
	if (!var_exists(requested, skuid_str)) {
            /*hzerror("don't want \"%s\"", skuid_str);*/
	    continue;
	}

        /*hzerror("importing \"%s\"", skuid_str);*/

	import_delimited_product(buffer, fields, dstr, skuid_str);
    }

    return 1;
}


Var *import_delimited_product(char *s, Var *fields, const char *delim, const char *skuid_str)
{
    Var   *product = NULL;
    char  *tmp_str = NULL, *fieldname = NULL, *tokarg = NULL;
    int    i = 0;

    /*if (strstr(skuid_str, "0001")) hzdebug("import_delimited_product: %s", skuid_str);*/
    product = new_product(skuid_str);
    if (product == NULL)
	return NULL;

    tokarg = s;

    while ((tmp_str = strtok(tokarg, delim)) != NULL) {
	tokarg = NULL;

	fieldname = (char *)var_reverse_integer_lookup(fields, i++);
	/* No fieldname?  We should probably just die here. */
	if (fieldname == NULL)
	    continue;

	if (*tmp_str == '"')
	    tmp_str++;

	if (strsame(fieldname, "PRICE")) {
	    set_var(product, fieldname, TYPE_F, (tmp_str[0] == '$') ? 
	        atof(tmp_str+1) : atof(tmp_str));
	} else {
	    size_t  l = 0;

	    tmp_str = my_strdup(tmp_str);
	    if ((l = strlen(tmp_str)) && (tmp_str[l-1] == '"'))
		tmp_str[l-1] = 0;

	    set_var(product, fieldname, TYPE_STR, tmp_str);
	}
    }

    return product;
}

Var *get_delimited_file_header(FILE *fp, char d)
{
    char         buffer[MAX_PRODUCT_FILE_LINE_LEN+1];
    Text        *words = NULL;
    TextString  *ts = NULL;
    Var         *fields = NULL;
    int          i = 0, l = 0;
    char         q = '\0';
    char        *tmp_str = NULL;

    if (!my_fgets(buffer, MAX_PRODUCT_FILE_LINE_LEN, fp))
	return NULL;

    /* check for a quote character */
    if (buffer[0] == '"')
	q = buffer[0];
    else
	q = 0;
    /* then IGNORE IT for now */

    fields = new_var(NULL);
    words  = to_words(buffer, d);

    for (i = 0, ts = words->first; ts != NULL; ts = ts->next) {
	if (*ts->v == '"')
	    tmp_str = my_strdup(ts->v+1);
	else
	    tmp_str = my_strdup(ts->v);

	if ((l = strlen(tmp_str)) && (tmp_str[l-1] == '"'))
	    tmp_str[l-1] = 0;

	UPPERCASE(tmp_str);

        /*hzerror("got delimited field \"%s\" from header", tmp_str);*/

	set_var(fields, tmp_str, TYPE_INT, i++);

	my_free(tmp_str);
    }

    free_text(words);

    if (!i) {
	nuke_var(fields);
	fields = NULL;
    }

    return fields;
}

/* This is technically broken, as it doesn't pass the requested
 * list to the script. Should probably write that to the data file as
 * an %HZH. */
int grab_custom_products(char *script, Var *requested)
{
    return do_api_script(script);
}

int do_custom_products(Var *requested)
{
    char *script = NULL;
    Var *parms = NULL;

    parms = create_var(NULL, "REQUESTED", create_value(TYPE_VAR, requested), NULL);
    if (poll_plugins("plugin_read_products", parms) == PLUGIN_HANDLED) {
        return 0; /* leaking parms Var */
    }
    /* if you nuke parms here Hazel crashes, figure out why */
    /*nuke_var(parms);*/

    if (custom_fill_products(requested) == CUSTOM_HANDLED)
	return 1;

    script = get_var_as_string(DICT_CONFIG, "MY_PRODUCTS");
    if (!*script)
	return 0;

    if (grab_custom_products(script, requested))
        cgidie("Failed to open pipe to custom product info script \"%s\". \
Verify that the MY_PRODUCTS field in the hazel.config file is \
correct. (Note this feature is not available in the Win32 \
version of Hazel.)", script);

    return 1;
}

int do_custom_products_tweak(Var *requested)
{
    char *script = NULL;

    if (poll_plugins("plugin_tweak_products", create_var(NULL, "REQUESTED", create_value(TYPE_VAR, requested), NULL)) == PLUGIN_HANDLED)
	return 0;
    /* Leaking the overhead of the parameter Var created above. */

    get_tweaked(requested);

    script = get_var_as_string(DICT_CONFIG, "MY_PRODUCTS_TWEAK");
    if (!*script)
	return 0;

    if (grab_custom_products(script, requested))
	cgidie("Failed to open pipe to custom product tweaking script \"%s\".\
Verify that the MY_PRODUCTS_TWEAK field in the hazel.config file is \
correct. (Note this feature is not available in the Win32 version \
of Hazel.)", script);

    /* (20060501 meb) We only want this to run once-per-session.
     * It gets checked in store.c: do_api_script() */
    set_var(DICT_HAZEL, script, TYPE_INT, 1);

    return 1;
}

/*******************************************************************/
/***** Internal Product Representation *****************************/
/*******************************************************************/

/*
 * Check to see if a passed in SKUID is valid by going
 * through the SKUID character by characters and checking
 * to see if each characters is in the passed in list of
 * valid characters. Alphanumeric characters are always
 * valid. If a non-alphanumeric characters is found that
 * is not in the list of valid characters or is the same 
 * as the option code delimiter than the passed in SKUID 
 * is invalid.
 *
 * Return TRUE if valid
 * Return FALSE if invalid
 */
bool_t is_valid_skuid(const char *skuid)
{
    register int c;
    register int s;
    char *valid_chars = NULL, *valid_chars_begin = NULL;
    bool_t found_char = FALSE;

    /* 
     * If invalid SKUIDs are allowed by setting INVALID_SKUID
     * in the hazel.config than return TRUE. This is probably
     * not a good idea but it is allowed just in case.
     */
    if (get_var_as_boolean(DICT_CONFIG, "INVALID_SKUID"))
        return TRUE;

    /* if the first character isn't alphanumeric than return FALSE. */
    if (!isalnum(*skuid))
        return FALSE;

    valid_chars = get_valid_skuid_chars();
    valid_chars_begin = valid_chars;

    /* (20090708 jfs) FIXME: This loop assumes 8 bit chars, UNICODE please! */
    for (c = *skuid; (c = *skuid); skuid++) {
        /* if it is alphanumeric we are good, next char please */
        if (isalnum(c)) {
            continue;
        }

        if (c == get_option_code_delimiter()) {
	    /* if the char is the current option code delimiter than the 
	     * SKUID is invalid because an SKUID may not include the
	     * option code delimiter */
            return FALSE;
	}

        if (get_var_as_boolean(DICT_CONFIG, "CART_COOKIE_ENABLED")) {
	    /* if the char is the current cart cookie delimter than the SKUID
	     * is invalid */
	    if (c == get_hazel_cart_cookie_delimiter()) {
		 return FALSE;
	    }
	    /* if the char is the current cart cookie quantity delimiter than
	     * the SKUID is invalid */
	    if (c == get_hazel_cart_cookie_quantity_delimiter()) {
		 return FALSE;
	    }
        }

        /* go through the list of valid chars and see if the char is there */
        for (s = *valid_chars; (s = *valid_chars); valid_chars++) {
            if (c == s) {
                found_char = TRUE;
                break;
            } else {
                found_char = FALSE;
            }
         }

         if (!found_char) /* not in list */
             return FALSE;

         /* return to the beginning of the valid_chars list for the next pass */
         valid_chars = valid_chars_begin;
    }

    return TRUE;
}

/*
 * If the user defined a set of allowed chararacters in the 
 * hazel.config file by setting the SKUID_CHARS variable than 
 * return those characters. Otherwise return the default set of 
 * characters stored in the SKUID_CHARS preproccesor variable.
 *
 * Returns a list of valid SKUID chars defined in the hazel.config
 * variable SKUID_CHARS or from the default list defined in 
 * products.h
 */
char *get_valid_skuid_chars(void)
{
    char *valid_chars;
     
    valid_chars = get_var_as_string(DICT_CONFIG, "SKUID_CHARS");
    if (!*valid_chars)
        valid_chars = SKUID_CHARS;

    return valid_chars;
}

/*
 *  See PRODLINE defines at top of file for return values.
 *  `key' and `val' must be static, as their addresses will be
 *  assigned to the passed data structure and returned.
 */
int get_product_line(FILE *fp, ProductLine *data, bool_t skuid)
{
    register int c, idx;
    static char  key[MAX_PRODUCT_KEY_LEN+1], val[MAX_PRODUCT_VAL_LEN+1];
    char        *ptr = NULL, *gotkey = NULL, *gotval = NULL;
    char        *SKUID_ref = "SKUID", *SKUID;
    int          result = 0;
    int          last_space = 0, last_nonspace = 0, got_nonspace = 0;

    SKUID = SKUID_ref;

    key[0] = val[0] = 0;

    ptr = key;
    idx = last_space = got_nonspace = 0;

    while ((c = getc(fp)) != EOF) {
	if (ptr == val) {
	    if ((c == '#') && idx && (ptr[idx-1] == '\\')) {
		/* If the comment character was preceded by a backslash,
		 * we backup and put the pound sign in its place. */

		ptr[idx-1] = '#';
	    } else if (my_iseol(c) || (c == '#') ||
		     (idx >= MAX_PRODUCT_VAL_LEN)) {
		/* If we've hit an EOL (NL/CR) or we've exhausted the
		 * allocated value space, then we possibly backtrack
		 * over trailing whitespace and quit. */

		ptr[(last_space > last_nonspace) ? last_nonspace+1 : idx] = 0;
		gotval   = ptr;
		result   = 1;

		break;
	    } else if ((c == ' ') || (c == '\t')) {
		/* If the character is a space or tab and we've encountered
		 * something besides a space so far (we're skipping leading
		 * whitespace), we add it to the value and record it as the
		 * last space encountered (so we can backtrack and ignore
		 * all trailing whitespace). */
		if (got_nonspace) {
		    ptr[idx++] = c;
		    last_space = idx;
		}

		continue;
	    } else {
		/* We've got something that's not a space, so we know the
		 * value is valuable (heh).  Save the current index as the
		 * point at which we last found something significant. */
		got_nonspace  = 1;
		last_nonspace = idx;

		/* Save the value, converting to UPPERCASE if it's an SKUID. */
		ptr[idx++] = (*SKUID) ? c : toupper(c);
	    }
	} else {
	    if (my_iseol(c) || (c == '#') || (idx >= MAX_PRODUCT_KEY_LEN)) {
		/* We've reached a premature end to the key, so we flag
		 * failure and break.  There's no reason to check for an
		 * escaped comment character here, as it indicates a
		 * malformed key, anyway. */
		result = 0;
		break;
	    } else if (isalnum(c) || (c == '_') || (c == '-')) {
		/* Only letters, numbers, underscores and dashes are
		 * significant in the key. Whitespace and all other
		 * characters are ignored */

		ptr[idx] = toupper(c);

		if ((ptr[idx] == *SKUID) && (!idx || (SKUID != SKUID_ref))) {
		    /* Possibly increment our internal counter, checking
		     * for an SKUID value. */
		    SKUID++;
		} else if (skuid) {
		    /* If this pass is looking only for the SKUID, and we
		     * don't have it as per above, flag failure and break. */
		    result = 0;
		    break;
		}

		idx++;
	    } else if (c == ':') {
		/* We've reached the proper and logical end of the key. */
		ptr[idx] = 0;
		gotkey   = ptr;
		ptr      = val;

		idx = last_space = last_nonspace = got_nonspace = 0;
	    }
	}
    }

    if (result) {
	/* If there was a positive result, we set up the ProductLine
	 * structure with the key and value we've found.
         *  key[MAX_PRODUCT_KEY_LEN] = 0;
         *  val[MAX_PRODUCT_VAL_LEN] = 0; */
        /*hzdebug("gotkey[0..%d] = %s; gotval[0..%d] = %s;", strlen(key), key, strlen(val), val);*/
	data->key = gotkey;
	data->val = gotval;
    }

    /* If we didn't reach the end of the line (ie. we hit a comment or
     * the maximum allowed value length), then slurp in the rest of the
     * line and discard. */
    if ((c != EOF) && !my_iseol(c)) {
	char   *fgets_test = NULL;
	char    buffer[MAX_PRODUCT_FILE_LINE_LEN+1];

	fgets_test = my_fgets(buffer, MAX_PRODUCT_FILE_LINE_LEN, fp);
	if ((fgets_test == NULL) || feof(fp))
	    c = EOF;
    }

    /* We've reached the end of the product file. */
    if (c == EOF)
	return result ? PRODLINE_MATCH_EOF : PRODLINE_NOMATCH_EOF;

    /* Return result depends on whether or not we found anything, and
     * whether the caller wanted an SKUID. */
    if (!result)
	return PRODLINE_NOMATCH;
    else if (*SKUID)
	return PRODLINE_MATCH;
    else 
	return PRODLINE_MATCH_SKUID;
}

// vim: et:ts=4:

