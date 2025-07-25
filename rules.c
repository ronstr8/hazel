
#include "rules.h"

/*******************************************************************/
/* Local Definitions ***********************************************/
/*******************************************************************/

#define MAX_RULES_FILE_LINE_LEN MY_MAX_STRING
#define MAX_RULES_FILENAME_LEN  MY_MAX_PATH

#define RULE_ACTION_CHARS "+-xX"

typedef struct Discount Discount;

struct Discount {
    double   percent;
    double   flat;
};

typedef struct RULEDATA RULEDATA;

struct RULEDATA {
    char    *header;  /* the only value needing freeing */
    var_t     htype;
    char      *lval;
    char      *rval;
    char      *note;
    char       *err;
    int       reset;
    int        stop;
    int         not;
    char     action;
};

RULEDATA *new_RULEDATA(void);
void      free_RULEDATA(RULEDATA *rule);

typedef short rulecmp_t;

/* should be an enum */
#define RCT_UNKNOWN 0
#define RCT_STR     1
#define RCT_NUM     2
#define RCT_WDAY    3
#define RCT_TIME    4
#define RCT_DATE    5
#define RCT_ZIP     6
#define RCT_SSTR    7

/* local functions for parsing rules files */
short  get_rule(char *line, RULEDATA *result);
double get_discount(Discount *d);
double get_tax(void);
double get_surcharge(void);
double get_credit(void);
double get_shipping(double so_far);

double parse_item_discount(Var *item, int quantity, const char *discount);
double parse_mpricing(Var *item, int quantity, const char *scale);

const char *cook_custom_discount_message(const char *id, const char *def, 
     Var *item, int ql, int qe, int qh, int qa, int qf, int qd, int qr, 
     double pe, double pt, double ps, int fs);

rulecmp_t get_common_headval(const char *header, Var **tmp);
rulecmp_t get_discount_headval(const char *header, Var **tmp);
rulecmp_t get_tax_headval(const char *header, Var **tmp);
rulecmp_t get_ship_headval(const char *header, Var **tmp);

void possible_rules_death(const char *msg);

char *get_rule_weekday(void);

void  get_field_rules(const char *action);
int   get_custom_rules(void);

bool_t should_HZMLify_rules(const char *id);
bool_t is_valid_inet_email(const char *addr);
int    get_currency_rules(void);

/*******************************************************************/
/* misc functions **************************************************/
/*******************************************************************/

/* 
 * Add a note to an order. Make sure that the note has not
 * already been added before adding a new note. 
 *
 * Return TRUE if note is added, FALSE if note is not.
 */
bool_t addnote(char *note)
{
    char  *tmp_str = NULL;
    Var   *p = NULL;
    bool_t shouldadd = TRUE;

    tmp_str = my_strdup(note);
    if (*tmp_str) {
	for (p = DICT_NOTES->next; p != NULL; p = p->next) {
	    if (!var_as_string(p) || !*var_as_string(p)) {   /* blank or NULL note value */
		continue; /* skip over bad note */
	    } else if (strsame(var_as_string(p), tmp_str)) { /* already added, don't add */
		shouldadd = FALSE;
		break; /* we found a duplicate note, don't add, break out of loop */
	    }
	}
    	if (shouldadd)
	    set_var(DICT_NOTES, NULL, TYPE_STR, hzmlsub(tmp_str));

	if (tmp_str) { my_free(tmp_str); }
    }

    return shouldadd;
}

/*******************************************************************/
/* Rules death *****************************************************/
/*******************************************************************/

void possible_rules_death(const char *msg)
{
    char  *tmp_str = NULL;

    tmp_str = get_var_as_string(DICT_SHOPPER, "ACTION");
    if (*tmp_str && striword(get_var_as_string(DICT_CONFIG, "RULES_DIE_ACTIONS"), tmp_str))
	cgidie("%s", msg);
}

/*******************************************************************/
/* Rounding Utilities **********************************************/
/*******************************************************************/


/* Do "real world" rounding of the given floating point number,
 * assumed to represent a dollar amount with 2-digit precision. */
/*
if (((int)(flt * 1000.00) % 10) == 5)
     return ((flt * 100) + 0.5) / 100;
if (flt > 0)
     return ((flt * 100) + 0.5) / 100;
*/

double my_roundup(double flt)
{
    char    scratch[128];
    double  rounded = 0.00;
    int     lastindex = 0;

    sprintf(scratch, "%.3f", flt);

    lastindex = strlen(scratch)-1;
    if (lastindex < 0) {
	; /* oif! */
    } else if (scratch[lastindex] != '5') {
	sprintf(scratch, "%.2f", flt);
    } else {
	scratch[lastindex] = '6';
	rounded = atof(scratch);

	sprintf(scratch, "%.2f", rounded);
    }

    return atof(scratch);
}

/*******************************************************************/
/* Order Tally Routines ********************************************/
/*******************************************************************/

double tally_order(bool_t force)
{
    static double order = -1.0;
    bool_t taxable_credit = FALSE, taxable_surcharge = FALSE;

    /****** don't allow re-entry (exceptions explained below) ******/

    /* 2008-02-06 meb: allow re-entry if 'force' is set TRUE
     * The main runs of tally_order() inside actionADD/VIEW/CHECKOUT should 
     * be forced. There's also a newer addition where it will be forced 
     * inside tally_order_if_selected() which means that tally_order() will 
     * always run TWICE if a user has products in their cart. This is to 
     * account for changes made to to selected products early on 
     * (by a 'cart' cookie) THEN again if the incoming action equals those 
     * mentioned above. This is because those actions can also change the cart.
     *
     * If you find that you have to call tally_order() again somewhere, pass 
     * in *FALSE* unless you know what you're doing.
     *
     * 2008-03-04 meb update: bool force also passed down to tally_subtotal(force) 
     * to set DISCOUNT back to its original form after any custom discount 
     * scripts or flat discounts make any adjustments.
     */

    /*hzdebug("tally_order() called.  Action was [%s].  Was it forced?  %s.", get_var_as_string(DICT_SHOPPER, "ACTION"), force ? "Yes" : "No");*/

    if ((order != -1.0) && (!force))
	return order;

    taxable_credit    = get_var_as_boolean(DICT_CONFIG, "TAX_CREDIT");
    taxable_surcharge = get_var_as_boolean(DICT_CONFIG, "TAX_SURCHARGE");

    order    = 0.00;
    set_var(DICT_TOTALS, "ORDER", TYPE_F, order);

    /****** be sure to load product info! ******/
    /*hzdebug("rules.c:tally_order filling products");*/
    fill_products(DICT_SELECTED);

    /****** subtotal ******/
    tally_subtotal(force);    /* 2008-03-04 meb - needs to know 'force' option for resetting DISCOUNT */

    order   += get_var_as_float(DICT_TOTALS, "SUBTOTAL", 0.0);
    set_var(DICT_TOTALS, "ORDER", TYPE_F, order);

    /****** shipping ******/
    tally_shipping();    /* maybe taxable */

    set_var(DICT_TOTALS, "PRESHIPPING", TYPE_F, order);
    order   += get_var_as_float(DICT_TOTALS, "SHIPPING", 0.0);
    set_var(DICT_TOTALS, "ORDER", TYPE_F, order);

    if (taxable_surcharge) {
	 /****** charges ******/
	 tally_surcharge();  /* maybe taxable */

	 set_var(DICT_TOTALS, "PRESURCHARGE", TYPE_F, order);
	 order   += get_var_as_float(DICT_TOTALS, "SURCHARGE", 0.0);
	 set_var(DICT_TOTALS, "ORDER", TYPE_F, order);
    }

    if (taxable_credit) {
	 /****** credits ******/
	 tally_credit();  /* maybe taxable */

	 set_var(DICT_TOTALS, "UNCREDITED", TYPE_F, order);
	 set_var(DICT_TOTALS, "PRECREDIT", TYPE_F, order);
	 order  -= get_var_as_float(DICT_TOTALS, "CREDIT", 0.0);
	 if (order < 0.00)
	      order = 0.00;
	 set_var(DICT_TOTALS, "ORDER", TYPE_F, order);
    }

    /** 20040527: Moved sales tax calcs from before surcharge and 
	credit above, to here, to make way for setting a %HZT_TAXABLE
	in sales_tax.rules. **/
    /** 20040820: Now only if TAX_CREDIT:1 is true in hazel.config. **/
    /** 20040820: And/or TAX_SURCHARGE:1 is true in hazel.config. **/
    /****** sales tax ******/
    tally_tax();

    set_var(DICT_TOTALS, "PRETAX", TYPE_F, order);
    order   += get_var_as_float(DICT_TOTALS, "TAX", 0.0);
    
    /** These are sick abuses of cut-and-paste. I'm so sorry.  **/
    /** Sorry, but too lazy to split them into macros or make  **/
    /** separate methods for all the ordertotal-additive code. **/
    if (!taxable_surcharge) {
	 /****** charges ******/
	 tally_surcharge();  /* maybe taxable */

	 set_var(DICT_TOTALS, "PRESURCHARGE", TYPE_F, order);
	 order   += get_var_as_float(DICT_TOTALS, "SURCHARGE", 0.0);
	 set_var(DICT_TOTALS, "ORDER", TYPE_F, order);
    }

    if (!taxable_credit) {
	 /****** credits ******/
	 tally_credit();  /* maybe taxable */

	 set_var(DICT_TOTALS, "UNCREDITED", TYPE_F, order);
	 set_var(DICT_TOTALS, "PRECREDIT", TYPE_F, order);
	 order  -= get_var_as_float(DICT_TOTALS, "CREDIT", 0.0);
	 if (order < 0.00)
	      order = 0.00;
	 set_var(DICT_TOTALS, "ORDER", TYPE_F, order);
    }

    set_var(DICT_TOTALS, "ORDER", TYPE_F, order);

    /****** shutdown ******/
    set_var(DICT_TOTALS, "ORDER_CENTS", TYPE_NUM,
	    get_var_as_float(DICT_TOTALS, "ORDER", 0.0) * 100.00);
    set_var(DICT_TOTALS, "SHIPPING_CENTS", TYPE_NUM,
	    get_var_as_float(DICT_TOTALS, "SHIPPING", 0.0) * 100.00);

    return order;
}

