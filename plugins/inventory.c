
/* Every plugin must include these header files. */
#include "defines.h"
#include "string.h"
#include "variables.h"

/* These are required for product-manipulating plugins. */
#include "products.h"

extern int    HAM_print_template(const char *fn);

/* These for HAM. */
#ifndef STATIC_PLUGINS_DISABLE_HAM
#include "ham_sys.h"
#endif

/** Building statically under Win32
#define STATIC_PLUGINS
#define STATIC_PLUGINS_DISABLE_HAM

#define STATIC_PLUGINS_INIT
#define STATIC_PLUGIN_ORDER_FINISHED
#define STATIC_PLUGIN_TWEAK_PRODUCTS
#define STATIC_PLUGIN_VERSION

CFLAGS="-DSTATIC_PLUGINS_DISABLE_HAM -DSTATIC_PLUGINS -DSTATIC_PLUGINS_DISABLE_HAM -DSTATIC_PLUGINS_INIT -DSTATIC_PLUGIN_ORDER_FINISHED -DSTATIC_PLUGIN_TWEAK_PRODUCTS -DSTATIC_PLUGIN_VERSION" ./configure --host=i586-mingw32msvc --target=i586-mingw32msvc --enable-win32

**/

Var  *HAZEL_PLUGIN_INVENTORY;

const char *plugin_version(void)
{ return "1.200" " " __DATE__ " " __TIME__ " " __FILE__; }

char *get_inventory_file_pathname(void)
{
    char *fn1, *fn2;

    fn1 = get_products_file_pathname();
    fn2 = strsub(fn1, "products", "inventory");
    my_free(fn1);

    return fn2;
}

int Hazel_inventory__load(Var *products)
{
     char  *fn;
     FILE  *fp;
     int    found = 0;
     char   buffer[MY_MAX_STRING+1] = "";
     ColonBlow   f;

     fn = get_inventory_file_pathname();
     fp = fopen(fn, "r");
     if (!fp) {
	  hzerror("failed to read quantities from inventory file %s", fn);
	  my_free(fn);
	  return -1;
     }

     fp_lock_debug(fp, FLOCK_WRITE, fn);


     while (my_fgets(buffer, MY_MAX_STRING, fp)) {
	  if (explode_colon(":", '#', buffer, &f))
	       continue;

	  if (!var_exists(products, f.key))
	       continue;

	  if (var_exists(HAZEL_PLUGIN_INVENTORY, f.key))
	       continue;

	  set_var(HAZEL_PLUGIN_INVENTORY, f.key, TYPE_STR, my_strdup(f.val));
	  found++;
     }

     fp_lock_debug(fp, FLOCK_UNLOCK, fn);
    
     fclose(fp);
     my_free(fn);

     return found;
}

int Hazel_inventory__save(const char *backupfilename)
{
     char  *fn = NULL, *fn2 = NULL;
     FILE  *fp, *fpnew;
     int    saved = 0, stock;
     char   buffer[MY_MAX_STRING+1] = "", *untouched;
     ColonBlow   f;

     fn = get_inventory_file_pathname();
     fp = fopen(fn, "r");
     if (!fp) {
	  hzerror("failed to write quantities to inventory file %s", fn);
	  my_free(fn);
	  return -1;
     }

     fn2 = dupsprintf("%s.tmp", fn);

     fpnew = fopen(fn2, "w");
     if (!fpnew) {
	  hzerror("failed to write quantities to inventory file %s", fn);
	  my_free(fn);
	  fclose(fp);
	  my_free(fn2);
	  return -1;
     }

     fp_lock_debug(fp, FLOCK_WRITE, fn);
     fp_lock_debug(fpnew, FLOCK_WRITE, fn);

     while (my_fgets(buffer, MY_MAX_STRING, fp)) {
	  untouched = my_strdup(buffer);

	  if (explode_colon(":", '#', buffer, &f)) {
	       fputs(untouched, fpnew);
	  }
	  else if ((stock = get_var_as_integer(HAZEL_PLUGIN_INVENTORY,
					       f.key, -1)) >= 0) {
	       fprintf(fpnew, "%s:%d\n", f.key, stock);
	       saved++;
	  }
	  else
	       fputs(untouched, fpnew);

	  my_free(untouched);
     }

     fp_lock_debug(fp, FLOCK_UNLOCK, fn);
     fclose(fp);
     fp_lock_debug(fpnew, FLOCK_UNLOCK, fn);
     fclose(fpnew);

     if (saved) {
	  if (backupfilename) {
	       fn_delete(backupfilename);
	       fn_rename(fn, backupfilename);
	  }
	  else
	       fn_delete(fn);

	  fn_rename(fn2, fn);
     }
     else
	  fn_delete(fn2);

     my_free(fn);
     my_free(fn2);

     return saved;
}


int plugin_init(void)
{

    HAZEL_PLUGIN_INVENTORY = new_var(NULL);
    return PLUGIN_PASS;
}