double tally_subtotal(bool_t force)
{
    Var           *p = NULL, *item = NULL, *tmp_var = NULL;
    char          *tmp_str = NULL, *sn = NULL;
    static char   *region_field = NULL;
    int            quantity = 0;
    int            total_items = 0, total_quantity = 0;
    int            discountable_items = 0, discountable_quantity = 0;
    double         total_price = 0.00, total_weight = 0.00;
    double         discountable_price = 0.00, discountable_weight = 0.00;
    double         item_price = 0.00, item_weight = 0.00;
    double         item_discount = 0.00, item_discount_rate = 0.00;
    double         original_item_price = 0.00;
    double         discount = 0.00, discount_rate = 0.00;
    double         discounted_price = 0.00, total_discount = 0.00;
    double         total_undiscounted = 0.00;
    double         pi_discounted_price = -1.00, mpricing = -1.00;
    Discount       dstruct;

    p = DICT_SELECTED;
    if (p->next == NULL)
	return 0.0;

    if (!region_field) {
	tmp_str = get_var_as_string(DICT_SHOPPER, "TAX_REGION");
	if (*tmp_str)
	    region_field = UPPERCASE(dupsprintf("TAX_%s", tmp_str));
    }

    for (p = p->next; p != NULL; p = p->next) {
	/* Reset this! */
	pi_discounted_price = 0.00;

	item = get_product_root(p->name);
	if (item == NULL)
	    continue;

	quantity = var_as_integer(p, 0);
	if (!quantity)
		continue;

	total_items++;
	total_quantity += quantity;

	item_price =
	    my_roundup(quantity * get_var_as_float(item, "PRICE", 0.0));
	item_weight =
	    my_roundup(quantity * get_var_as_float(item, "WEIGHT", 0.0));

	total_weight += item_weight;

	original_item_price = item_price;
	set_var(item, "TOTAL_PRICE", TYPE_F, item_price);
	set_var(item, "TOTAL_WEIGHT", TYPE_F, item_weight);

	addnote(get_var_as_string(item, "NOTE"));

	/***************** Tax ******************/

	tmp_var = region_field ? get_var(item, region_field) : NULL;
	if (tmp_var && *(tmp_str = var_as_string(tmp_var))) {
	    if (stribeg(tmp_str, "no"))
		set_var(item, "TAX", TYPE_F, 0.0);
	    else
		set_var(item, "TAX", TYPE_F, var_as_float(tmp_var, 0.00));
	} else {
	    tmp_str = get_var_as_string(item, "TAX");
	    if (stribeg(tmp_str, "no"))
		set_var(item, "TAX", TYPE_F, 0.0);
	}

	/*************** Shipping ***************/

	tmp_str = get_var_as_string(item, "SHIPPING");
	if (stribeg(tmp_str, "no"))
	    set_var(item, "SHIPPING", TYPE_F, 0.0);

        /*************** Multiple Pricing ***************/

        tmp_str = get_var_as_string(item, "MPRICING");
        if ((mpricing = parse_mpricing(item, quantity, tmp_str)) > 0) {

            item_price = mpricing;
            set_var(item, "PRICE", TYPE_F, mpricing / (double)quantity);
            set_var(item, "TOTAL_PRICE", TYPE_F, item_price);
        }

	/*************** Discount ***************/

	tmp_var = get_var(item, "DISCOUNT");
	tmp_str = var_as_string(tmp_var);
	set_var(item, "_DISCOUNT", TYPE_STR, my_strdup(tmp_str)); /* XXX */

	if ((discount = parse_item_discount(item, quantity, tmp_str)) > 0) {

	    pi_discounted_price = discount / (double)quantity;
	    if (get_var_as_boolean(DICT_CONFIG,
				   "ADJUST_DISCOUNTED_ITEM_PRICE")) {
		set_var(item, "PRICE", TYPE_F, pi_discounted_price);
	    }

	    item_price = discount;
	    set_var(item, "TOTAL_PRICE", TYPE_F, item_price);

	    /* reset the value to negative, so as not to confuse during
	     * the second pass below */

	    set_var(item, "DISCOUNT", TYPE_F, -1.0);
	} else if (stribeg(tmp_str, "no")) {
	    set_var(item, "DISCOUNT", TYPE_F, 0.0);
	    continue;
	} else if (!*tmp_str) {
	    /* Don't let empty field values become 0.00 exclusions!
	     * Set to -1.0 to mark it as non-existent below. */
	    set_var(item, "DISCOUNT", TYPE_F, -1.0);
	} else if (var_as_float(tmp_var, -1.0) >= 0) {
	    continue;
	}

	/* Re-calculate the optioned price if per-item discounts
	 * were applied above. */

	if (pi_discounted_price > 0 && 
	    discount < original_item_price && 
	    get_var_as_float(item, "_OPT_BASE_PRICE", -1.0) >= 0) {
	    double new_price, base_price, opt_pct, opt_pct_aft, opt_flat;

	    base_price  = pi_discounted_price;
	    opt_pct     = get_var_as_float(item, "_OPT_PCT", 0.00);
	    opt_pct_aft = get_var_as_float(item, "_OPT_PCT_AFT", 0.00);
	    opt_flat    = get_var_as_float(item, "_OPT_FLAT", 0.00);

	    if (opt_pct)
		new_price = my_roundup(base_price * opt_pct);
	    else
		new_price = base_price;

	    new_price += opt_flat;

	    /*++++19990122++++*/
	    if (opt_pct_aft)
		new_price = my_roundup(new_price * opt_pct_aft);
	    /*----19990122----*/

	    if (new_price < 0.00)
		new_price = base_price;

	    if (get_var_as_boolean(DICT_CONFIG,
				   "ADJUST_DISCOUNTED_ITEM_PRICE")) {
		set_var(item, "PRICE", TYPE_F, new_price);
	    }
	    set_var(item, "TOTAL_PRICE", TYPE_F, item_price = new_price * quantity);
	}

	discountable_items++;
	discountable_quantity += quantity;
	discountable_price    += item_price;
	discountable_weight   += item_weight;
    }

    set_var(DICT_TOTALS, "SKUID", TYPE_NUM, total_items);
    set_var(DICT_TOTALS, "QUANTITY", TYPE_NUM, total_quantity);
    set_var(DICT_TOTALS, "WEIGHT", TYPE_F, total_weight);

    set_var(DICT_TOTALS, "DISCOUNTABLE_SKUID", TYPE_NUM, discountable_items);
    set_var(DICT_TOTALS, "DISCOUNTABLE_QUANTITY", TYPE_NUM, discountable_quantity);
    set_var(DICT_TOTALS, "DISCOUNTABLE_PRICE", TYPE_F, discountable_price);
    set_var(DICT_TOTALS, "DISCOUNTABLE_WEIGHT", TYPE_F, discountable_weight);

    dstruct.percent = 0.00;
    dstruct.flat = 0.00;
    get_discount(&dstruct);
    discount_rate = dstruct.percent;
    total_discount = dstruct.flat;

    sn = get_var_as_string(DICT_CONFIG, "MY_DISCOUNT");
    if (*sn)  {
	double   tmp_float;

	/* a discount script should set DISCOUNT_RATE if it wishes to
	 * modify the default discount % and/or DISCOUNT if it wishes
	 * to apply a flat discount */
	do_api_script(sn);

	tmp_float = get_var_as_float(DICT_TOTALS, "DISCOUNT_RATE", -1.0);
	if (tmp_float > -1.0)
	    discount_rate = tmp_float;

	tmp_float = get_var_as_float(DICT_TOTALS, "DISCOUNT", -1.0);
	if (tmp_float > -1.0)
	    total_discount = tmp_float;
    }

    for (p = DICT_SELECTED->next; p != NULL; p = p->next) {
	item = get_product_root(p->name);
	if (item == NULL)
	    continue;

	item_discount_rate = get_var_as_float(item, "DISCOUNT", -1.00);
	if (item_discount_rate < 0)
	    item_discount_rate = discount_rate;

	item_price    = get_var_as_float(item, "TOTAL_PRICE", 0.00);
	item_discount = my_roundup(item_price * item_discount_rate);

	discounted_price = item_price - item_discount;
	if (discounted_price < 0)
	    discounted_price = 0.00;

	set_var(item, "TOTAL_DISCOUNT", TYPE_F, item_discount);
	set_var(item, "TOTAL_DISCOUNTED_PRICE", TYPE_F, discounted_price);

	total_undiscounted += item_price;
	total_discount     += item_discount;

	set_var(item, "PRICE_CENTS", TYPE_NUM, get_var_as_float(item, "PRICE", 0.0) * 100.00);

	/* 2008-03-04 meb - If we got the 'force' flag, we need to reset 
	 * DISCOUNT back to the _DISCOUNT value (saved above) */
	if (force) {
		tmp_str = get_var_as_string(item, "_DISCOUNT");
		set_var(item, "DISCOUNT", TYPE_STR, my_strdup(tmp_str)); /* leak? */
		unset_var(item, "_DISCOUNT");
	}

    }

    total_discount = my_roundup(total_discount);
    set_var(DICT_TOTALS, "DISCOUNT", TYPE_F, total_discount);
    set_var(DICT_TOTALS, "UNDISCOUNTED", TYPE_F, total_undiscounted);

    /* Sanity check. Keep the discount above, but don't let the actual
     * subtotal drop below zero. */
    total_price = total_undiscounted  - total_discount;
    if (total_price < 0)
	total_price = 0.00;

    set_var(DICT_TOTALS, "SUBTOTAL", TYPE_F, total_price);
    set_var(DICT_TOTALS, "MERCH", TYPE_F, total_price);

    return total_price;
}


const char *cook_custom_discount_message(const char *id, const char *def, Var *item, int ql, int qe, int qh, int qa, int qf, int qd, int qr, double pe, double pt, double ps, int fs)
{
    Var           *oldie;
    char           sqe[64], sql[64], sqa[64], sqh[64];
    char           sqf[64], sqd[64], sqr[64];
    char           spe[64], spt[64], sps[64], sfs[64];
    const char    *msg;

    sprintf(sqe, "%d", qe);
    sprintf(sql, "%d", ql);
    sprintf(sqa, "%d", qa);
    sprintf(sqh, "%d", qh);
    sprintf(sqf, "%d", qf);
    sprintf(sqd, "%d", qd);
    sprintf(sqr, "%d", qr);

    sprintf(spe, "%.2f", pe);
    sprintf(spt, "%.2f", pt);
    sprintf(sps, "%.2f", ps);

    sprintf(sfs, "%d", fs);

    oldie = current_product(NULL);
    current_product(item);
    msg = cook_custom_message(id, def, TRUE, "%qe", sqe, "%ql", sql, "%qa", 
	sqa, "%qh", sqh, "%qf", sqf, "%qd", sqd, "%qr", sqr, "%pe", spe, 
	"%pt", spt, "%ps", sps, "%fs", sfs, NULL);
    current_product(oldie);

    return msg;
}

double parse_item_discount(Var *item, int quantity, const char *discount)
{
    double         price = 0.00, subtotal = 0.00, ototal = 0.00, best = 0.00;
    double         z = 0.00;
    /*double         z2 = 0.00;*/
    char           lastchar = '\0';
    char          *tmp_str = NULL;
    Var           *old = NULL;
    Text          *words = NULL;
    TextString    *ts = NULL;
    size_t         len = 0;
    int            f = 0;
    unsigned int   x = 0, y = 0;

    if ((*discount != 'b') && (*discount != 'B'))
	return (double) - 1; // why not just return -1.0;?

    /*hzdebug("%s:%d:%s", get_var_as_string(item, "SKUID"), quantity, discount);*/

    old = current_product(NULL);
    current_product(item);

    price    = get_var_as_float(item, "PRICE", 0.0);
    ototal   = my_roundup(price * quantity);
    best     = ototal;

    words = to_words(discount, ';');

    for (ts = words->first; ts != NULL; ts = ts->next)  {
	/*hzdebug("%s", ts->v);*/
	len = strlen(ts->v);
	if (len < 1)
	    continue;

	subtotal = ototal;
	lastchar = ts->v[len-1];

	if ((lastchar == 'f') || (lastchar == 'F')) {
	    /* b(uy) x g(et) y f(ree) */
	    if ((sscanf(ts->v, "%*[bB]%u%*[gG]%u%*[fF]", &x, &y) == 2) && x && (x + y)) {
		f = min(quantity / x, quantity);
		f = min(f * y, quantity / (x + y));
		if (f) {
		    subtotal -= my_roundup((f * y) * price);
		    if (subtotal < best) {
			tmp_str = my_strdup(cook_custom_discount_message("DISCOUNT_BEGF", "Buy %qe %HZI_NAME (%HZI_SKUID), get %qf free.  (%qd free.)", item, 0, x, 0, quantity, y, f * y, quantity - f * y, subtotal / quantity, subtotal, 0.00, y));
		    }
		}
	    }
	} else if ((lastchar == 'e') || (lastchar == 'E')) {
	     char *r = NULL, *amtstr = NULL, *e = NULL;

	    /* b(uy) x - y f(or) z e(each)*/

	     e = strpbrk(ts->v, "Ff");
	     if (!e)
		  continue;
	     z = atof(e+1);

	     amtstr = strdupuntil(ts->v+1, e);
	     r = strpbrk(amtstr, "-+");

	     if (!r) {
		  int at_old_price, at_new_price;

		  x = atoi(amtstr);

		  at_old_price = quantity % x;
		  at_new_price = quantity - at_old_price;

		  subtotal -= my_roundup(at_new_price * price);
		  subtotal += my_roundup(at_new_price * z);

		  if (subtotal < best) {
		       tmp_str = my_strdup(cook_custom_discount_message("DISCOUNT_BEFE", 
			 "Buy %qe %HZI_NAME (%HZI_SKUID) for $%pe each. (%qr at $%HZI_PRICE, %qd at $%pe)", 
			 item, 0, x, 0, quantity, 0, at_new_price, at_old_price, z, subtotal, z, 0));
		  }
	     } else if (!*(r+1)) {
		  x = atoi(amtstr);

		  if (quantity >= x) {
		       subtotal = my_roundup(quantity * z);
		       if (subtotal < best) {
			    tmp_str = my_strdup(cook_custom_discount_message("DISCOUNT_BLFE", "Buy %ql or more %HZI_NAME (%HZI_SKUID) for $%pe each.", item, x, 0, 0, quantity, 0, quantity, 0, z, subtotal, z, 0));
		       }
		  }
	     } else if (r == amtstr) {
		/*	hzdebug("... Inside the BHFE block."); */

		  y = atoi(amtstr+1);

		  if (quantity <= y) {
		    subtotal = my_roundup(quantity * z);

		    if (subtotal < best) {
			/*	    hzdebug("... Got one!"); */
			tmp_str = my_strdup(cook_custom_discount_message("DISCOUNT_BHFE", "Buy up to %qh %HZI_NAME (%HZI_SKUID) for $%pe each.", item, 0, 0, y, quantity, 0, quantity, 0, z, subtotal, z, 0));
		    }
		}
	     } else {
		  x = atoi(amtstr);
		  y = atoi(r+1);
		  
		  if ((quantity >= x) && (quantity <= y)) {
		       subtotal = my_roundup(quantity * z);
		       if (subtotal < best) {
			    tmp_str = my_strdup(cook_custom_discount_message("DISCOUNT_BLHFE", "Buy %ql-%qh %HZI_NAME (%HZI_SKUID) for $%pe each.", item, x, 0, y, quantity, 0, quantity, 0, z, subtotal, z, 0));
		       }
		  }
	     }

	     my_free(amtstr);
	} else {
	    /* b(uy) x f(or) z */

	    if (sscanf(ts->v, "%*[bB]%*[-]%u%*[fF]%lf", &y, &z) == 2) {
		if (quantity <= y) {
		    subtotal -= my_roundup(quantity * price);
		    subtotal += z;

		    tmp_str = my_strdup(cook_custom_discount_message("DISCOUNT_BHF", "Buy up to %qh %HZI_NAME (%HZI_SKUID) for $%pt.", item, 0, 0, y, quantity, 0, quantity, 0, z / quantity, subtotal, z, 0));
		    best = subtotal;
		    break;
		}
	    } else if ((sscanf(ts->v, "%*[bB]%u%*[fF]%lf", &x, &z) == 2) && x) {
		f = min(quantity / x, quantity);
		if (f) {
		    subtotal -= my_roundup((f * x) * price);
		    subtotal += my_roundup(f * z);
		    if (subtotal < best) {
			tmp_str = my_strdup(cook_custom_discount_message("DISCOUNT_BEF", "Buy %qe %HZI_NAME (%HZI_SKUID) for $%pt.", item, 0, x, 0, quantity, 0, f, quantity - f, subtotal / quantity, subtotal, z, 0));
		    }
		}
	    } else if (sscanf(ts->v, "%*[bB]%u-%u%*[fF]%lf", &x, &y, &z) == 3) {
		if ((quantity >= x) && (quantity <= y)) {
		    subtotal -= my_roundup(quantity * price);
		    subtotal += z;
		    if (subtotal < best) {
			tmp_str = my_strdup(cook_custom_discount_message("DISCOUNT_BLHF", "Buy %ql-%qh %HZI_NAME (%HZI_SKUID) for $%pt.", item, x, 0, y, quantity, 0, quantity, 0, z / quantity, subtotal, z, 0));
		    }
		}
	    } else if (sscanf(ts->v, "%*[bB]%u%*[+-]%*[fF]%lf", &x, &z) == 2) {
		if (quantity >= x) {
		    subtotal -= my_roundup(quantity * price);
		    subtotal += z;
		    if (subtotal < best) {
			tmp_str = my_strdup(cook_custom_discount_message("DISCOUNT_BLF", "Buy %ql or more %HZI_NAME (%HZI_SKUID) for $%pt.", item, x, 0, 0, quantity, 0, quantity, 0, z / quantity, subtotal, z, 0));
		    }
		}
	    }
	}

	best = min(subtotal, best);
    }

    addnote(get_var_as_string(item, "NOTE"));
    free_text(words);
    current_product(old);

    return best;
}

double parse_mpricing(Var *item, int quantity, const char *scale)
{
    double         price = 0.00, subtotal = 0.00, ototal = 0.00, best = 0.00;
    double         z = 0.00;
    char           lastchar = '\0';
    char          *note = NULL;
    Var           *old = NULL;
    Text          *words = NULL;
    TextString    *ts = NULL;
    size_t         len = 0;
    int            f = 0;
    unsigned int   x = 0, y = 0;

    if ((*scale != 'b') && (*scale != 'B'))
        return (double) - 1;

    old = current_product(NULL);
    current_product(item);

    price    = get_var_as_float(item, "PRICE", 0.0);
    ototal   = my_roundup(price * quantity);
    best     = ototal;

    words = to_words(scale, ';');

    for (ts = words->first; ts != NULL; ts = ts->next)  {
        len = strlen(ts->v);
        if (len < 1)
            continue;

        subtotal = ototal;
        lastchar = ts->v[len-1];

        if ((lastchar == 'e') || (lastchar == 'E')) {
            /* b(uy) x - y f(or) z e(each)*/

            if ((sscanf(ts->v, "%*[bB]%u%*[fF]%lf%*[eE]", &x, &z) == 2) && x) {
                int at_old_price = 0, at_new_price = 0;

                at_old_price = quantity % x;
                at_new_price = quantity - at_old_price;

                subtotal -= my_roundup(at_new_price * price);
                subtotal += my_roundup(at_new_price * z);

                if (subtotal > best) {
                    note = my_strdup(cook_custom_discount_message(
			"MPRICING_BEFE", 
			"Buy %qe %HZI_NAME (%HZI_SKUID) for $%pe each. (%qr at $%HZI_PRICE, %qd at $%pe)", 
			item, 0, x, 0, quantity, 0, at_new_price, at_old_price, z, 
			subtotal, z, 0));
                }
            } else if (sscanf(ts->v, "%*[bB]%u-%u%*[fF]%lf%*[eE]", &x, &y, &z) == 3) {
                if ((quantity >= x) && (quantity <= y)) {
                    subtotal = my_roundup(quantity * z);
                    if (subtotal > best) {
                        note = my_strdup(cook_custom_discount_message(
			    "MPRICING_BLHFE", 
			    "Buy %ql-%qh %HZI_NAME (%HZI_SKUID) for $%pe each.", 
			    item, x, 0, y, quantity, 0, quantity, 0, z, 
			    subtotal, z, 0));
                    }
                }
            } else if (sscanf(ts->v, "%*[bB]%u%*[-+]%*[fF]%lf%*[eE]", &x, &z) == 2) {
                if (quantity >= x) {
                    subtotal = my_roundup(quantity * z);
                    if (subtotal > best) {
                        note = my_strdup(cook_custom_discount_message(
			    "MPRICING_BLFE", 
			    "Buy %ql or more %HZI_NAME (%HZI_SKUID) for $%pe each.", 
			    item, x, 0, 0, quantity, 0, quantity, 0, z, 
			    subtotal, z, 0));
                    }
                }
            } else if (sscanf(ts->v, "%*[bB]%*[-]%u%*[fF]%lf%*[eE]", &y, &z) == 2) {
                /*hzdebug("... Inside the BHFE block.");*/

                if (quantity <= y) {
                    subtotal = my_roundup(quantity * z);

                    if (subtotal > best) {
                        /*hzdebug("... Got one!.");*/
                        note = my_strdup(cook_custom_discount_message(
			    "MPRICING_BHFE", 
			    "Buy up to %qh %HZI_NAME (%HZI_SKUID) for $%pe each.", 
			    item, 0, 0, y, quantity, 0, quantity, 0, z, 
			    subtotal, z, 0));
                    }
                }
            }
        } else {
	    /* b(uy) x f(or) z */
            if (sscanf(ts->v, "%*[bB]%*[-]%u%*[fF]%lf", &y, &z) == 2) {
                if (quantity <= y) {
                    subtotal -= my_roundup(quantity * price);
                    subtotal += z;

                    note = my_strdup(cook_custom_discount_message(
			"MPRICING_BHF", 
			"Buy up to %qh %HZI_NAME (%HZI_SKUID) for $%pt each.", 
			item, 0, 0, y, quantity, 0, quantity, 0, 
			z / quantity, subtotal, z, 0));
                    best = subtotal;
                    break;
                }
            } else if ((sscanf(ts->v, "%*[bB]%u%*[fF]%lf", &x, &z) == 2) && x) {
                f = min(quantity / x, quantity);
                if (f) {
                    subtotal -= my_roundup((f * x) * price);
                    subtotal += my_roundup(f * z);
                    if (subtotal > best) {
                        note = my_strdup(cook_custom_discount_message(
			    "MPRICING_BEF", 
			    "Buy %qe %HZI_NAME (%HZI_SKUID) for $%pt.", 
			    item, 0, x, 0, quantity, 0, f, quantity - f, 
			    subtotal / quantity, subtotal, z, 0));
                    }
                }
            } else if (sscanf(ts->v, "%*[bB]%u-%u%*[fF]%lf", &x, &y, &z) == 3) {
                if ((quantity >= x) && (quantity <= y)) {
                    subtotal -= my_roundup(quantity * price);
                    subtotal += z;
                    if (subtotal > best) {
                        note = my_strdup(cook_custom_discount_message("MPRICING_BLHF", 
			    "Buy %ql-%qh %HZI_NAME (%HZI_SKUID) for $%pt.", 
			    item, x, 0, y, quantity, 0, quantity, 0, 
			    z / quantity, subtotal, z, 0));
                    }
                }
            } else if (sscanf(ts->v, "%*[bB]%u%*[+-]%*[fF]%lf", &x, &z) == 2) {
                if (quantity >= x) {
                    subtotal -= my_roundup(quantity * price);
                    subtotal += z;
                    if (subtotal > best) {
                        note = my_strdup(cook_custom_discount_message("MPRICING_BLF", "Buy %ql or more %HZI_NAME (%HZI_SKUID) for $%pt.", item, x, 0, 0, quantity, 0, quantity, 0, z / quantity, subtotal, z, 0));
                    }
                }
            }
        }

        best = max(subtotal, best);
    }

    if (note != NULL) {
	addnote(note);
        my_free(note);
    }

    free_text(words);

    current_product(old);

    return best;
}

/*
 * Tally the tax of an order based on the rules found in sales_tax.rules.
 * 
 * Return order tax amount as a double.
 */
double tally_tax(void)
{
    Var          *p = NULL, *item = NULL;
    double        tax = 0.00, total_tax = 0.00, taxable = 0.00;
    double        item_price = 0.00, item_tax = 0.00, item_tax_rate = 0.00;
    char         *sn = NULL;

    /** Set $item{'TOTAL_TAX'}, $totals{'TAX'}, $totals{'TAXABLE'} **/

    /* If no items in the cart, return 0.00 */
    if (!DICT_SELECTED->next) { return 0.00; }

    for (p = DICT_SELECTED; p; p = p->next) {
	item = get_product_root(p->name);
	if (!item)
	    continue;

	if (get_var_as_float(item, "TAX", -1.00))
	     taxable += get_var_as_float(item, "TOTAL_DISCOUNTED_PRICE", 0.00);
    }

    if (get_var_as_boolean(DICT_CONFIG, "SHIP_METHOD_TAXABLE"))
 	 taxable += get_var_as_float(DICT_TOTALS, "SHIPPING", 0.00);

    set_var(DICT_TOTALS, "TAXABLE", TYPE_F, my_roundup(taxable));

    tax = get_tax();

    sn = get_var_as_string(DICT_CONFIG, "MY_TAX");
    if (*sn && !do_api_script(sn));
	tax = get_var_as_float(DICT_TOTALS, "TAX_RATE", tax);

    if (get_var_as_boolean(DICT_CONFIG, "TAX_TAXABLE")) {
	/* 20040527 quinn If TAX_TAXABLE is set, usually from 
	 * sales_tax.rules and in conjunction with a calculated and 
	 * set %HZT_TAXABLE, then that number alone is taxed-- nothing else!
	 * The naming is unfortunate, as one would expect one to tax 
	 * "taxable" items, but, dude, my brain is tired. Suffice it to say 
	 * that setting %HZM_TAX_TAXABLE and your custom-computed 
	 * %HZT_TAXABLE is the way to compute your tax rates with the most 
	 * accuracy.*/

	total_tax = my_roundup(get_var_as_float(DICT_TOTALS, "TAXABLE", 0.00) * tax);
	/*hzdebug("set total_tax to %.2f from a roundup of %.2f taxable multiplied by a tax rate of %f tax", total_tax, get_var_as_float(DICT_TOTALS, "TAXABLE", 0.00), tax);*/
    } else {
	 if (get_var_as_boolean(DICT_CONFIG, "TAX_SUBTOTAL")) {
	      /* TODO: As of this writing, TAX_SUBTOTAL precludes per-item
	       * tax exemptions! Omit tax-exempt items in a loop, and 
	       * calculate the total on that amount. */
	 
	      total_tax = my_roundup(get_var_as_float(DICT_TOTALS, "SUBTOTAL", 0.00) * tax);
	 } else {
	      for (p = DICT_SELECTED->next; p; p = p->next) {
		   item = get_product_root(p->name);
		   if (item == NULL)
			continue;

		   item_price = get_var_as_float(item, "TOTAL_DISCOUNTED_PRICE", 0.00);

		   item_tax_rate = get_var_as_float(item, "TAX", -1.00);
		   if (item_tax_rate < 0)
			item_tax_rate = tax;

		   item_tax = my_roundup(item_price * item_tax_rate);

		   set_var(item, "TOTAL_TAX", TYPE_F, item_tax);

		   total_tax += item_tax;
	      }
	 }

	 if (get_var_as_boolean(DICT_CONFIG, "SHIP_METHOD_TAXABLE")
	     || get_var_as_boolean(DICT_CONFIG, "TAX_SHIPPING")) {
	      double shipthis = 0.00;

	      shipthis = get_var_as_float(DICT_TOTALS, "SHIPPING", 0.00);
	      total_tax += my_roundup(tax * shipthis);
	 }
    }

    set_var(DICT_TOTALS, "TAX", TYPE_F, total_tax);

    return total_tax;
}

double tally_shipping(void)
{
    Var    *p = NULL, *item = NULL;
    bool_t  shippable = FALSE, force_rules = FALSE;
    int     quantity = 0;
    int     shippable_items = 0, shippable_quantity = 0;
    double  shippable_price = 0.00, shippable_weight = 0.00;
    double  item_price = 0.00, item_weight = 0.00, item_shipping = 0.00;
    double  item_length = 0.00, item_width = 0.00, item_height = 0.00;
    double  total_shipping = 0.00, line_shipping = 0.00;
    char   *sn = NULL, *why = NULL, *tmp_str = NULL;

    /* Set $totals{'SHIPPING'} */

    /* if no valid hardgoods key, return $0.00 shipping total */
    if ((why = registration_failed(REG_HARDGOODS)) != NULL) {
	my_free(why);
	total_shipping = 0.00;
	set_var(DICT_TOTALS, "SHIPPING", TYPE_F, total_shipping);
	return total_shipping;
    }

    /* if no items in the cart, return $0.00 shipping total */
    p = DICT_SELECTED;
    if (p->next == NULL) {
	total_shipping = 0.00;
	set_var(DICT_TOTALS, "SHIPPING", TYPE_F, total_shipping);
	return total_shipping;
    }

    /* Check right away to see if the user has a MY_SHIPPING var set in their 
     * hazel.config file. If so, run the script. If the script succeeds, 
     * set the SHIPPING total and return. Otherwise process the rules. */
    if (get_var_as_boolean(DICT_CONFIG, "MY_SHIPPING")) { 
	sn = get_var_as_string(DICT_CONFIG, "MY_SHIPPING");
	if (*sn && !do_api_script(sn)) {
	    total_shipping = get_var_as_float(DICT_TOTALS, "SHIPPING", 0.00);
	    return total_shipping;
	}
    }

    /* loop through items in the cart */
    for (p = p->next; p != NULL; p = p->next) {
	item = get_product_root(p->name);
	if (item == NULL)
	    continue;

	quantity      = var_as_integer(p, 0);
	item_price    = get_var_as_float(item, "TOTAL_DISCOUNTED_PRICE", 0.00);
	item_weight   = get_var_as_float(item, "TOTAL_WEIGHT", 0.00);

	tmp_str = get_var_as_string(item, "SHIPPING");

	/* if product SHIPPING field is empty, run over the rules file for this item */
	if (strlen(trim_ws(tmp_str)) == 0) { /* JFS 20071213 (!*tmp_str) ambiguous */
	    shippable = TRUE;
	} else if (*tmp_str == '+') {
	    /* if product SHIPPING field begins with '+' run rules over the item */
	    tmp_str++;
	    shippable = FALSE;
	    force_rules = TRUE;
	} else {
	    shippable = FALSE;
	}

	/* if '_' precedes the number, use that for total line shipping */
	/* (ie. don't multiply by the quantity) */
	/* check item_shipping below just to prevent float corruption */

	line_shipping = 0.00;

	if (*tmp_str == '_') {
	    item_shipping = strtod(tmp_str + 1, (char **)NULL);
	    if (item_shipping)
		line_shipping = item_shipping;
	} else {
	    item_shipping = strtod(tmp_str, (char **)NULL);
	    if (item_shipping)
		line_shipping = my_roundup(item_shipping * quantity);
	}

	/* set this to line_shipping, not item_shipping <19981022> */
	set_var(item, "TOTAL_SHIPPING", TYPE_F, line_shipping);

	/* increment total_shipping with the line_shipping amount */
	if (line_shipping > 0.00) /* only add a positive shipping amount */
	    total_shipping += line_shipping;

	/* possibly add totals for rules files */
	if (shippable) {
	    shippable_items++;
	    shippable_quantity += quantity;
	    shippable_price    += item_price;
	    shippable_weight   += item_weight;
	}
    }

    set_var(DICT_TOTALS, "UHS_SKUID", TYPE_NUM, shippable_items);
    set_var(DICT_TOTALS, "UHS_QUANTITY", TYPE_NUM, shippable_quantity);
    set_var(DICT_TOTALS, "UHS_PRICE", TYPE_F, shippable_price);
    set_var(DICT_TOTALS, "UHS_WEIGHT", TYPE_F, shippable_weight);

    set_var(DICT_CONFIG, "SHIP_METHOD_TAXABLE", TYPE_NUM, 0);

    set_var(DICT_TOTALS, "SHIPPING", TYPE_F, total_shipping);

    if (force_rules || shippable_items > 0) /* JFS shippable items must be positive */
	total_shipping = get_shipping(total_shipping);

    set_var(DICT_TOTALS, "SHIPPING", TYPE_F, total_shipping);

    return total_shipping;
}