int plugin_order_finished(Var *parms)
{
    Var    *v, *info, *product;
    char   *unoptioned;
    int     q, r;
    char   *adjactions;
    int     stockmin;

    adjactions = get_var_as_string(DICT_CONFIG, "STOCK_ADJUST_ACTIONS");
    if (*adjactions) {
	 char *action;

	 action = get_var_as_string(DICT_SHOPPER, "ACTION");
	 if (!striword(adjactions, action))
	      return PLUGIN_PASS;
    }

    stockmin = get_var_as_integer(DICT_CONFIG, "STOCK_MIN", 0);

    if (!HAZEL_PLUGIN_INVENTORY->next) {
	hzerror("no inventory data present, skipping save");
	return PLUGIN_FAILED;
    }

    r = -(my_random(99999) + 99999);

    for (v = DICT_SELECTED->next; v; v = v->next) {
	product = get_product_root(var_name(v));
	if (!product) {
	    hzerror("cannot find %s in DICT_SELECTED", var_name(v));
	    continue;
	}

	unoptioned = get_var_as_string(product, "UNOPTIONED_SKUID");
	if (!*unoptioned)
	    unoptioned = var_name(v);

	info = get_var(HAZEL_PLUGIN_INVENTORY, unoptioned);
	if (!info)
	    continue;

	q = var_as_integer(info, r);
	if (q == r)
	     continue;

	set_var(HAZEL_PLUGIN_INVENTORY, unoptioned, TYPE_INT,
		max(q - var_as_integer(v, 0), stockmin));
    }

    if (Hazel_inventory__save(NULL) < 0) {
	hzerror("failed to write new quantities to inventory file");
	return PLUGIN_FAILED;
    }

    return PLUGIN_PASS;
}

int plugin_tweak_products(Var *parms)
{
    Var     *v, *product;
    char    *stock_field, *unoptioned, *discontinued;
    int      q, maxq;
    bool_t   stock_affects_maxq;

    stock_field = get_var_as_string(DICT_CONFIG, "STOCK_FIELDNAME");
    if (!*stock_field)
	stock_field = "STOCK";

    discontinued = get_var_as_string(DICT_CONFIG, "STOCK_DISCONTINUED_FIELD");
    stock_affects_maxq = get_var_as_boolean(DICT_CONFIG, "STOCK_AFFECTS_MAXQ");

    Hazel_inventory__load(DICT_PRODUCTS);

    for (v = DICT_PRODUCTS->next; v; v = v->next) {
	product = var_as_var(v);
	if (!product)
	    continue;

	unoptioned = get_var_as_string(product, "UNOPTIONED_SKUID");
	if (!*unoptioned)
	    unoptioned = var_name(v);

	q = get_var_as_integer(HAZEL_PLUGIN_INVENTORY, unoptioned, -1);
	if (q < 0)
	     continue;

	set_var(product, stock_field, TYPE_INT, q);

	if (*discontinued && get_var_as_boolean(product, discontinued))

	     set_var(product, "MAXQ", TYPE_INT, q);
	else if (stock_affects_maxq) {

	     maxq = get_var_as_integer(product, "MAXQ", -1);
	     set_var(product, "MAXQ", TYPE_INT,
		     (maxq >= 0) ? min(q, maxq) : q);
	}

/*  	hzdebug("skuid = %s; stock = %d;", var_name(v), q); */
    }

    return PLUGIN_PASS;
}

/*********************************************************************/
/***** HAM Plugin Hooks **********************************************/
/*********************************************************************/

#ifndef STATIC_PLUGINS_DISABLE_HAM

List *HAM_inventory_update(Var *adjusted, char **result)
{
    Var    *v, *product;
    char   *unoptioned;
    int     adjusted_stocklevel, old_stocklevel, new_stocklevel;
    List   *updated = NULL;
/*     char   *fn = NULL, *fn_bak = NULL; */
    bool_t  changed = FALSE;


/*     fn = get_inventory_file_pathname(); */
/*     fn_bak = HAM_generate_backup_filename(fn); */
/*     fp = fopen(fn_bak, "w"); */
/*     if (!fp) { */
/* 	 *result = dupsprintf( */
/* 	      "failed to open inventory file %s for backup", fn_bak); */
/* 	 my_free(fn); */
/* 	 my_free(fn_bak); */
/* 	 return NULL; */
/*     } */

/*     fp_lock_debug(fp, FLOCK_WRITE, fn); */
/*     fp_write_prefs(fp, HAZEL_PLUGIN_INVENTORY); */
/*     fp_lock_debug(fp, FLOCK_UNLOCK, fn); */

/*     fclose(fp); */

    fill_products(adjusted);
    updated = new_list(1);

    for (v = adjusted->next; v; v = v->next) {
	product = get_product_root(var_name(v));
	if (!product) {
	    hzerror("cannot find product data for %s", var_name(v));
	    continue;
	}

	unoptioned = get_var_as_string(product, "UNOPTIONED_SKUID");
	if (!*unoptioned)
	    unoptioned = var_name(v);

	old_stocklevel =
	     get_var_as_integer(HAZEL_PLUGIN_INVENTORY, unoptioned, 0);

	adjusted_stocklevel = var_as_integer(v, 0);
	if (!adjusted_stocklevel)
	     continue; /** this should never happen **/

	new_stocklevel = old_stocklevel + adjusted_stocklevel;
	set_var(HAZEL_PLUGIN_INVENTORY, unoptioned, TYPE_INT, new_stocklevel);
	changed = TRUE;

	list_append(updated, create_value(TYPE_STR, dupsprintf("%s: changed from %d to %d", unoptioned, old_stocklevel, new_stocklevel)));
    }

    if (changed) {
	 char  *fn, *fn_bak;

	 fn = get_inventory_file_pathname();
	 fn_bak = HAM_generate_backup_filename(fn);

	 if (Hazel_inventory__save(fn_bak) < 0) {
	      *result = dupsprintf(
		   "failed to open inventory file %s for writing", fn);
	      free_list(updated);
	      updated = NULL;
	 }

	 my_free(fn);
	 my_free(fn_bak);
    }

/*     my_free(fn); */
/*     my_free(fn_bak); */

    return updated;
}