double tally_surcharge(void)
{
    double    total_surcharge = 0.0;
    char     *sn = NULL;

    total_surcharge = get_surcharge();
    set_var(DICT_TOTALS, "SURCHARGE", TYPE_F, total_surcharge);

    sn = get_var_as_string(DICT_CONFIG, "MY_SURCHARGE");
    if (*sn) {
	do_api_script(sn);
	total_surcharge = get_var_as_float(DICT_TOTALS, "SURCHARGE", 0.00);
    }

    return total_surcharge;
}

double tally_credit(void)
{
    double    total_credit = 0.0;
    char     *sn = NULL;

    total_credit = get_credit();
    set_var(DICT_TOTALS, "CREDIT", TYPE_F, total_credit);

    sn = get_var_as_string(DICT_CONFIG, "MY_CREDIT");
    if (*sn) {
	do_api_script(sn);
	total_credit = get_var_as_float(DICT_TOTALS, "CREDIT", 0.00);
    }

    collect_coupons(FALSE);

    total_credit = get_var_as_float(DICT_TOTALS, "CREDIT", 0.00);
    return total_credit;
}

/*******************************************************************/
/* Rules Parsers ***************************************************/
/*******************************************************************/

void get_tweaked(Var *requested)
{
     Var          *v = NULL, *prodroot = NULL;
     Text         *unbroken = NULL, *rendered = NULL;
     TextString   *ts = NULL;
     Stream       *s = NULL;
     ColonBlow     cb;
     static Text  *raw = NULL;
     static int    bother_tweaking = -1, tweaking_now = 0;

     if (tweaking_now) { return; }

     if (bother_tweaking == -1) {
	  char *fn = NULL;

	  fn = get_rules_pathname("tweak.rules");
	  raw = read_HZML_File(fn);
	  my_free(fn);

	  bother_tweaking = raw ? 1 : 0;
     }

     if (!bother_tweaking)
	  return;

     tweaking_now = 1;

     for (s = new_stream(128), v = requested->next; v; v = v->next) {
	  stream_puts(s, var_name(v));
	  stream_putc(s, ';');
     }
     set_var(DICT_HAZEL, "TWEAKABLE", TYPE_STR, empty_stream(s));

     /* We do the rendering and line-breaking `manually' here to
      * avoid the overhead of setting TWEAKABLE above until we know
      * we have a rules file to read.
      * `raw' is static, remaining here for next tweak.
      *
      * 2006-06-04 meb: the 2nd arg 'TRUE' is to suppress rendering 
      * on lines that beg with a hash mark. */
     unbroken = render_HZML_Text(raw, TRUE);
     rendered = break_text(unbroken);
     free_text(unbroken);

     for (prodroot = NULL, ts = rendered->first; ts; ts = ts->next) {
	  if (explode_colon(":", '#', ts->v, &cb)) {
	       ;  /* no pair found */
	  } else if (strisame(cb.key, "SKUID")) {
	       prodroot = new_or_existing_product(cb.val);
	  } else if (prodroot) {
	       set_var(prodroot, cb.key, TYPE_STR, my_strdup(cb.val));
	  }
     }

     free_text(rendered);
     tweaking_now = 0;
}

double get_surcharge(void)
{
    char          buffer[MAX_RULES_FILE_LINE_LEN+1], *fn;
    Var          *tmp = NULL;
    Text         *tmp_notes = NULL, *rendered = NULL;
    TextString   *ts = NULL;
    double        cmp_result = 0.00, so_far = 0.00, tmp_float = 0.00;
    RULEDATA     *rule = NULL;
    rulecmp_t     htype;

    fn = get_rules_pathname("surcharge.rules");
    rendered = get_possibly_HZMLified_Rules(fn, should_HZMLify_rules("surcharge"));
    my_free(fn);

    if (rendered == NULL)
	return so_far;

    tmp_notes = new_text(NULL);
    rule = new_RULEDATA();

    for (ts = rendered->first; ts != NULL; ts = ts->next) {
	strncpy(buffer, ts->v, MAX_RULES_FILE_LINE_LEN);
	buffer[MAX_RULES_FILE_LINE_LEN] = 0;

	if (!get_rule(buffer, rule))
	    continue;

	htype = get_common_headval(rule->header, &tmp);

	switch (htype) {
	case RCT_STR:
	    cmp_result = rulecmp_string(tmp, rule->lval);
	    break;
	case RCT_SSTR:
	    cmp_result = rulecmp_search_string(tmp, rule->lval);
	    break;
	case RCT_NUM:
	    cmp_result = rulecmp_num(tmp, rule->lval);
	    break;
	case RCT_ZIP:
	    cmp_result = rulecmp_zip(tmp, rule->lval);
	    break;
	case RCT_WDAY:
	    cmp_result = rulecmp_weekday(rule->lval);
	    break;
	case RCT_TIME:
	    cmp_result = rulecmp_time(rule->lval);
	    break;
	case RCT_DATE:
	    cmp_result = rulecmp_date(rule->lval);
	    break;
	default:
	    cmp_result = -1.0; /*  die with an error? */
	}

	if (rule->not) {
	    if (cmp_result >= 0.0)
		continue;
	} else if (cmp_result < 0.0)
	    continue;

	if (rule->err != NULL) {
	    possible_rules_death(rule->err);
	    continue;
	}

	if (rule->reset) {
	    so_far = 0.0;

	    free_text(tmp_notes);
	    tmp_notes = new_text(NULL);
	}

	tmp_float = atof(rule->rval);

	switch (rule->action) {
	case 'x':
	    if (htype == RCT_NUM) {
		so_far += my_roundup(cmp_result * tmp_float);
	    } else {
		so_far = my_roundup(so_far * tmp_float);
	    }

	    if (rule->note != NULL)
		text_addstring(tmp_notes, my_strdup(triml_ws(rule->note)));
	    break;
	case '+': /* fall through */
	case '?':
	    so_far += tmp_float;

	    if (rule->note != NULL)
		text_addstring(tmp_notes, my_strdup(triml_ws(rule->note)));
	    break;
	}

	if (rule->stop)
	    break;
    }

    free_text(rendered);

    free_RULEDATA(rule);

    for (ts = tmp_notes->first; ts != NULL; ts = ts->next)
	addnote(ts->v);

    free_text(tmp_notes);

    return so_far;
}

double get_credit(void)
{
    char          buffer[MAX_RULES_FILE_LINE_LEN+1];
    char         *fn = NULL;
    Var          *tmp = NULL;
    Text         *tmp_notes = NULL, *rendered = NULL;
    TextString   *ts = NULL;
    double        cmp_result = 0.00, so_far = 0.00, tmp_float = 0.00;
    RULEDATA     *rule = NULL;
    rulecmp_t     htype;

    fn = get_rules_pathname("credit.rules");
    rendered = get_possibly_HZMLified_Rules(fn, should_HZMLify_rules("credit"));
    my_free(fn);

    if (rendered == NULL)
	return so_far;

    tmp_notes = new_text(NULL);
    rule = new_RULEDATA();

    for (ts = rendered->first; ts != NULL; ts = ts->next) {
	strncpy(buffer, ts->v, MAX_RULES_FILE_LINE_LEN);
	buffer[MAX_RULES_FILE_LINE_LEN] = 0;

	if (!get_rule(buffer, rule))
	    continue;

	htype = get_common_headval(rule->header, &tmp);

	switch (htype) {
	case RCT_STR:
	    cmp_result = rulecmp_string(tmp, rule->lval);
	    break;
	case RCT_SSTR:
	    cmp_result = rulecmp_search_string(tmp, rule->lval);
	    break;
	case RCT_NUM:
	    cmp_result = rulecmp_num(tmp, rule->lval);
	    break;
	case RCT_ZIP:
	    cmp_result = rulecmp_zip(tmp, rule->lval);
	    break;
	case RCT_WDAY:
	    cmp_result = rulecmp_weekday(rule->lval);
	    break;
	case RCT_TIME:
	    cmp_result = rulecmp_time(rule->lval);
	    break;
	case RCT_DATE:
	    cmp_result = rulecmp_date(rule->lval);
	    break;
	default:
	    cmp_result = -1.0; /*  die with an error? */
	}

	if (rule->not) {
	    if (cmp_result >= 0.0)
		continue;
	} else if (cmp_result < 0.0)
	    continue;

	if (rule->err != NULL) {
	    possible_rules_death(rule->err);
	    continue;
	}

	if (rule->reset) {
	    so_far = 0.0;

	    free_text(tmp_notes);
	    tmp_notes = new_text(NULL);
	}

	tmp_float = atof(rule->rval);

	switch (rule->action) {
	case '+':
	case '?':
	    so_far += tmp_float;

	    if (rule->note != NULL)
		text_addstring(tmp_notes, my_strdup(triml_ws(rule->note)));
	    break;
	}

	if (rule->stop)
	    break;
    }

    free_text(rendered);

    free_RULEDATA(rule);

    for (ts = tmp_notes->first; ts != NULL; ts = ts->next)
	addnote(ts->v);

    free_text(tmp_notes);

    return so_far;
}

double get_discount(Discount *d)
{
    char          buffer[MAX_RULES_FILE_LINE_LEN+1];
    char         *fn = NULL;
    Var          *tmp = NULL;
    Text         *tmp_notes = NULL, *rendered = NULL;
    TextString   *ts = NULL;
    double        cmp_result = 0.00, so_far = 0.00, tmp_float = 0.00;
    double        so_flat = 0.00;
    RULEDATA     *rule = NULL;
    rulecmp_t     htype;

    fn = get_rules_pathname("discount.rules");
    rendered = get_possibly_HZMLified_Rules(fn, should_HZMLify_rules("discount"));
    my_free(fn);

    if (rendered == NULL)
	return so_far;

    tmp_notes = new_text(NULL);
    rule = new_RULEDATA();

    for (ts = rendered->first; ts != NULL; ts = ts->next) {
	strncpy(buffer, ts->v, MAX_RULES_FILE_LINE_LEN);
	buffer[MAX_RULES_FILE_LINE_LEN] = 0;

	if (!get_rule(buffer, rule))
	    continue;

	htype = get_discount_headval(rule->header, &tmp);

	switch (htype) {
	case RCT_STR:
	    cmp_result = rulecmp_string(tmp, rule->lval);
	    break;
	case RCT_SSTR:
	    cmp_result = rulecmp_search_string(tmp, rule->lval);
	    break;
	case RCT_NUM:
	    cmp_result = rulecmp_num(tmp, rule->lval);
	    break;
	case RCT_ZIP:
	    cmp_result = rulecmp_zip(tmp, rule->lval);
	    break;
	case RCT_WDAY:
	    cmp_result = rulecmp_weekday(rule->lval);
	    break;
	case RCT_TIME:
	    cmp_result = rulecmp_time(rule->lval);
	    break;
	case RCT_DATE:
	    cmp_result = rulecmp_date(rule->lval);
	    break;
	default:
	    cmp_result = -1.0; /*  die with an error? */
	}

	if (rule->not) {
	    if (cmp_result >= 0.0)
		continue;
	} else if (cmp_result < 0.0)
	    continue;

	if (rule->err != NULL) {
	    possible_rules_death(rule->err);
	    continue;
	}

	if (rule->reset) {
	    so_far = 0.0;

	    free_text(tmp_notes);
	    tmp_notes = new_text(NULL);
	}

	tmp_float = atof(rule->rval);
	if (rule->action == '-') {
	    so_flat += tmp_float;

	    if (rule->note != NULL)
		text_addstring(tmp_notes, my_strdup(triml_ws(rule->note)));
	} else if (rule->action == '+') {
	    so_far += tmp_float;

	    if (rule->note != NULL)
		text_addstring(tmp_notes, my_strdup(triml_ws(rule->note)));
	} else if (tmp_float > so_far) {
	    so_far  = tmp_float;

	    free_text(tmp_notes);
	    tmp_notes = new_text(NULL);

	    if (rule->note != NULL)
		text_addstring(tmp_notes, my_strdup(triml_ws(rule->note)));
	}

	if (rule->stop)
	    break;
    }

    free_text(rendered);

    free_RULEDATA(rule);

    for (ts = tmp_notes->first; ts != NULL; ts = ts->next)
	addnote(ts->v);

    free_text(tmp_notes);

    d->percent = so_far;
    d->flat = so_flat;

    return so_far;
}

double get_tax(void)
{
    char          buffer[MAX_RULES_FILE_LINE_LEN+1];
    char         *fn = NULL;
    Var          *tmp = NULL;
    Text         *tmp_notes = NULL, *rendered = NULL;
    TextString   *ts = NULL;
    double        cmp_result = 0.00, so_far = 0.00;
    RULEDATA     *rule = NULL;
    rulecmp_t     htype;

    fn = get_rules_pathname("sales_tax.rules");
    rendered = get_possibly_HZMLified_Rules(fn, should_HZMLify_rules("tax") || should_HZMLify_rules("sales_tax"));
    my_free(fn);

    if (rendered == NULL)
	return so_far;

    tmp_notes = new_text(NULL);
    rule = new_RULEDATA();

    for (ts = rendered->first; ts != NULL; ts = ts->next) {
	strncpy(buffer, ts->v, MAX_RULES_FILE_LINE_LEN);
	buffer[MAX_RULES_FILE_LINE_LEN] = 0;

	if (!get_rule(buffer, rule))
	    continue;

	htype = get_tax_headval(rule->header, &tmp);

	switch (htype) {
	case RCT_STR:
	    cmp_result = rulecmp_string(tmp, rule->lval);
	    break;
	case RCT_SSTR:
	    cmp_result = rulecmp_search_string(tmp, rule->lval);
	    break;
	case RCT_NUM:
	    cmp_result = rulecmp_num(tmp, rule->lval);
	    break;
	case RCT_ZIP:
	    cmp_result = rulecmp_zip(tmp, rule->lval);
	    break;
	case RCT_WDAY:
	    cmp_result = rulecmp_weekday(rule->lval);
	    break;
	case RCT_TIME:
	    cmp_result = rulecmp_time(rule->lval);
	    break;
	case RCT_DATE:
	    cmp_result = rulecmp_date(rule->lval);
	    break;
	default:
	    cmp_result = -1.0; /*  die with an error? */
	}

	if (rule->not) {
	    if (cmp_result >= 0.0)
		continue;
	} else if (cmp_result < 0.0)
	    continue;

	if (rule->err != NULL) {
	    possible_rules_death(rule->err);
	    continue;
	}

	if (rule->reset) {
	    so_far = 0.0;

	    free_text(tmp_notes);
	    tmp_notes = new_text(NULL);
	}

	so_far += atof(rule->rval);
	if (rule->note != NULL)
	    text_addstring(tmp_notes, my_strdup(triml_ws(rule->note)));

	if (rule->stop)
	    break;
    }

    free_text(rendered);
    free_RULEDATA(rule);

    for (ts = tmp_notes->first; ts != NULL; ts = ts->next)
	addnote(ts->v);
    free_text(tmp_notes);

    return so_far;
}

/*
 * Parse rules files to get shipping total.
 *
 * Return shipping amount as a double.
 */
double get_shipping(double so_far)
{
    char          buffer[MAX_RULES_FILE_LINE_LEN+1];
    char         *fn = NULL, *ship_method = NULL, *tmp_str = NULL;
    Var          *tmp = NULL;
    Text         *tmp_notes = NULL, *rendered = NULL;
    TextString   *ts = NULL;
    double        cmp_result = 0.0;
    RULEDATA     *rule = NULL;
    rulecmp_t     htype;

    /* The checking here should probably be handled by field.rules. */

    tmp_str = get_var_as_string(DICT_SHOPPER, "SHIP_METHOD");
    if (!(*tmp_str)) {
	set_dict_shopper_safe("SHIP_METHOD_NAME", TYPE_NULL, NULL);
	return so_far;
    }

    ship_method = tmp_str;

    tmp_str = dupsprintf("shipping/%s.rules", ship_method);
    fn = get_rules_pathname(tmp_str);
    if (!fn_exists(fn, "r")) {
	if (get_var_as_boolean(DICT_CONFIG, "FORBID_MISSING_SHIPPING_RULES")) {
	    write_client();
	    croak_custom_message("MISSING_SHIPPING_RULES", "error", "Failed to open \"%fn\" for shipping method \"%HZE_SHIP_METHOD\".  Contact the merchant at %HZM_STORE_EMAIL to report this error.", TRUE, "%fn", fn, NULL);
	}

	return so_far;
    }

    my_free(tmp_str);
    rendered = get_possibly_HZMLified_Rules(fn, should_HZMLify_rules("shipping"));
    my_free(fn);

    if (rendered == NULL)
	return so_far;

    tmp_notes = new_text(NULL);
    rule = new_RULEDATA();

    for (ts = rendered->first; ts != NULL; ts = ts->next) {
	strncpy(buffer, ts->v, MAX_RULES_FILE_LINE_LEN);
	buffer[MAX_RULES_FILE_LINE_LEN] = 0;

	/*hzdebug(">%s", buffer);*/

	if (!get_rule(buffer, rule))
	    continue;

	if (strsame(rule->header, "PROPERTIES")) {
	    if (strsame(rule->lval, "NAME"))
		set_dict_shopper_safe("SHIP_METHOD_NAME", TYPE_STR, my_strdup(rule->rval));
	    else if (strsame(rule->lval, "TAXABLE"))
		set_var(DICT_CONFIG, "SHIP_METHOD_TAXABLE", TYPE_NUM, is_true(rule->rval) ? 1 : 0);

	    continue;
	}

	htype = get_ship_headval(rule->header, &tmp);

	switch (htype) {
	case RCT_STR:
	    cmp_result = rulecmp_string(tmp, rule->lval);
	    break;
	case RCT_SSTR:
	    cmp_result = rulecmp_search_string(tmp, rule->lval);
	    break;
	case RCT_NUM:
	    cmp_result = rulecmp_num(tmp, rule->lval);
	    break;
	case RCT_ZIP:
	    cmp_result = rulecmp_zip(tmp, rule->lval);
	    break;
	case RCT_WDAY:
	    cmp_result = rulecmp_weekday(rule->lval);
	    break;
	case RCT_TIME:
	    cmp_result = rulecmp_time(rule->lval);
	    break;
	case RCT_DATE:
	    cmp_result = rulecmp_date(rule->lval);
	    break;
	default:
	    cmp_result = -1.0; /* maybe die with an error */
	}

	if (rule->not) {
	    if (cmp_result >= 0.0)
		continue;
	} else if (cmp_result < 0.0) {
	    continue;
	}

	if (rule->err != NULL) {
	    possible_rules_death(rule->err);
	    continue;
	}

	if (rule->reset) {
	    so_far = 0.0;

	    free_text(tmp_notes);
	    tmp_notes = new_text(NULL);
	}

	switch (rule->action) {
	case 'x':
	    if (htype == RCT_NUM)
		so_far += my_roundup(cmp_result * (double)atof(rule->rval));
	    else
		so_far = my_roundup(so_far * (double)atof(rule->rval));

	    if (rule->note != NULL)
		text_addstring(tmp_notes, my_strdup(triml_ws(rule->note)));
	    break;
	case '+': /* Fall through */
	case '?':
	    so_far += (double)atof(rule->rval);

	    if (rule->note != NULL)
		text_addstring(tmp_notes, my_strdup(triml_ws(rule->note)));
	    break;
	}

	if (rule->stop)
	    break;
    }

    free_RULEDATA(rule);
    free_text(rendered);

    for (ts = tmp_notes->first; ts != NULL; ts = ts->next)
	addnote(ts->v);

    free_text(tmp_notes);

    return so_far;
}

/*******************************************************************/
/***** Rule Comparison Routines ************************************/
/*******************************************************************/

#define rulecmp_wild(x)     (((x) && !strcmp(x, "*")) ? 1 : 0)

double rulecmp_search_string(Var *constant, char *x)
{
    char  *c = NULL;

    if (rulecmp_wild(x)) { return 1.0; }

    c = var_as_string(constant);
    return search_comp(c, x) ? 1.0 : -1.0;
}

double rulecmp_string(Var *constant, char *x)
{
    char  *c = NULL;

    if (rulecmp_wild(x)) { return 1.0; }

    c = var_as_string(constant);
    return (*c) ? (striword(x, c) ? 1.0 : -1.0) : -1.0;
}

double rulecmp_weekday(char *x)
{
    char  *c = NULL;

    if (rulecmp_wild(x)) { return 1.0; }

    c = get_rule_weekday();
    return (*c) ? (striword(x, c) ? 1.0 : -1.0) : -1.0;
}

int rulecmp_int(Var *constant, char *x)
{
    ColonBlow f;
    int       min_f = -1, max_f = -1, c = 0;
    int       sl_range = 0;

    if (rulecmp_wild(x)) { return 1.0; }

    c = var_as_integer(constant, -1);

    if (c == -1) { return -1; }

    if ((sl_range = strlen(x)) && (x[sl_range-1] == '+'))  {
	x[sl_range-1] = 0;
	min_f = atoi(x);
    } else if (explode_colon("-", '#', x, &f))  {
	min_f = max_f = atoi(x);
    } else {
	if (*f.key)
	    min_f = atoi(f.key);
	if (*f.val)
	    max_f = atoi(f.val);
    }

    if (min_f == -1)
	return (c <= max_f) ? c : -1;
    if (max_f == -1)
	return (c >= min_f) ? c : -1;

    return ((c >= min_f) && (c <= max_f)) ? c : -1;
}

double rulecmp_zip(Var *constant, char *x)
{
    char *remainder = NULL;

    if (rulecmp_wild(x)) { return 1.0; }

    if (strchr(x, '|')) {
	/* explicit string choices */
	return rulecmp_string(constant, x);
    } else if (strtol(x, &remainder, 10) && ((remainder == NULL) || 
	      ((*remainder == '-') && atoi(remainder)))) {
	/* all numeric, or two numerics around a range specifier */
	return rulecmp_num(constant, x);
    }

    /* assume it's a string */
    return rulecmp_string(constant, x);
}

double rulecmp_num(Var *constant, char *x)
{
    ColonBlow f;
    double    min_f = -1.0, max_f = -1.0, c = 0.0;
    int       sl_range = 0;

    if (rulecmp_wild(x)) { return 1.0; }

    c = var_as_float(constant, -1.0);

    /*printf("rulecmp_num(%f, \"%s\");\n", c, x);*/

    if (c == -1.0)
	return -1.0;

    if ((sl_range = strlen(x)) && (x[sl_range-1] == '+')) {
	x[sl_range-1] = 0;
	min_f = (double)atof(x);
    } else if (explode_colon("-", '#', x, &f))  {
	min_f = max_f = (double)atof(x);
    } else {
	if (*f.key)
	    min_f = (double)atof(f.key);
	if (*f.val)
	    max_f = (double)atof(f.val);
    }

/*     printf("minf = %f; maxf = %f;\n", min_f, max_f); */

    c = my_roundup(c);

    if (min_f == -1.0)
	return (c <= max_f) ? c : -1.0;
    if (max_f == -1.0)
	return (c >= min_f) ? c : -1.0;

    return ((c >= min_f) && (c <= max_f)) ? c : -1.0;
}

double rulecmp_datetime(char *range, char *current)
{
    ColonBlow   f;
    char        tmp[48];
    char       *now_date = NULL, *min_date = NULL, *max_date = NULL;
    int         sl_range = 0, sl_now = 0, sl_min = 0, sl_max = 0;
    int         a = 0, b = 0;

    if (rulecmp_wild(range)) { return 1.0; }

    now_date = current;

    /*hzdebug("rulecmp_datetime(\"%s\", \"%s\");", range, current);*/

    if ((sl_range = strlen(range)) && (range[sl_range-1] == '+')) {
	int i;

	range[sl_range-1] = 0;
	trimr_ws(range);
	sl_range = min(strlen(range), 48);

        /*hzdebug("Reset range to \"%s\";", range);*/

	for (i = 0; i < sl_range; i++)
	    tmp[i] = '9';
	tmp[i] = 0;

        /*hzdebug("Setting max_date to \"%s\";", tmp);*/

	min_date = range;
	max_date = tmp;
    } else if (explode_colon("-", '#', range, &f)) {
	min_date = range;
	max_date = range;
    } else {
	min_date = f.key;
	max_date = f.val;
    }

    sl_now = strlen(now_date);

    sl_min = strlen(min_date);
    if (sl_min > sl_now) { return -1.0; }

    sl_max = strlen(max_date);
    if (sl_max > sl_now) { return -1.0; }

    for (a = 0, b = sl_now - sl_min; a < sl_min; a++, b++)
	if ((min_date[a] == '.') || (min_date[a] == '?'))
	    min_date[a] = now_date[b];

    a = atoi(now_date + (sl_now - sl_min));
    b = atoi(min_date);
    /*hzdebug("min_date = \"%s\"; now(a = %d) vs min(b = %d);", min_date, a, b);*/

    if (a < b) { return -1.0; }

    for (a = 0, b = sl_now - sl_max; a < sl_max; a++, b++)
	if ((max_date[a] == '.') || (max_date[a] == '?'))
	    max_date[a] = now_date[b];

    a = atoi(now_date + (sl_now - sl_max));
    b = atoi(max_date);
    /*hzdebug("max_date = \"%s\"; now(a = %d) vs max(b = %d);", max_date, a, b);*/

    if (a > b) { return -1.0; }

    /*hzdebug("successful date match");*/

    return 1.0;
}