int HAM_action_list_inventory(void)
{
     char    *fn;

     /** Simply list inventory levels.
     */

     HAM_challenge_user("inventory:r", TRUE);

     /** We must unset RAW mode so we can see current stock levels. **/
     set_var(DICT_TWEAKS, "FILL_PRODUCTS_RAW", TYPE_INT, 0);

     fn = HAM_get_system_pathname("templates/list_inventory.html");
     HAM_print_template(fn);
     my_free(fn);

     return PLUGIN_HANDLED;
}

int HAM_action_update_inventory(void)
{
     Var     *adjusted, *v;
     List    *updated = NULL;
     int      stock_base = 0, stock_new = 0, stock_adj = 0;
     char    *varname, *result = NULL, *base_fieldname, *new_fieldname;
     char    *fn;
     char    *skuid;

     /** Take any PRODUCT_SKUID fields passed and write their associated
	 PRODUCT_STOCK fields as the value of that product's inventory.
     */

     HAM_challenge_user("inventory:w", TRUE);

     /** We must unset RAW mode so we can see current stock levels. **/
     set_var(DICT_TWEAKS, "FILL_PRODUCTS_RAW", TYPE_INT, 0);

     adjusted = new_var(NULL);

     for (v = DICT_INPUT->next; v; v = v->next) {
	  varname = var_name(v);
	  if (!stribeg(varname, "PRODUCT_SKUID_"))
	       continue;

	  varname += 14;

	  skuid = var_as_string(v);
	  base_fieldname = dupsprintf("PRODUCT_STOCK_BASE_%s", varname);
	  new_fieldname = dupsprintf("PRODUCT_STOCK_%s", varname);

	  stock_base = get_var_as_integer(DICT_INPUT, base_fieldname, 0);
	  stock_new = get_var_as_integer(DICT_INPUT, new_fieldname,
					 stock_base);
	  stock_adj = stock_new - stock_base;

	  if (stock_adj)
	       set_var(adjusted, skuid, TYPE_INT, stock_adj);

/* 	  hzdebug("%s/%s, %s=%d %s=%d %d", varname, skuid, base_fieldname, stock_base, new_fieldname, stock_new, stock_adj); */

	  my_free(base_fieldname);
	  my_free(new_fieldname);
     }

     updated = HAM_inventory_update(adjusted, &result);
     if (result) {
	  set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
		  dupsprintf("<div class=\"errmsg\">\n\n<p>There was a problem writing to your inventory file: %s</p>\n\n</div>\n", result));
     }
     else if (Hazel_list_length(updated)) {
	  char *enlisted;
	  
	  enlisted = HAM_HTML_enlist_values(updated);
	  set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
		  dupsprintf("<div class=\"okmsg\">\n\n<p>The following product stock levels were successfully updated:</p>\n\n%s\n\n</div>\n", enlisted));
	  my_free(enlisted);
     }
     else {
	  set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, dupsprintf("<div class=\"okmsg\">\n\n<p>No stock levels changed; none updated.</p>\n\n</div>\n"));
     }

     fn = HAM_get_system_pathname("templates/list_inventory.html");
     HAM_print_template(fn);
     my_free(fn);

     HAM_log_action_results("update_inventory()", updated);

     if (updated)
	  free_list(updated);

     nuke_var(adjusted);

     return PLUGIN_HANDLED;
}


int HAM_plugin_authed_action(Var *parms)
{
     char  *action;

     action = get_var_as_string(DICT_SHOPPER, "ACTION");

     if (strisame(action, "list_inventory")) {
	  return HAM_action_list_inventory();
     }
     else if (strisame(action, "update_inventory")) {
	  return HAM_action_update_inventory();
     }

     return PLUGIN_PASS;
}


#endif