char  *get_rule_weekday(void)
{
    static char *today = NULL;
    time_t      seconds = 0;
    struct tm  *mytime;

    if (today != NULL)   /*  cached */
	return today;

    seconds = time(NULL);
    mytime  = localtime(&seconds);

    switch (mytime->tm_wday) {
    case 0:
	today = "SUN";
	break;
    case 1:
	today = "MON";
	break;
    case 2:
	today = "TUE";
	break;
    case 3:
	today = "WED";
	break;
    case 4:
	today = "THU";
	break;
    case 5:
	today = "FRI";
	break;
    case 6:
	today = "SAT";
	break;
    }

    return today;
}

/*******************************************************************/
/* Rule Header Parsing *********************************************/
/*******************************************************************/

rulecmp_t get_common_headval(const char *header, Var **tmp)
{
    char      *h = NULL, *r = NULL, *v = NULL;
    rulecmp_t  rct = RCT_UNKNOWN;

    if (*header == '*') {
	 /** 20040630: Quick and Lazy check for wildcard headval. **/
	 *tmp = NULL;
	 return rct;
    } else if (strsame(header, "WEEKDAY")) { /*  times are static elsewhere */
	*tmp = NULL;
	return RCT_WDAY;
    } else if (strsame(header, "PERIOD") || strsame(header, "DATE")) {
	*tmp = NULL;
	return RCT_DATE;
    } else if (strsame(header, "TIME")) {
	*tmp = NULL;
	return RCT_TIME;
    }

    if ((r = strrchr(header, ';')) == NULL)
	return rct;

    h  = strdupuntil(header, r);
    r += 1;

    if (strsame(r, "STR"))
	rct = RCT_STR;
    else if (strsame(r, "SSTR"))
	rct = RCT_SSTR;
    else if (strsame(r, "NUM") || strsame(r, "INT"))
	rct = RCT_NUM;
    else if (strsame(r, "WDAY"))
	rct = RCT_WDAY;
    else if (strsame(r, "TIME"))
	rct = RCT_TIME;
    else if (strsame(r, "DATE"))
	rct = RCT_DATE;
    else if (strsame(r, "ZIP"))
	rct = RCT_ZIP;
    else
	goto get_common_headval_END;  /* error: free and return default  */

    /* This demonstrates the need for a real Var which merely holds
     * a value rather than playing double-duty as a Hash entry.
     * This is a bit computationally expensive, but at least saves
     * leakage by holding the (temporary and atomic) rule header in
     * one place, to be overwritten later.
     * If rules are ever nested, this will be a problem.  Of course,
     * when rules allow nesting, it'll be a REAL SCRIPTING LANGUAGE
     * rather than this blinders-on-a-raging-trotter bullshit.
     */

    v = hzmlsub(h);
    set_var(DICT_CONFIG, "TEMP_RULE_HEADER", TYPE_STR, v);
    *tmp = get_var(DICT_CONFIG, "TEMP_RULE_HEADER");

    get_common_headval_END:
    my_free(h);

    return rct;
}

rulecmp_t get_discount_headval(const char *header, Var **tmp)
{
    rulecmp_t   rct;

    if ((rct = get_common_headval(header, tmp)) != RCT_UNKNOWN)
	return rct;

    if (strsame(header, "PRICE") || strsame(header, "COST") || strsame(header, "MERCH")) {
	*tmp = get_var(DICT_TOTALS, "DISCOUNTABLE_PRICE");
	return RCT_NUM;
    } else if (strsame(header, "WEIGHT")) {
	*tmp = get_var(DICT_TOTALS, "DISCOUNTABLE_WEIGHT");
	return RCT_NUM;
    } else if (strsame(header, "QUANTITY")) {
	*tmp = get_var(DICT_TOTALS, "DISCOUNTABLE_QUANTITY");
	return RCT_NUM;
    } else if (strbeg(header, "SKUID") || strsame(header, "ITEMS")) {
	*tmp = get_var(DICT_TOTALS, "DISCOUNTABLE_SKUID");
	return RCT_NUM;
    } else if (strsame(header, "STATE")) {
	*tmp = get_var(DICT_SHOPPER, "BILL_STATE");
	return RCT_STR;
    } else if (strsame(header, "COUNTRY")) {
	*tmp = get_var(DICT_SHOPPER, "BILL_COUNTRY");
	return RCT_STR;
    } else if (strsame(header, "POSTAL_CODE")) {
	*tmp = get_var(DICT_SHOPPER, "BILL_POSTAL_CODE");
	return RCT_ZIP;
    }

    return RCT_UNKNOWN;
}

rulecmp_t get_tax_headval(const char *header, Var **tmp)
{
    rulecmp_t   rct;

    if ((rct = get_common_headval(header, tmp)) != RCT_UNKNOWN)
	return rct;

    if (strsame(header, "REGION")) {
	*tmp = get_var(DICT_SHOPPER, "TAX_REGION");
	return RCT_STR;
    } else if (strsame(header, "STATE")) {
	*tmp = get_var(DICT_SHOPPER, "BILL_STATE");
	return RCT_STR;
    } else if (strsame(header, "COUNTRY")) {
	*tmp = get_var(DICT_SHOPPER, "BILL_COUNTRY");
	return RCT_STR;
    } else if (strsame(header, "POSTAL_CODE")) {
	*tmp = get_var(DICT_SHOPPER, "BILL_POSTAL_CODE");
	return RCT_ZIP;
    } else if (strsame(header, "SHIP_REGION")) {
	*tmp = get_var(DICT_SHOPPER, "SHIP_REGION");
	return RCT_STR;
    } else if (strsame(header, "SHIP_STATE")) {
	*tmp = get_var(DICT_SHOPPER, "SHIP_STATE");
	return RCT_STR;
    } else if (strsame(header, "SHIP_COUNTRY")) {
	*tmp = get_var(DICT_SHOPPER, "SHIP_COUNTRY");
	return RCT_STR;
    } else if (strsame(header, "SHIP_POSTAL_CODE")) {
	*tmp = get_var(DICT_SHOPPER, "SHIP_POSTAL_CODE");
	return RCT_ZIP;
    }

    return RCT_UNKNOWN;
}

rulecmp_t get_ship_headval(const char *header, Var **tmp)
{
    rulecmp_t   rct;

    if ((rct = get_common_headval(header, tmp)) != RCT_UNKNOWN)
	return rct;

    if (strsame(header, "PRICE") || strsame(header, "COST") || strsame(header, "MERCH")) {
	*tmp = get_var(DICT_TOTALS, "UHS_PRICE");
	return RCT_NUM;
    } else if (strsame(header, "WEIGHT")) {
	*tmp = get_var(DICT_TOTALS, "UHS_WEIGHT");
	return RCT_NUM;
    } else if (strsame(header, "QUANTITY")) {
	*tmp = get_var(DICT_TOTALS, "UHS_QUANTITY");
	return RCT_NUM;
    } else if (strbeg(header, "SKUID") || strsame(header, "ITEMS")) {
	*tmp = get_var(DICT_TOTALS, "UHS_SKUID");
	return RCT_NUM;
    } else if (strsame(header, "REGION")) {
	*tmp = get_var(DICT_SHOPPER, "SHIP_REGION");
	return RCT_STR;
    } else if (strsame(header, "STATE")) {
	*tmp = get_var(DICT_SHOPPER, "SHIP_STATE");
	return RCT_STR;
    } else if (strsame(header, "COUNTRY")) {
	*tmp = get_var(DICT_SHOPPER, "SHIP_COUNTRY");
	return RCT_STR;
    } else if (strsame(header, "POSTAL_CODE")) {
	*tmp = get_var(DICT_SHOPPER, "SHIP_POSTAL_CODE");
	return RCT_ZIP;
    }

    return RCT_UNKNOWN;
}

/*******************************************************************/
/* Custom Rules Processing *****************************************/
/*******************************************************************/

int maybe_get_custom_rules(void)
{
    static int loaded = -1;

    if (loaded == -1)
	loaded = get_custom_rules();

    return loaded;
}


int get_custom_rules(void)
{
    char         buffer[MAX_RULES_FILE_LINE_LEN+1];
    char        *fn = NULL, *myline = NULL, *p = NULL, *header = NULL;
    ColonBlow    f;
    size_t       mylen = 0;
    Text        *rendered = NULL;
    TextString  *ts = NULL;

    fn = get_rules_pathname("custom.rules");
    rendered = get_possibly_HZMLified_Rules(fn, FALSE);
    my_free(fn);

    if (rendered == NULL)
	return 1;

    for (ts = rendered->first; ts != NULL; ts = ts->next) {
	strncpy(buffer, ts->v, MAX_RULES_FILE_LINE_LEN);
	buffer[MAX_RULES_FILE_LINE_LEN] = 0;

	if ((p = strchr(buffer, '#')) != NULL)
	    *p = MY_NULL_CHAR;

	myline = trim_ws(buffer);
	mylen  = strlen(myline);

	if (mylen == 0)
	    continue;

	if ((*myline == '[') && (*(myline + mylen - 1) == ']')) {
	    *(myline + mylen - 1) = MY_NULL_CHAR;
	    myline++;

	    if (header != NULL)
		my_free(header);

	    header = my_strdup(UPPERCASE(myline)); /*  gotta dup this */

	    continue;
	}

	if (explode_colon(":", '#', buffer, &f))
	    continue;

	if (header == NULL)  /*  maybe check for this in others? */
	    continue;

	if (strsame(header, "LOOPNAMES")) {
	    set_var(DICT_LOOPNAMES, UPPERCASE(f.key),
		    TYPE_STR, my_strdup(f.val));

	    continue;
	}

	if (strsame(header, "NAMES")) {
	    set_var(DICT_NAMES, UPPERCASE(f.key),
		    TYPE_STR, my_strdup(f.val));

	    continue;
	}

	if (strsame(header, "MESSAGES")) {
	    set_var(DICT_MESSAGES, UPPERCASE(f.key),
		    TYPE_STR, my_strdup(f.val));

	    continue;
	}
    }

    free_text(rendered);

    return 0;
}

int maybe_get_currency_rules(void)
{
    static int loaded = -1;

    if (loaded == -1)
	loaded = get_currency_rules();

    return loaded;
}

int get_currency_rules(void)
{
    char         buffer[MAX_RULES_FILE_LINE_LEN+1];
    char        *fn = NULL;
    ColonBlow    f;
    Text        *rendered = NULL;
    TextString  *ts = NULL;

    fn = get_rules_pathname("currency.rules");
    rendered = get_possibly_HZMLified_Rules(fn, FALSE);
    my_free(fn);

    if (rendered == NULL)
	return 1;

    for (ts = rendered->first; ts != NULL; ts = ts->next) {
	strncpy(buffer, ts->v, MAX_RULES_FILE_LINE_LEN);
	buffer[MAX_RULES_FILE_LINE_LEN] = 0;

	if (explode_colon(":", '#', buffer, &f))
	    continue;

	set_var(DICT_CURRENCY, lowercase(f.key), TYPE_STR, my_strdup(f.val));
    }

    free_text(rendered);

    return 0;
}

double convert_currency(double base, char *dst)
{
    char    *data = NULL;
    double   exchange = 0.00;

    /* Currency token 'dst' is mutated to lowercase */
    /* Negative return if no such currency available. */

    maybe_get_currency_rules();

    data = get_var_as_string(DICT_CURRENCY, lowercase(dst));
    /*hzdebug("base = %.2f; dst = \"%s\"; data = \"%s\";", base, dst, data);*/
    if (!*data)
	return (double) - 1;

    exchange = get_rule_float(data);
    if (!exchange)
	return (double) - 1;

    return my_roundup(base * exchange);
}


/*******************************************************************/
/* Field Rules Processing ******************************************/
/*******************************************************************/

void get_field_rules(const char *action)
{
    Text        *rendered = NULL;
    TextString  *ts = NULL;
    char         buffer[MAX_RULES_FILE_LINE_LEN+1];
    char        *fn = NULL, *myline = NULL, *p = NULL, *header = NULL;
    char        *mivchar = NULL;
    ColonBlow    f;
    size_t       mylen = 0;

    fn = get_rules_pathname("field.rules");

    rendered = get_possibly_HZMLified_Rules(fn, should_HZMLify_rules("field"));
    if (rendered == NULL)
	cgidie("Failed to open \"%s\" for reading.  This usually means that the value of the <TT>CAT_DIR</TT> field in your <B><TT>hazel.config</TT></B> file is incorrect. Make sure it is the full name of the directory where you installed (among others) your products file.", fn);

    my_free(fn);

    for (ts = rendered->first; ts != NULL; ts = ts->next) {
	strncpy(buffer, ts->v, MAX_RULES_FILE_LINE_LEN);
	buffer[MAX_RULES_FILE_LINE_LEN] = 0;

	if ((p = strchr(buffer, '#')) != NULL)
	    *p = MY_NULL_CHAR;

	myline = trim_ws(buffer);
	mylen  = strlen(myline);

	if (mylen == 0) {
	    ; /* nothing */
	} else if ((*myline == '[') && (*(myline + mylen - 1) == ']')) {
	    *(myline + mylen - 1) = MY_NULL_CHAR;
	    myline++;

	    if (header != NULL)
		my_free(header);

	    header = my_strdup(UPPERCASE(myline)); /*  gotta dup this */

	} else if (explode_colon(":", '#', buffer, &f)) {
	    ; /* nothing */
	} else if (header == NULL) { /*  maybe check for this in others? */
	    ; /* nothing */
	} else if (strsame(header, "MIVS")) {
	    if (isdigit(*f.val)) {
		mivchar = stralloc(1);
		mivchar[0] = (char)atoi(f.val);
		mivchar[1] = 0;
	    } else {
		mivchar = my_strdup(f.val);
	    }

	    set_var(DICT_MIVS, UPPERCASE(f.key), TYPE_STR, mivchar);
	} else if (strsame(header, "NAMES")) {
	    set_var(DICT_NAMES, UPPERCASE(f.key), TYPE_STR, my_strdup(f.val));
	} else if (strsame(header, "MESSAGES")) { /* obsolete, see custom.rules */
	    set_var(DICT_MESSAGES, UPPERCASE(f.key), TYPE_STR, my_strdup(f.val));
	} else if (!strsame(header, "ALL") && !strisame(header, action)) {
	    ; /* nothing */
	} else {
	    set_var(DICT_FIELDS, UPPERCASE(f.key), TYPE_STR, my_strdup(f.val));
	}
    }

    /* 980608: free any header allocated in the last iteration */

    if (header != NULL)
	my_free(header);

    /* 980223: these fields should never be saved */
    set_var(DICT_FIELDS, "ACTION", TYPE_STR, my_strdup("-"));
    set_var(DICT_FIELDS, "ITEM", TYPE_STR, my_strdup("-"));
    set_var(DICT_FIELDS, "TEMPLATE", TYPE_STR, my_strdup("-"));
    set_var(DICT_FIELDS, "RANDOMIZER", TYPE_STR, my_strdup("-"));
    set_var(DICT_FIELDS, "SEARCH_SPEC", TYPE_STR, my_strdup("-"));

    free_text(rendered);
}

void validate_fields(const char *action)
{
    Var     *p = NULL;
    char    *fkey = NULL, *fval = NULL, *qval = NULL, *tmp_str = NULL;
    Stream  *missing = NULL, *invalid = NULL, *msg = NULL;
    int      mcount = 0, icount = 0;
    bool_t   check_email = FALSE;
    List    *missinglist = NULL, *invalidlist = NULL;

    missinglist = new_list(1);
    invalidlist = new_list(1);

    get_field_rules(action);

    check_email = get_var_as_boolean(DICT_CONFIG, "CHECK_EMAIL");

    for (p = DICT_FIELDS; p; p = p->next) {
	fkey = p->name;
	fval = var_as_string(p);

	if (!(*fval))
	    continue;

	if (*fkey == '*') {
	     fkey++;
	     qval = "";
	} else {
	     qval = get_var_as_string(DICT_SHOPPER, fkey);
	}

	if (*qval && !strwhite(qval)) {
	    if (check_email && strstr(fkey, "EMAIL") &&
		!is_valid_inet_email(qval)) {

		if (invalid)
		    stream_add_string(invalid, ", ");
		else
		    invalid = new_stream(0);

		icount++;
		stream_add_string(invalid, fval+1);
		list_append(invalidlist,
		    create_value(TYPE_STR, dupsprintf("%s:%s", fkey, fval+1)));
	    }
	} else if (*fval == '~') {
	    tmp_str = get_var_as_string(DICT_SHOPPER, fval+1);
	    if (*tmp_str) {
		set_dict_shopper_safe(fkey, TYPE_STR, my_strdup(tmp_str));
	    }
	} else if (*fval == '=') {
	    set_dict_shopper_safe(fkey, TYPE_STR, my_strdup(fval+1));
	} else if ((*fval == '+') || (*fval == '!')) {
	    if (missing)
		stream_add_string(missing, ", ");
	    else
		missing = new_stream(0);

	    mcount++;
	    stream_add_string(missing, fval+1);
	    list_append(missinglist,
	        create_value(TYPE_STR, dupsprintf("%s:%s", fkey, fval+1)));
	}
    }

    if (missing) {
	msg = new_stream(0);

	tmp_str = empty_stream(missing);
	stream_add_string(msg, cook_custom_message("FIELDS_MISSING", 
	     "You didn't enter value(s) for <B>%f</B>.", FALSE, "%f", 
	     tmp_str, NULL));
	my_free(tmp_str);
    }

    if (invalid) {
	if (msg)
	    stream_add_string(msg, "  ");
	else
	    msg = new_stream(0);

	tmp_str = empty_stream(invalid);
	stream_add_string(msg, cook_custom_message("FIELDS_INVALID", 
	     "You entered invalid value(s) for <B>%f</B>.", FALSE, "%f", 
	     tmp_str, NULL));
	my_free(tmp_str);
    }

    if (field_rules_required_field("CREDIT_CODE") && 
        get_var_as_boolean(DICT_CONFIG, "CHECK_CCN")) {

	char *card_num = NULL;
	card_num = get_var_as_string(DICT_SHOPPER, "CREDIT_CODE");

	if ((*card_num) && invalid_credit_card(card_num)) {
	    if (msg)
		stream_add_string(msg, "  ");
	    else
		msg = new_stream(0);

	    stream_add_string(msg, cook_custom_message("CCN_INVALID", 
	        "You entered a credit card number which does not appear \
	        to be valid.", FALSE, NULL));
	    list_append(invalidlist, create_value(TYPE_STR, 
	        my_strdup("CREDIT_CODE:your credit card number")));
	}
    }

    if ((field_rules_required_field("CREDIT_MONTH") || 
        field_rules_required_field("CREDIT_YEAR")) && 
        get_var_as_boolean(DICT_CONFIG, "CHECK_CCD"))  {

	int exp_month, exp_year;
	exp_month = get_var_as_integer(DICT_SHOPPER, "CREDIT_MONTH", -1);
	exp_year  = get_var_as_integer(DICT_SHOPPER, "CREDIT_YEAR", -1);

	if ((exp_month >= 0) && (exp_year >= 0) && 
	    invalid_credit_card_date(exp_month, exp_year)) {
	    if (msg)
		stream_add_string(msg, "  ");
	    else
		msg = new_stream(0);

	    stream_add_string(msg, cook_custom_message("CCD_EXPIRED", 
	        "You entered a credit card expiration month and year in the past.", 
	        FALSE, NULL));
	    list_append(invalidlist, create_value(TYPE_STR, 
	        my_strdup("CREDIT_MONTH:the month your credit card expires")));
	    list_append(invalidlist, create_value(TYPE_STR, 
	        my_strdup("CREDIT_YEAR:the year your credit card expires")));
	}
    }


    if (!msg) {
	 free_list(missinglist);
	 free_list(invalidlist);
	 return;
    }

    write_client();

    set_var(DICT_HAZEL, "FIELDS_MISSING", TYPE_STR,
	    list_serialize(missinglist, ';'));
    set_var(DICT_HAZEL, "FIELDS_INVALID", TYPE_STR,
	    list_serialize(invalidlist, ';'));

    tmp_str = dupsprintf("%s  %s", empty_stream(msg), cook_custom_message("FIELDS_TRY_AGAIN", "Please go back and try again.", FALSE, NULL));

    croak_custom_message("INPUT_ERROR", "error", tmp_str, TRUE, NULL);
    /*cgidie("%s", tmp_str);*/
}

const char *field_rules_required_field(const char *fieldname)
{
    char *fval = NULL;

    fval = get_var_as_string(DICT_FIELDS, fieldname);

    return (*fval && ((*fval == '+') || (*fval == '!'))) ? fval + 1 : NULL;
}

bool_t field_rules_save_field(const char *fieldname)
{
    char *fval = NULL;

    fval = get_var_as_string(DICT_FIELDS, fieldname);

    return (!*fval || ((*fval != '!') && (*fval != '-')));
}

void revalidate_fields(const char *action)
{
    if (DICT_FIELDS->next) {
	nuke_var(DICT_FIELDS->next);
	DICT_FIELDS->next = NULL;
    }
    validate_fields(action);
}

bool_t is_valid_inet_email(const char *addr)
{
    char  *c = NULL, *tmp_email = NULL, *at = NULL, *dot = NULL;

    tmp_email = my_strdup(triml_ws((char *)addr));
    tmp_email = trimr_ws(tmp_email);

    for (c = tmp_email; *c; c++)
	if (!isalnum(*c) && !strchr("@._-+$#%'", *c))
	    return FALSE;

    if (!(at = strchr(tmp_email, '@')) || !(dot = strchr(at, '.')))
	return FALSE;
    else if (*at == *addr) /* @ beginning of address */
	return FALSE;
    else if (!*(at+1) || isspace(*(at+1)))  /* no host after @ */
	return FALSE;
    else if (*(at + 1) == *dot) /* dot immediately following @ */
	return FALSE;
    else if (!*(dot + 1)) /* dot at end of line */
	return FALSE;

    return TRUE;
}

/*******************************************************************/
/* RULEDATA Structure Manipulation *********************************/
/*******************************************************************/

RULEDATA *new_RULEDATA(void)
{
    RULEDATA  *tmp = NULL;

    tmp = my_malloc(sizeof(RULEDATA));

    tmp->header = my_strdup("*"); /** 20040630 Init to wildcard header **/
    tmp->htype  = RCT_UNKNOWN;

    tmp->note   = NULL;
    tmp->err    = NULL;
    tmp->reset  = 0;
    tmp->stop   = 0;
    tmp->not    = 0;
    tmp->action = '?'; /*  '?' means use default */

    return tmp;
}

void free_RULEDATA(RULEDATA *rule)
{
    if (rule->header != NULL)
	my_free(rule->header);

    my_free(rule);
}

/*
 * Return true if a rule (with a header) was found and should be processed, 
 * otherwise, return 0. Either way, something will probably be set. 
 * If a header is encountered, it will be recorded in the RULEDATA structure.
*/
short get_rule(char *line, RULEDATA *result)
{
    ColonBlow  f;
    char      *myline = NULL, *p = NULL;
    size_t     mylen = 0;

    if ((p = strchr(line, '#')) != NULL)
	*p = MY_NULL_CHAR;

    myline = trim_ws(line);
    mylen  = strlen(myline);

    if (mylen == 0) { return 0; }

    if ((*myline == '[') && (*(myline + mylen - 1) == ']')) {
	*(myline + mylen - 1) = MY_NULL_CHAR;
	myline++;

	if (result->header != NULL)
	    my_free(result->header);

	result->header = my_strdup(UPPERCASE(myline)); /*  gotta dup this */

	return 0;
    }

    /* If the header is NULL, the rule is without context and therefore void, 
     * so return 0 now before all Hell breaks loose! */

    if (result->header == NULL)
	return 0;

    if (explode_colon(":", '#', line, &f))
	return 0;

    result->note   = NULL;
    result->err    = NULL;
    result->reset  = 0;
    result->stop   = 0;
    result->not    = 0;
    result->action = '?'; /*  '?' means use default */

    if (*(f.key) == '!') {
	result->not = 1;
	f.key++;
    }

    if (*(f.val) == '!') {
	*(f.val) = MY_NULL_CHAR;
	result->err = trim_ws(f.val + 1);
    } else {
	if ((p = strchr(f.val, '@')) != NULL) {
	    *p = MY_NULL_CHAR;            /*  stop the f.val */
	    result->note = ++p;   /*  record the note */
	    trimr_ws(f.val);      /*  null any new whitespace on the right */
	}

	if (*(f.val) == '_') {
	    result->reset = 1;
	    f.val++;
	}

	if (strchr(RULE_ACTION_CHARS, *(f.val)) != NULL) {
	    result->action = *(f.val);
	    f.val++;
	}

	mylen = strlen(f.val);

	p = f.val + mylen - 1;
	if (*p == '!' || *p == '_') {
	    result->stop = 1;
	    *p = MY_NULL_CHAR;
	    trimr_ws(f.val);
	}
    }

    result->lval = f.key;
    result->rval = f.val;

    return 1;
}

/*******************************************************************/
/* Misc. Rules Parsing *********************************************/
/*******************************************************************/

/*
 * If HZML_RULES is 1, HZMLify rules files.
 * If HZML_RULES does not exist or is 0, do not HZMLify rules files.
 * Otherwise, HZMLify if the passed id is contained as 
 * a word in its string value. 
 *
 * Return TRUE if rules file is HZMLified, return FALSE otherwise.
 */
bool_t should_HZMLify_rules(const char *id)
{
    Var   *val = NULL;
    int    yorn = 0;

    val = get_var(DICT_CONFIG, "HZML_RULES");
    if (val == NULL)
	return FALSE;
    else if ((yorn = var_as_integer(val, -1)) == 1)
	return TRUE;
    else if (yorn == 0)
	return FALSE;

    return striword(var_as_string(val), id) ? TRUE : FALSE;
}

/*
 * Read the given file into a Text structure, possibly render it
 * as HZML (if HZMLify is true), then split the resulting Text
 * such that each TextString is a logical newline-terminated
 * line (with newline characters themselves removed), as per the
 * text.c::break_text function.
 *
 * Return (possibly HZMLifed) Rules in a Text structure.
 */
Text *get_possibly_HZMLified_Rules(const char *fn, bool_t HZMLify)
{
     char       *hzml_fn = NULL;
     Text       *raw = NULL, *rendered = NULL, *split = NULL;

     hzml_fn = dupsprintf("%s.hzml", fn);
     if ((raw = read_HZML_File(hzml_fn))) {
	  rendered = render_HZML_Text(raw, TRUE);
	  free_text(raw);

	  my_free(hzml_fn);
     } else {
	  my_free(hzml_fn);

	  raw = read_HZML_File(fn);
	  if (!raw)
	       return NULL;

	  if (HZMLify) {
	       rendered = render_HZML_Text(raw, TRUE);
	       free_text(raw);
	  } else {
	       rendered = raw;
	  }
     }

     split = break_text(rendered);

     free_text(rendered);
     return split;
}

/*"1.2345 @ Bogus Decimal, dude!" => 1.2345*/
double get_rule_float(const char *line)
{
    return (double)atof(line);
}

/*
 * "1.2345    @ Bogus Decimal, dude!" => "Bogus Decimal, dude!"
 * String returned is valid only until function is next called.
 */
const char *get_rule_note(const char *line)
{
    char         *r;
    static char   scratch[MY_MAX_STRING+1];

    if ((r = strchr(line, '@')) == NULL) {
	scratch[0] = 0;
	return scratch;
    }

    strncpy(scratch, triml_ws(r+1), MY_MAX_STRING);
    scratch[MY_MAX_STRING] = 0;

    return trimr_ws(scratch);
}

/* 
 * Fill the given `namespace' with key value pairs of the form
 * key=val, or key:val.  Strip everything after and including
 * the hash/pound/octothorpe sign.
 *
 * (As of 20020612, no longer replace dashes with underscores
 * in the key value.)
 *
 * Return number of preferences loaded, or -1 on failure.
 */
int fp_parse_prefs(FILE *fp, Var *namespace, bool_t overwrite)
{
    char        buffer[MY_MAX_STRING+1] = "";
    int         prefsread = 0;
    ColonBlow   f;

    if (!fp || !namespace)
	return -1;

    while (my_fgets(buffer, MY_MAX_STRING, fp)) {
	if (explode_colon(":=", '#', buffer, &f))
	    continue;

	/*chrsub(f.key, '-', '_');*/

	if (!overwrite && var_exists(namespace, f.key))
	     continue;

	set_var(namespace, f.key, TYPE_STR, my_strdup(f.val));
	prefsread++;
    }

    return prefsread;
}

/*
 * Fill the given `namespace' with key value pairs of the form
 * key=val, or key:val.  Strip everything after and including
 * the hash/pound/octothorpe sign.
 *
 * Return number of preferences loaded, or -1 on failure.
 */
int Hazel_parse_prefs_from_text(Text *raw, Var *namespace, bool_t overwrite)
{
    int         prefsread = 0;
    char       *dup = NULL;
    TextString *ts = NULL;
    ColonBlow   f;

    if (!raw || !namespace) { return -1; }

    for (ts = raw->first; ts; ts = ts->next) {
	 dup = my_strdup(ts->v);

	 if (explode_colon(":=", '#', ts->v, &f)) {
	      ;
	 } else if (!overwrite && var_exists(namespace, f.key)) {
	      ;
	 } else {
	      set_var(namespace, f.key, TYPE_STR, my_strdup(f.val));
	      prefsread++;
	 }

	 my_free(dup);
    }

    return prefsread;
}

/*
 * Determine which encryption method is used by the raw string's
 * prefix $HzEnXX$ where XX is its index. If there is no such
 * prefix, the string is assumed not encrypted, and return NULL.
 * 
 * Return a string containing the dycrypted string or NULL
 */
char *Hazel_possibly_decode_value(const char *rawvalue)
{
     char *skipper = NULL, *dollars = NULL;
     int   ver = 0;

     /* HZEN02_SEED:HCfx2hFMPNlesRJ6ZX9vDqzIO3ic4KBdY5aQgknTuWbwEASUotmV187ypLGrj0 */

     if (!strbeg(rawvalue, "$HzEn"))
	  return NULL;

     skipper = (char *)rawvalue;
     skipper += 5;
     ver = strtoul(skipper, &dollars, 10);
     if (!dollars || (*dollars != '$'))
	  return NULL;

     if (ver == 2) {
	  char *saltseed = NULL;

	  saltseed = get_var_as_string(DICT_CONFIG, "HZEN02_SEED");
	  if (*saltseed)
	       return my_decrypt_string_2(++dollars, saltseed);
	  else
	       return NULL;
     }

     return NULL;
}

int Hazel_postprocess_prefs(Var *namespace)
{
     Var  *v = NULL;
     char *decvalue = NULL;
     int   decrypted = 0;

     for (v = namespace->next; v; v = v->next) {
	  decvalue = Hazel_possibly_decode_value(var_as_string(v));
	  if (decvalue) {
               /*hzdebug("%s decoded to %s", var_as_string(v), decvalue);*/
	       var_value_set(v, TYPE_STR, decvalue);
	       decrypted++;
	  }
     }

     return decrypted;
}

/*
 * Fill the given `list' with lines from the given file, after
 * stripping away everything after and including the a #comment,
 * and any trailing whitespace, including EOL characters. Lines
 * empty after thus pruning are discarded.
 *
 * Return number of non-empty lines (after stripping comments),
 * or -1 on failure.
 */
int fp_slurp_file(FILE *fp, Text *list, char comment)
{
    char  buffer[MY_MAX_STRING+1] = "";
    char *r = NULL;
    int   nonempty_lines = 0;

    if (fp == NULL)
	return -1;

    while (my_fgets(buffer, MY_MAX_STRING, fp)) {
	r = comment ? strchr(buffer, comment) : NULL;
	if (r != NULL)
	    *r = 0;

	trimr_ws(buffer);

	if (!*buffer)
	    continue;

	text_puts(list, my_strdup(buffer));
	nonempty_lines++;
    }

    return nonempty_lines;
}

/* Same as fp_slurp_file except quicker.  Doesn't handle comments or strip whitespace.
 * This func gives you exactly what was in the file line-for-line into the Text *list.
 * Returns the number of lines.
 */
int fp_to_text(FILE *fp, Text *list)
{
    char  buffer[MY_MAX_STRING+1] = "";
    int   lines = 0;

    if (fp == NULL)
	return -1;

    while (my_fgets(buffer, MY_MAX_STRING, fp)) {
		if (!*buffer) continue;
		text_puts(list, my_strdup(buffer));
		lines++;
    }
    return lines;
}

/*
 * Write preferences back to a file.
 *
 * return the number of preferences written or -1 on error
 */
int fp_write_prefs(FILE *fp, Var *namespace)
{
    Var  *p = NULL;
    int   prefswrote = 0;

    if (fp == NULL)
	return -1;

    for (p = namespace->next; p != NULL; p = p->next) {
	fprintf(fp, "%s:%s%s", var_name(p), var_as_string(p), MY_EOL);
	prefswrote++;
    }

    return prefswrote;
}

/*******************************************************************/
/****** Coupon Stuff ***********************************************/
/*******************************************************************/

/*
 * Gathers any coupons specified by the shopper through the
 * HAZEL_COUPON field. If `die' is true, die with an error if 
 * the coupon is not valid. Otherwise, add the error to the 
 * order notes.
 *
 * Return 0 on success, -1 on error.
 */
int collect_coupons(bool_t die)
{
    char    *id = NULL, *errname, *note;
    Var     *coupon;
    double   value = 0.00, credit = 0.00, total = 0.00, applied = 0.00;
    double   credit_remaining = 0.00;

    /* See if the shopper entered a coupon value.  At this point, we
     * allow only one coupon per order, as per standard "not valid
     * with any other offer" disclaimer.
     */
    id = get_var_as_string(DICT_SHOPPER, "HAZEL_COUPON");
    if (!*id)
	return 0;

    /* Create the coupon, and confirm the id entered by the shopper.
     * Note that a new coupon is created for EACH call, but if this
     * routine is called twice in one invocation of Hazel, the entire
     * order should have been cleared to allow proper re-calculation!
     */
    coupon = new_var(NULL);
    confirm_coupon(id, coupon);

    /* If an error was found in coupon confirmation, either add it to
     * the order notes, or die with it, depending on the `die' value. 
     */
    errname = get_var_as_string(coupon, "ERROR_NAME");
    if (*errname) {
	char  *errmsg;

	errmsg = get_var_as_string(coupon, "ERROR");
	if (die)
	    speak_custom_message(errname, "message", errmsg, FALSE, NULL);
	else
	    addnote(errmsg);

	return -1;
    }

    /* Retrieve available credit remaining on the coupon. */
    value   = get_var_as_float(coupon, "CREDIT_REMAINING", 0.00);
    applied = value;

    /* Don't use more than the order total, which should have been
     * calculated by this point. */
    total = get_var_as_float(DICT_TOTALS, "ORDER", 0.00);
    if (applied > total)
	applied = total;

    /* Retrieve and increment credit applied to the order. */
    credit = get_var_as_float(DICT_TOTALS, "CREDIT", 0.00);
    credit += applied;
    set_var(DICT_TOTALS, "CREDIT", TYPE_F, credit);

    /* Retrieve and increment credit remaining on this account. */
    credit_remaining = get_var_as_float(DICT_TOTALS, "CREDIT_REMAINING", 0.00);
    credit_remaining += (value - applied);
    set_var(DICT_TOTALS, "CREDIT_REMAINING", TYPE_F, credit_remaining);

    /* Write the current order-id to the coupon's PENDING
     * field so that it can't be used with another order. */
    set_var(coupon, "PENDING", TYPE_STR, get_order_id());

    /* Now that we've applied its value to this order total, write
     * it back to disk so it can only be used for this order. */
    write_coupon(id, coupon);

    /* Now set %HZT_COUPON and %HZH_COUPON for later internal use by Hazel. */
    set_var(DICT_TOTALS, "COUPON", TYPE_F, applied);
    set_var(DICT_HAZEL, "COUPON", TYPE_VAR, coupon);

    /* Add an order note if the coupon was annotated. */
    note = get_var_as_string(coupon, "NOTE");
    if (*note)
	addnote(note);

    return 0;
}

/*
 * Write back the credit remaining on the coupon, and clear the
 * PENDING field if it exists.  Note this should be called only when
 * one is reasonably certain the order is complete, as it deducts
 * value from the coupon and clears it for use by other orders.
 */
void redeem_coupons(void)
{
    Var     *coupon = NULL;
    char    *id = NULL;
    double   value = 0.00, applied = 0.00;

    coupon = get_var_as_var(DICT_HAZEL, "COUPON");
    if (coupon == NULL)
	return;

    /*hzdebug("coupon=\"%s\";", var_as_string(coupon));*/

    id = get_var_as_string(coupon, "ID");
    if (!*id) /* corrupt, should never happen */
	return;

    /* Deduct credit applied from credit remaining on the coupon. */
    value   = get_var_as_float(coupon, "CREDIT_REMAINING", 0.00);
    applied = get_var_as_float(DICT_TOTALS, "COUPON", 0.00);
    set_var(coupon, "CREDIT_REMAINING", TYPE_F, value - applied);

    /* Clear its PENDING marker so it can be used again. */
    set_var(coupon, "PENDING", TYPE_NULL);

    /* Write coupon back to disk. */
    write_coupon(id, coupon);
}

int confirm_coupon(const char *id, Var *coupon)
{
    char  *fn = NULL, *tmp_str = NULL;
    FILE  *fp = NULL;
    int    result = 0;

    fn = dupsprintf("%s/coupons/%s.txt", get_var_as_string(DICT_CONFIG, "CAT_DIR"), id);
    fp = fopen(fn, "r");
    my_free(fn);

    if (fp == NULL) {
	set_var(coupon, "ERROR_NAME", TYPE_STR, my_strdup("COUPON_MISSING"));
	set_var(coupon, "ERROR", TYPE_STR, my_strdup(cook_custom_message("COUPON_MISSING", "Sorry, but coupon %s does not exist.", TRUE, "%s", id, NULL)));
	return 0;
    }

    fp_parse_prefs(fp, coupon, TRUE);
    fclose(fp);

    if (get_var_as_float(coupon, "CREDIT_REMAINING", -1.00) < 0.01) {
	set_var(coupon, "ERROR_NAME", TYPE_STR, my_strdup("COUPON_DEPLETED"));
	set_var(coupon, "ERROR", TYPE_STR, my_strdup(cook_custom_message("COUPON_DEPLETED", "Sorry, but no credit remains on coupon %s.", TRUE, "%s", id, NULL)));
	return 0;
    }

    tmp_str = get_var_as_string(coupon, "EXPIRES");
    if (*tmp_str) {
	char *range, *current;

	current = my_timesub(MY_DATE_FMT, NULL, TIMESUB_LOCAL);
	range = dupsprintf("-%s", tmp_str);
	/*hzdebug("current=\"%s\"; range=\"%s\"; result=%2.2f;", current, range, result);*/
	result = rulecmp_datetime(range, current);
	/*hzdebug("current=\"%s\"; range=\"%s\"; result=%2.2f;", current, range, result);*/

	my_free(range);
	my_free(current);

	if (result < 0) {
	    set_var(coupon, "ERROR_NAME", TYPE_STR, my_strdup("COUPON_EXPIRED"));
	    set_var(coupon, "ERROR", TYPE_STR, my_strdup(cook_custom_message("COUPON_EXPIRED", "Sorry, but coupon %s has expired.", TRUE, "%s", id, NULL)));
	    return 0;
	}
    }

    tmp_str = get_var_as_string(coupon, "PENDING");
    if (*tmp_str && !strsame(tmp_str, get_var_as_string(DICT_SHOPPER, "ORDER_ID"))) {
	set_var(coupon, "ERROR_NAME", TYPE_STR, my_strdup("COUPON_PENDING"));
	set_var(coupon, "ERROR", TYPE_STR, my_strdup(cook_custom_message("COUPON_PENDING", "Sorry, but coupon %s is awaiting redemption in another order.  Please contact us if you feel this is an error.", TRUE, "%s", id, NULL)));
	return 0;
    }

    set_var(coupon, "ID", TYPE_STR, my_strdup(id));

    return 1;
}

/*
 * Write out a coupon to a txt file in the coupons directory of the 
 * hazel-cat dir.
 *
 * Return 1 on success, 0 on error.
 */
int write_coupon(const char *id, Var *coupon)
{
    char  *fn = NULL;
    FILE  *fp = NULL;

    fn = dupsprintf("%s/coupons/%s.txt", 
	get_var_as_string(DICT_CONFIG, "CAT_DIR"), id);
    fp = fopen(fn, "w");

    if (fp == NULL) {
	cgidie("Failed to open coupon file %s for writing.", fn);
	my_free(fn);

	return 0;
    }

    my_free(fn);
    fp_write_prefs(fp, coupon);
    fclose(fp);

    return 1;
}
