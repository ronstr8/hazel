/**

CREATE TABLE products (
  skuid varchar(32) DEFAULT '' NOT NULL,
  name varchar(128) DEFAULT '',
  price float(9,2) DEFAULT '0.00',
  description text,
  image varchar(128) DEFAULT '',
  PRIMARY KEY (skuid)
) ENGINE=InnoDB;

ALTER TABLE products ADD COLUMN image varchar(128) DEFAULT '';
UPDATE products SET image="SAMP003.gif" WHERE skuid="FOO";

INSERT INTO products (skuid,name,price,description) values ("FOO", "Mighty Foo", 100.00, "Nobody really knows what is the Mighty Foo.");
INSERT INTO products (skuid,name,price,description) values ("BAR", "Barrio Supremo", 100.00, "It is a place, without the pretty flowers.");
INSERT INTO products (skuid,name,price,description) values ("BAZ", "Bazra Soothing Lotion", 100.00, "From the orient comes soft skin at last.");
INSERT INTO products (skuid,name,price,description) values ("a100", "The sleek new A ONE HUNDRED", 99.99, "This is all new for this year.  Better than before!");

CREATE TABLE options (
  id int(5) NOT NULL auto_increment,
  code varchar(32) DEFAULT '' NOT NULL,
  optgroup varchar(32) DEFAULT '',
  pricemod varchar(16) DEFAULT '+0',
  weightmod varchar(16) DEFAULT '+0',
  description text,
  PRIMARY KEY (id)
) ENGINE=InnoDB;

INSERT INTO options (code, optgroup, pricemod, weightmod, description) VALUES ('L', 'SIZES', '+0', '+0', 'Large');

 */

#include <stdio.h>
#include <string.h>

#include "defines.h"
#include "variables.h"
#include "products.h"
#include "search.h"

#include <mysql.h>

MYSQL *Hazel_MySQL__door(int openthedoor);
char  *Hazel_MySQL__SQL_escape_string(const char *src);
char  *Hazel_MySQL__skuid_list_to_where_statement(Var *requested,
						  const char *skuid_field);
char  *Hazel_MySQL__search_spec_to_where_statement(SearchSpec *spec);

int Hazel_MySQL__create_table(const char *table_name, const char *create_stmt);
int Hazel_MySQL__create_users_table(void);
int Hazel_MySQL__create_orderseq_table(void);
int Hazel_MySQL__create_cache_table(void);

#define HAZEL_MYSQL__SKUID_LIST_MAX  1000

#define Hazel_MySQL__open()  Hazel_MySQL__door(1)
#define Hazel_MySQL__close() Hazel_MySQL__door(0)

#define USERS_TABLE "hz_users"
#define ORDERSEQ_TABLE "hz_orderseq"
#define CACHE_TABLE "hz_cache"

#define START_TRANSACTION "START TRANSACTION"
#define COMMIT_TRANSACTION "COMMIT"
#define ROLLBACK_TRANSACTION "ROLLBACK"

#define   DO_MYSQL_CLEANUP()  {\
    if (query)\
        my_free(query);\
    if (fieldlist)\
        free_list(fieldlist);\
    if (result)\
        mysql_free_result(result);\
}

#define   DO_MYSQL_CLEANUP2()  {\
    if (query)\
        my_free(query);\
    if (result)\
        mysql_free_result(result);\
}

const char *plugin_version(void) {
     return "1.999" " " __DATE__ " " __TIME__ " " __FILE__;

     /** 1.100: read_products can use defaults for SKUID,NAME,etc. **/
     /** 1.900: More generalized access to MySQL queries, Hazel-DB-Rows **/
     /** 1.901: Added Hazel-DB-Query HZML element. **/
     /** 1.910: Fixed bug in search, adding rankings list. **/
     /** 1.911: Added plugin_token() for key generation. **/
     /** 1.912: Added optional PREFIX attribute for Hazel-DB-Rows, **/
     /**        default to COLUMN, set %HZH_DBR_COLUMNx for each   **/
     /**        field/column index of a row. **/
     /** 1.913: WHOOPS forgot to UPPERCASE(coltokprefix); **/
     /** 1.914: UPPERCASE a strdup'd coltokprefix, not the original. **/
     /** 1.920: plugin_{search,read_{products,options}} changed to **/
     /**        return PLUGIN_HANDLED, not PLUGIN_PASS. **/
     /** 1.921: Set searchquery->total_matches in plugin_search. **/
     /** 1.922: Fixed transword handling to have a fucking default. **/
     /** 1.923: Added escape function for SQL strings. **/
     /** 1.924: Actually USE the escaped string in search spec. **/
     /** 1.925: Add LIMIT sq->hard_max to end of SQL search query. **/
     /** 1.926: Added hard HAZEL_MYSQL__SKUID_LIST_MAX limit to SKUID **/
     /**        constructed by Hazel_MySQL__skuid_list_to_where_statement. **/
     /** 1.927: plugin_search fills in full product info.  Added SQL_CACHE to queries. **/
     /**        This SQL_CACHE thing will break on MySQL < 4.1.x (meb)                 **/
     /** 1.928: Can now read in mysql options from an external my.cnf file             **/
     /** 1.929: SQL_CACHE was hardcoded (idiot!) now optional: MYSQL_USE_SQL_CACHE:1   **/
     /** 1.930: Fixed bug: plugin_read_products & plugin_search now fills              **/
     /**        selected skuids' QUANTITY (20060309 meb)                               **/
     /** 1.931: render_HZML_Text(): added suppress_on_hash arg (always FALSE).         **/
     /**        Hashmarks don't have special meaning here                              **/
     /** 1.932: Added MYSQL_CONNECT_TIMEOUT hazel.config var to adjust how long Hazel  **/
     /**        waits for MYSQL to respond.                                            **/
     /** 1.999: User files, orderseq put into db.  lastfile (dailytasks) removed.      **/
     /**        Rewrote Hazel_MySQL__skuid_list_to_where_statement to use '='.         **/
     /**        Make sure your products table has index on SKUID!                      **/
     /**        Added cache_table functionality and plugin_ hooks.                     **/
}

const char *plugin_token(void) { return "mysql"; }

char sql_cache_arg[9] = "SQL_CACHE";   /** need to use this below many times **/

int plugin_read_products(Var *parms)
{
    int          i, rows_returned, fields_returned;
    int          RIDX_SKUID = -1,RIDX_NAME = -1,RIDX_PRICE = -1,RIDX_DESC = -1;
    char        *query = NULL, *where;
    char        *table, *key;
    char        *skuid, *skuid_field, *name_field, *price_field, *desc_field;
    MYSQL       *handle = NULL;
    MYSQL_RES   *result = NULL;
    MYSQL_FIELD *current_field;
    MYSQL_ROW    current_row;
    Var         *root, *requested;
    List        *fieldlist = NULL;
    Value       *v;

    requested = get_var_as_var(parms, "REQUESTED");
    if (!requested) {
	hzdebug("plugin_read_products: blank REQUESTED parameter;");
	return PLUGIN_PASS;
    }

    table    = get_var_as_string(DICT_CONFIG, "MYSQL_PRODUCTS_TABLE");
    if (!*table) {
	 return PLUGIN_PASS;
    }

    skuid_field =
	UPPERCASE(get_var_as_string(DICT_CONFIG,
				    "MYSQL_PRODUCTS_SKUID_FIELD"));
    if (!*skuid_field)
	 skuid_field = "SKUID";

    name_field =
	UPPERCASE(get_var_as_string(DICT_CONFIG,
				    "MYSQL_PRODUCTS_NAME_FIELD"));
    if (!*name_field)
	 name_field = "NAME";

    price_field =
	UPPERCASE(get_var_as_string(DICT_CONFIG,
				    "MYSQL_PRODUCTS_PRICE_FIELD"));
    if (!*price_field)
	 price_field = "PRICE";

    desc_field =
	UPPERCASE(get_var_as_string(DICT_CONFIG,
				    "MYSQL_PRODUCTS_DESC_FIELD"));
    if (!*desc_field)
	 desc_field = "DESC";

    handle = Hazel_MySQL__open();
    if (!handle)
	 return PLUGIN_FAILED;

    if (!get_var_as_boolean(DICT_CONFIG,"MYSQL_USE_SQL_CACHE")) sql_cache_arg[0] = 0;

    where = Hazel_MySQL__skuid_list_to_where_statement(requested, skuid_field);
    query = dupsprintf("select %s * from %s where %s", sql_cache_arg, table, where);
    my_free(where);

    if (mysql_query(handle, query)) {
	hzdebug("plugin_read_products: failed query %s: %s", query,
		mysql_error(handle));
	DO_MYSQL_CLEANUP();
	return PLUGIN_FAILED;
    }
    else if (!(result = mysql_store_result(handle))) {
	hzdebug("plugin_read_products: failed to store query result: %s",
		mysql_error(handle));
	DO_MYSQL_CLEANUP();
	return PLUGIN_FAILED;
    }

    rows_returned = mysql_num_rows(result);
    if (rows_returned < 1) {
	hzdebug("plugin_read_products: %d rows returned for query %s",
		rows_returned, query);
	DO_MYSQL_CLEANUP();
	return PLUGIN_FAILED;
    }

    fields_returned = mysql_num_fields(result);
    if (fields_returned < 1) {
	 hzdebug("plugin_read_products: %d fields returned for query %s",
		 fields_returned, query);
	 DO_MYSQL_CLEANUP();
	 return PLUGIN_FAILED;
    }

    fieldlist = new_list(3);

    for (i = 0; (current_field = mysql_fetch_field(result)); i++) {
	key = UPPERCASE(my_strdup(current_field->name));

	if ((RIDX_SKUID < 0) && strsame(key, skuid_field))
	    RIDX_SKUID = i;
	else if ((RIDX_NAME < 0) && strsame(key, name_field))
	    RIDX_NAME = i;
	else if ((RIDX_PRICE < 0) && strsame(key, price_field))
	    RIDX_PRICE = i;
	else if ((RIDX_DESC < 0) && strsame(key, desc_field))
	    RIDX_DESC = i;

	list_append(fieldlist, create_value(TYPE_STR, key));
    }

    if (RIDX_SKUID < 0) {
	hzerror("plugin_read_products: no MYSQL_SKUID_FIELD %s column in db",
		skuid_field);
	return PLUGIN_FAILED;
    }

    while ((current_row = mysql_fetch_row(result))) {
	skuid = current_row[RIDX_SKUID];
	root  = new_product(skuid);
        set_var(root, "QUANTITY", TYPE_NUM, get_selected_quantity(skuid));

	for (i = 0; (v = list_fetch(fieldlist, i)); i++)
	    if (!current_row[i])
                continue;
	    else if (i == RIDX_SKUID)
		set_var(root, "SKUID", TYPE_STR, my_strdup(current_row[i]));
	    else if (i == RIDX_NAME)
		set_var(root, "NAME", TYPE_STR, my_strdup(current_row[i]));
	    else if (i == RIDX_PRICE)
		set_var(root, "PRICE", TYPE_F, atof(current_row[i]));
	    else if (i == RIDX_DESC)
		set_var(root, "DESC", TYPE_STR, my_strdup(current_row[i]));
	    else
		set_var(root, value_as_string(v),
			TYPE_STR, my_strdup(current_row[i]));
    }

    hzdebug("plugin_read_products: SQL = %s; %d fields; %d rows",
	    query, fields_returned, rows_returned);

    DO_MYSQL_CLEANUP();
    return PLUGIN_HANDLED;
}

/**********************************************************************/
/***** Search Plugin **************************************************/
/**********************************************************************/
/* meb 11/10/2004 - plugin_search fills product info now. doesn't     */
/*                  just return list of skuids.                       */

int plugin_search(Var *parms)
{
    SearchQuery *searchquery;
    int          rows_returned, fields_returned, i;
    int          RIDX_SKUID = -1,RIDX_NAME = -1,RIDX_PRICE = -1,RIDX_DESC = -1;
    char        *where, *query = NULL;
    char        *table, *key;
    char        *skuid, *skuid_field, *name_field, *price_field, *desc_field;
    MYSQL       *handle = NULL;
    MYSQL_RES   *result = NULL;
    MYSQL_ROW    current_row;
    MYSQL_FIELD	*current_field;
    List	*fieldlist = NULL;
    Var		*root;
    Value       *v;

    if (!get_var_as_boolean(DICT_CONFIG,"MYSQL_USE_SQL_CACHE")) sql_cache_arg[0] = 0;
    

    /** Convert the given SearchQuery structure to a WHERE statement
	and load DICT_MATCHES with matching SKUID from the database.
    */


    searchquery = (SearchQuery *)get_var_as_void(parms, "QUERY");
    if (!searchquery) {
	hzdebug("plugin_search: blank QUERY parameter;");
	return PLUGIN_PASS;
    }

    table    = get_var_as_string(DICT_CONFIG, "MYSQL_PRODUCTS_TABLE");
    if (!*table) {
	 return PLUGIN_PASS;
    }

    skuid_field = 
        UPPERCASE(get_var_as_string(DICT_CONFIG, 
                                    "MYSQL_PRODUCTS_SKUID_FIELD"));
    if (!*skuid_field)
	    skuid_field = "SKUID";

    name_field =
        UPPERCASE(get_var_as_string(DICT_CONFIG,
                                    "MYSQL_PRODUCTS_NAME_FIELD"));
    if (!*name_field)
         name_field = "NAME";

    price_field =
        UPPERCASE(get_var_as_string(DICT_CONFIG,
                                    "MYSQL_PRODUCTS_PRICE_FIELD"));
    if (!*price_field)
         price_field = "PRICE";

    desc_field =
        UPPERCASE(get_var_as_string(DICT_CONFIG,
                                    "MYSQL_PRODUCTS_DESC_FIELD"));
    if (!*desc_field)
         desc_field = "DESC";

    handle = Hazel_MySQL__open();
    if (!handle)
	 return PLUGIN_FAILED;

    where = Hazel_MySQL__search_spec_to_where_statement(searchquery->spec);
    /*  query = dupsprintf("select %s from %s where %s limit %d",          */
    /*		       skuid_field, table, where, searchquery->hard_max);  */
    query = dupsprintf("select %s * from %s where %s limit %d",
		       sql_cache_arg, table, where, searchquery->hard_max);
    my_free(where);

    if (mysql_query(handle, query)) {
	hzdebug("plugin_search: failed query %s: %s", query,
		mysql_error(handle));
	DO_MYSQL_CLEANUP2();
	return PLUGIN_FAILED;
    }
    else if (!(result = mysql_store_result(handle))) {
	hzdebug("plugin_search: failed to store query result: %s",
		mysql_error(handle));
	DO_MYSQL_CLEANUP2();
	return PLUGIN_FAILED;
    }

    rows_returned = mysql_num_rows(result);
    if (rows_returned < 1) {
	hzdebug("plugin_search: %d rows returned", rows_returned);
	DO_MYSQL_CLEANUP2();
	return PLUGIN_FAILED;
    }

    fields_returned = mysql_num_fields(result);
    if (fields_returned < 1) {
	hzdebug("plugin_search: %d fields returned", fields_returned);
	DO_MYSQL_CLEANUP2();
	return PLUGIN_FAILED;
    }

    /* RIDX_SKUID = 0; (meb 11/10/2004 -- setting this below now) */

    fieldlist = new_list(3);

    for (i = 0; (current_field = mysql_fetch_field(result)); i++) {
        key = UPPERCASE(my_strdup(current_field->name));

        if ((RIDX_SKUID < 0) && strsame(key, skuid_field))
           RIDX_SKUID = i;
        else if ((RIDX_NAME < 0) && strsame(key, name_field))
           RIDX_NAME = i;
        else if ((RIDX_PRICE < 0) && strsame(key, price_field))
           RIDX_PRICE = i;
        else if ((RIDX_DESC < 0) && strsame(key, desc_field))
           RIDX_DESC = i;

        list_append(fieldlist, create_value(TYPE_STR, key));
    }

    if (RIDX_SKUID < 0) {
       hzerror("plugin_search: no MYSQL_SKUID_FIELD %s column in db",
               skuid_field);
       return PLUGIN_FAILED;
    }

    while ((current_row = mysql_fetch_row(result))) {
	list_append(searchquery->skuids, create_value(TYPE_STR, UPPERCASE(
			my_strdup(current_row[RIDX_SKUID]))));
	list_append(searchquery->rankings, create_value(TYPE_INT, 0));

        /* meb 11/10/2004 -- don't stop now, fill in product info! */
        skuid = current_row[RIDX_SKUID];
        root = new_product(skuid);
        set_var(root, "QUANTITY", TYPE_NUM, get_selected_quantity(skuid));

        for (i = 0; (v = list_fetch(fieldlist, i)); i++)
            if (!current_row[i])
               continue;
            else if (i == RIDX_SKUID)
                set_var(root, "SKUID", TYPE_STR, my_strdup(current_row[i]));
            else if (i == RIDX_NAME)
                set_var(root, "NAME", TYPE_STR, my_strdup(current_row[i]));
            else if (i == RIDX_PRICE)
                set_var(root, "PRICE", TYPE_F, atof(current_row[i]));
            else if (i == RIDX_DESC)
                set_var(root, "DESC", TYPE_STR, my_strdup(current_row[i]));
            else
                set_var(root, value_as_string(v),
                        TYPE_STR, my_strdup(current_row[i]));
    }

    searchquery->total_matches = rows_returned;

    hzdebug("plugin_search: SQL = %s; %d fields; %d rows",
	    query, fields_returned, rows_returned);

    DO_MYSQL_CLEANUP2();
    return PLUGIN_HANDLED;
}

int plugin_pre_action(Var *parms)
{
    int          rows_returned, fields_returned, i;
    char        *query = NULL;
    char         *table;
    MYSQL       *handle = NULL;
    MYSQL_RES   *result = NULL;
    MYSQL_FIELD *current_field;
    MYSQL_ROW    current_row;
    
    /** Some debugging actions.
    */

    if (!strisame(get_var_as_string(DICT_SHOPPER, "ACTION"), "MYSQL"))
	return PLUGIN_PASS;

    table    = get_var_as_string(DICT_CONFIG, "MYSQL_PRODUCTS_TABLE");

    handle = Hazel_MySQL__open();
    if (!handle)
	 return PLUGIN_FAILED;

    query = dupsprintf("show columns from %s", table);

    if (mysql_query(handle, query)) {
	hzdebug("plugin_pre_action: failed query %s: %s", query,
		mysql_error(handle));
	DO_MYSQL_CLEANUP2();
	return PLUGIN_FAILED;
    }
    else if (!(result = mysql_store_result(handle))) {
	hzdebug("plugin_pre_action: failed to store query result: %s",
		mysql_error(handle));
	DO_MYSQL_CLEANUP2();
	return PLUGIN_FAILED;
    }

    rows_returned = mysql_num_rows(result);
    if (rows_returned < 1) {
	hzdebug("plugin_pre_action: %d rows returned", rows_returned);
	DO_MYSQL_CLEANUP2();
	return PLUGIN_FAILED;
    }

    fields_returned = mysql_num_fields(result);
    if (fields_returned < 1) {
	hzdebug("plugin_pre_action: %d fields returned", fields_returned);
	DO_MYSQL_CLEANUP2();
	return PLUGIN_FAILED;
    }

    xprintf("<table cellpadding=5 border=1>");

    xprintf("<tr>");
    while ((current_field = mysql_fetch_field(result))) {
	xprintf("<th>%s</th>", current_field->name);
	xprintf("\n");
    }
    xprintf("</tr>\n");

    while ((current_row = mysql_fetch_row(result))) {
	xprintf("<tr>");
	for (i = 0; i < fields_returned; i++)
	    xprintf("<td>%s</td>", current_row[i]);
	xprintf("</tr>\n");
    }

    xprintf("</table>");

    hzdebug("plugin_pre_action: SQL = %s; %d fields; %d rows",
	    query, fields_returned, rows_returned);

    DO_MYSQL_CLEANUP2();
    return PLUGIN_HANDLED;
}


int plugin_read_options(void)
{
    char         *group_field, *code_field, *desc_field;
    char         *pricemod_field, *weightmod_field;
    int           RIDX_GROUP = -1, RIDX_CODE = -1,RIDX_DESC = -1;
    int           RIDX_PRICEMOD = -1, RIDX_WEIGHTMOD = -1;
    int           rows_returned, fields_returned, i;
    char         *query = NULL, *group, *code, *rhs, *key;
    char         *table;
    MYSQL        *handle = NULL;
    MYSQL_RES    *result = NULL;
    MYSQL_FIELD  *current_field;
    MYSQL_ROW     current_row;
    char          *tmp_str;
    Var           *default_group, *current_group;

    if (!get_var_as_boolean(DICT_CONFIG,"MYSQL_USE_SQL_CACHE")) sql_cache_arg[0] = 0;

    table = get_var_as_string(DICT_CONFIG, "MYSQL_OPTIONS_TABLE");
    if (!*table)
	return PLUGIN_PASS;

    group_field =
	UPPERCASE(get_var_as_string(DICT_CONFIG,
				    "MYSQL_OPTIONS_GROUP_FIELD"));
    code_field =
	UPPERCASE(get_var_as_string(DICT_CONFIG,
				    "MYSQL_OPTIONS_CODE_FIELD"));
    desc_field =
	UPPERCASE(get_var_as_string(DICT_CONFIG, "MYSQL_OPTIONS_DESC_FIELD"));
    pricemod_field =
	UPPERCASE(get_var_as_string(DICT_CONFIG,
				    "MYSQL_OPTIONS_PRICEMOD_FIELD"));
    weightmod_field =
	UPPERCASE(get_var_as_string(DICT_CONFIG,
				    "MYSQL_OPTIONS_WEIGHTMOD_FIELD"));

    handle = Hazel_MySQL__open();
    if (!handle)
	  return PLUGIN_FAILED;

    query = dupsprintf("select %s * from %s", sql_cache_arg, table);

    if (mysql_query(handle, query)) {
	hzdebug("plugin_read_options: failed query %s: %s", query,
		mysql_error(handle));
	DO_MYSQL_CLEANUP2();
	return PLUGIN_FAILED;
    }
    else if (!(result = mysql_store_result(handle))) {
	hzdebug("plugin_read_options: failed to store query result: %s",
		mysql_error(handle));
	DO_MYSQL_CLEANUP2();
	return PLUGIN_FAILED;
    }

    rows_returned = mysql_num_rows(result);
    if (rows_returned < 1) {
	hzdebug("plugin_read_options: %d rows returned", rows_returned);
	DO_MYSQL_CLEANUP2();
	return PLUGIN_FAILED;
    }

    fields_returned = mysql_num_fields(result);
    if (fields_returned < 1) {
	hzdebug("plugin_read_options: %s fields returned", fields_returned);
	DO_MYSQL_CLEANUP2();
	return PLUGIN_FAILED;
    }

    for (i = 0; (current_field = mysql_fetch_field(result)); i++) {
	key = current_field->name;

	if ((RIDX_GROUP < 0) && strisame(key, group_field))
	    RIDX_GROUP = i;
	else if ((RIDX_CODE < 0) && strisame(key, code_field))
	    RIDX_CODE = i;
	else if ((RIDX_DESC < 0) && strisame(key, desc_field))
	    RIDX_DESC = i;
	else if ((RIDX_PRICEMOD < 0) && strisame(key, pricemod_field))
	    RIDX_PRICEMOD = i;
	else if ((RIDX_WEIGHTMOD < 0) && strisame(key, weightmod_field))
	    RIDX_WEIGHTMOD = i;
    }

    if (RIDX_GROUP < 0) {
	hzerror("plugin_read_options: no `%s' column in db", group_field);
	return PLUGIN_FAILED;
    }
    else if (RIDX_CODE < 0) {
	hzerror("plugin_read_options: no `%s' column in db", code_field);
	return PLUGIN_FAILED;
    }
    else if (RIDX_DESC < 0) {
	hzerror("plugin_read_options: no `%s' column in db", desc_field);
	return PLUGIN_FAILED;
    }
    else if (RIDX_PRICEMOD < 0) {
	hzerror("plugin_read_options: no `%s' column in db", pricemod_field);
	return PLUGIN_FAILED;
    }
    else if (RIDX_WEIGHTMOD < 0) {
	hzerror("plugin_read_options: no `%s' column in db", weightmod_field);
	return PLUGIN_FAILED;
    }

    default_group = new_var(ALL_OPTIONS_FIELD);
    current_group = default_group;
    set_var(DICT_OPTIONS, ALL_OPTIONS_FIELD, TYPE_VAR, current_group);

    while ((current_row = mysql_fetch_row(result))) {
	group = current_row[RIDX_GROUP];
	code  = current_row[RIDX_CODE];

	current_group = get_var_as_var(DICT_OPTIONS, group);
	if (!current_group) {
	    tmp_str = UPPERCASE(my_strdup(group));
	    current_group = new_var(tmp_str);
	    set_var(DICT_OPTIONS, tmp_str, TYPE_VAR, current_group);
	    my_free(tmp_str);
	}

	rhs = dupsprintf("%s;%s@%s", current_row[RIDX_PRICEMOD],
			 current_row[RIDX_WEIGHTMOD],
			 current_row[RIDX_DESC]);

	set_var(default_group, code, TYPE_STR, my_strdup(rhs));
	if (current_group != default_group)
	    set_var(current_group, code, TYPE_STR, my_strdup(rhs));

	my_free(rhs);
    }

    hzdebug("plugin_read_options: SQL = %s; %d fields; %d rows",
	    query, fields_returned, rows_returned);

    DO_MYSQL_CLEANUP2();
    return PLUGIN_HANDLED;
}

/********************************************************************/
/***** Inventory Functions (Previously in mysql_inventory.c) ********/
/********************************************************************/

int plugin_order_finished(Var *parms)
{
    int          q;
    char        *query = NULL;
    char        *table, *skuid_field, *stock_field;
    MYSQL       *handle = NULL;
    MYSQL_RES   *result = NULL;
    Var         *v, *product;
    char        *adjactions;
    int          stockmin, r;

    adjactions = get_var_as_string(DICT_CONFIG, "STOCK_ADJUST_ACTIONS");
    if (*adjactions) {
	 char *action;

	 action = get_var_as_string(DICT_SHOPPER, "ACTION");
	 if (!striword(adjactions, action))
	      return PLUGIN_PASS;
    }

    stockmin = get_var_as_integer(DICT_CONFIG, "STOCK_MIN", 0);

    table    = get_var_as_string(DICT_CONFIG, "MYSQL_PRODUCTS_TABLE");
    if (!*table) {
	 return PLUGIN_PASS;
    }

    skuid_field =
	 UPPERCASE(get_var_as_string(DICT_CONFIG,
				    "MYSQL_PRODUCTS_SKUID_FIELD"));
    if (!*skuid_field) {
	 hzerror("plugin_order_finished: no MYSQL_PRODUCTS_SKUID_FIELD");
	 return PLUGIN_FAILED;
    }

    stock_field =
	 UPPERCASE(get_var_as_string(DICT_CONFIG,
				     "MYSQL_PRODUCTS_STOCK_FIELD"));
    if (!*stock_field) {
	 return PLUGIN_PASS;
    }


    handle = Hazel_MySQL__open();
    if (!handle)
	  return PLUGIN_FAILED;

    r = -(my_random(99999) + 99999);
   
    for (v = DICT_SELECTED->next; v; v = v->next) {
	product = get_product_root(var_name(v));
	if (!product) {
	    hzerror("plugin_order_finished: no %s in DICT_SELECTED",
		    var_name(v));
	    continue;
	}


	q = get_var_as_integer(product, stock_field, r);
	if (q == r)
	     continue;

	q = max(q - var_as_integer(v, 0), stockmin);

	query = dupsprintf("update %s set %s=%d where %s='%s'",
			      table, stock_field, q, skuid_field, var_name(v));

	hzdebug("trying %s;", query);

	if (mysql_query(handle, query))
	     hzdebug("plugin_order_finished: failed update %s: %s", query,
		     mysql_error(handle));
	my_free(query);
    }


    DO_MYSQL_CLEANUP2();
    return PLUGIN_PASS;
}

int plugin_tweak_products(Var *parms)
{
    Var     *v, *product;
    char    *stock_field, *discontinued;
    int      q, maxq;
    bool_t   stock_affects_maxq;

    stock_field = UPPERCASE(get_var_as_string(DICT_CONFIG,
					      "MYSQL_PRODUCTS_STOCK_FIELD"));
    if (!*stock_field) {
	 return PLUGIN_PASS;
    }

    discontinued = UPPERCASE(get_var_as_string(DICT_CONFIG, "STOCK_DISCONTINUED_FIELD"));
    stock_affects_maxq = get_var_as_boolean(DICT_CONFIG, "STOCK_AFFECTS_MAXQ");

    for (v = DICT_PRODUCTS->next; v; v = v->next) {
	product = var_as_var(v);
	if (!product)
	    continue;

	q = get_var_as_integer(product, stock_field, -1);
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

/********************************************************************/
/***** Hazel DB Abstraction Layer ***********************************/
/********************************************************************/


char *Hazel_MySQL__SQL_escape_string(const char *src)
{
     char   *dst;
     size_t  l;
     MYSQL  *dbh;

     dbh = Hazel_MySQL__open();
     if (!dbh)
	  /** this is not good, but better than a segfault **/
	  /** and lazier than actually checking each call to escape **/
	  /** but safer than just returning the string **/
	  /** and should show up in logs making it obvious **/
	  return my_strdup("failed to open db connection");

     dst = stralloc((l = strlen(src))*2+1);
     mysql_real_escape_string(dbh, dst, src, l);

     return dst;
}

char *Hazel_MySQL__skuid_list_to_where_statement(Var *requested, const char *skuid_field)
{
        int      i;
        int     BUFSIZE=512;
        char    buf[BUFSIZE+1];
        Var     *p;
        bool_t   needor = FALSE;
        Stream  *skuids = NULL;

        skuids = new_stream(64);

        for (p = requested->next, i = 0; p && i < HAZEL_MYSQL__SKUID_LIST_MAX; p = p->next, i++) {
                if (needor)
                        stream_puts(skuids, " OR ");
                else
                        needor = TRUE;
                snprintf(buf, BUFSIZE, "`%s`='%s'", skuid_field, Hazel_MySQL__SQL_escape_string(var_name(p)));
                stream_puts(skuids, buf);
        }
        return empty_stream(skuids);
}

char *Hazel_MySQL__search_spec_to_where_statement(SearchSpec *spec)
{
     SearchWord     *word;
     Stream         *s = NULL;
     char           *where = NULL, *transword = NULL, *escaped = NULL;

     for (word = spec->first; word; word = word->next) {
	  if (!s)
	       s = new_stream(64);
	  else if (word->logic == SEARCH_LOGIC_AND)
	       stream_puts(s, " AND ");
	  else if (word->logic == SEARCH_LOGIC_NOT)
	       stream_puts(s, " AND ");
	  else /** catch OR or PARAND **/
	       stream_puts(s, " OR ");

	  stream_putc(s, '(');

	  if (word->logic == SEARCH_LOGIC_NOT)
	       stream_puts(s, "NOT ");

	  /** This is bad form, but how to avoid?  Maybe rewrite the
	      spec beforehand to translate the word->key{s} to the
	      proper names.  Actually, the best way is to not do this
	      at all and just have the merchant put the proper
	      DEFAULT_SEARCH_FIELD in their hazel.config. DESC is the
	      only truly problematic one, since it's a MySQL reserved
	      word, thus disallowed as a field/column name.
	  **/

	  if (strsame(word->key, "SKUID"))
	       transword = get_var_as_string(DICT_CONFIG,
					     "MYSQL_PRODUCTS_SKUID_FIELD");
	  else if (strsame(word->key, "NAME"))
	       transword = get_var_as_string(DICT_CONFIG,
					     "MYSQL_PRODUCTS_NAME_FIELD");
	  else if (strsame(word->key, "PRICE"))
	       transword = get_var_as_string(DICT_CONFIG,
					     "MYSQL_PRODUCTS_PRICE_FIELD");
	  else if (strsame(word->key, "DESC"))
	       transword = get_var_as_string(DICT_CONFIG,
					     "MYSQL_PRODUCTS_DESC_FIELD");
	  else
	       transword = word->key;

	  escaped = Hazel_MySQL__SQL_escape_string(word->s);

	  switch (word->comp) {

	  case SEARCH_COMP_GT:
	       stream_printf(s, "`%s` > %.2f", transword, word->f);
	       break;
	  case SEARCH_COMP_LT:
	       stream_printf(s, "`%s` < %.2f", transword, word->f);
	       break;
	  case SEARCH_COMP_EQUALS:
	       stream_printf(s, "`%s` = '%s'", transword, escaped);
	       break;
	  case SEARCH_COMP_CONTAINS:
	       stream_printf(s, "`%s` LIKE '%%%s%%'", transword, escaped);
	       break;
	  case SEARCH_COMP_WORD:
	       stream_printf(s, "`%s` RLIKE '[[:<:]]%s[[:>:]]'", transword, word->s);
	       break;
	  case SEARCH_COMP_WORDBEG:
	       stream_printf(s, "`%s` RLIKE '[[:<:]]%s'", transword, escaped);
	       break;
	  case SEARCH_COMP_WORDEND:
	       stream_printf(s, "`%s` RLIKE '%s[[:>:]]'", transword, escaped);
	       break;
	  case SEARCH_COMP_STRBEG:
	       stream_printf(s, "`%s` RLIKE '^%s'", transword, escaped);
	       break;
	  case SEARCH_COMP_STREND:
	       stream_printf(s, "`%s` RLIKE '%s$'", transword, escaped);
	       break;

	  default: /* let's hope this never happens */
	       stream_puts(s, "NOT NULL");
	  }

	  my_free(escaped);

	  stream_putc(s, ')');
     }

     where = empty_stream(s);
     /*hzdebug("where = %s;", where);*/

     return where;
}

MYSQL *Hazel_MySQL__door(int openthedoor)
{
    unsigned int timeout = 15;
    char         *host, *user, *password, *database, *mysqlcnf, *mysqlgrp;
    static MYSQL *handle = NULL;

     /**
	If openthedoor, open a connection to the database described
	in hazel.config.

	Otherwise, if a connection was open, close it.  If none was
	open, just return NULL.

	Rather than accessing this function directly, use the macros
	Hazel_MySQL__open() and Hazel_MySQL__close().

	Any open connection is closed in our plugin_shutdown() hook,
	so you shouldn't ever have to explicitly close one in your
	own functions.  Use open to access an existing open connection
	or start one, and let the plugin close it up.
     **/

    if (handle) {
	 if (!openthedoor) {
	      mysql_close(handle);
	      handle = NULL;
	 }

	 return handle;
    }
    else if (!openthedoor)
	 return handle;

    host = get_var_as_string(DICT_CONFIG, "MYSQL_HOST");
    user = get_var_as_string(DICT_CONFIG, "MYSQL_USER");
    password = get_var_as_string(DICT_CONFIG, "MYSQL_PASSWORD");
    database = get_var_as_string(DICT_CONFIG, "MYSQL_DATABASE");
    mysqlcnf = get_var_as_string(DICT_CONFIG, "MYSQL_DEFAULT_FILE");
    mysqlgrp = get_var_as_string(DICT_CONFIG, "MYSQL_DEFAULT_GROUP");
    timeout  = get_var_as_integer(DICT_CONFIG, "MYSQL_CONNECT_TIMEOUT", timeout);

    handle = mysql_init(NULL);

    /** meb 8/3/2005: Set some special options if we have a handle here **/
    if (handle) {
	 mysql_options(handle, MYSQL_OPT_CONNECT_TIMEOUT, (char *)&timeout);
         if (*mysqlcnf) mysql_options(handle, MYSQL_READ_DEFAULT_FILE, mysqlcnf);
         if (*mysqlgrp) mysql_options(handle, MYSQL_READ_DEFAULT_GROUP, mysqlgrp);
    }

    if (!handle)
	 hzdebug("Hazel_MySQL__open: failed to allocate DB handle");
    else if (!mysql_real_connect(handle, host,
				 user, password, database, 0, NULL, 0)) {
	 hzdebug("Hazel_MySQL__open: failed to connect to %s: %s", host,
		 mysql_error(handle));

	 mysql_close(handle);
	 handle = NULL;
    }
    else if (mysql_select_db(handle, database)) {
	 hzdebug("Hazel_MySQL__open: failed to select DB %s: %s", database,
		 mysql_error(handle));

	 mysql_close(handle);
	 handle = NULL;
    }

    return handle;
}

int plugin_shutdown(Var *parms)
{

     /**
	The database may have never been opened during a Hazel session,
	but if it was, this call will close it.
     **/

     Hazel_MySQL__close();
     return PLUGIN_PASS;
}

char *Hazel_MySQL__do_HZML_Hazel_DB_Rows(TagDef *tag)
{
     char  *rowtokenname;
     char  *query, *key;
     Text  *item;
     int          i, totalrows = 0, totalfields = 0, rowcount = 0;
     Text        *full;
     Var  *fields;
     char *val, *coltokprefix, *coltokname;
     MYSQL *dbh;
     MYSQL_RES   *result = NULL;
     MYSQL_FIELD *current_field;
     MYSQL_ROW    current_row;
     List        *fieldlist, *tokenlist;
     Value       *v;

     /** <Hazel-DB-Rows SQL="sqlstatement">
	 %HZH_DBQ_FIELDS
	 %HZH_DBQ_FIELD_TOTAL
	 %HZH_DBQ_ROW_COUNT
	 %HZH_DBQ_ROW_TOTAL
	 %HZH_DBR_* (for each field returned per row)
	 </Hazel-DB-Rows>
	 %HZH_DBQ_ERROR is true if an error occurred.
	 %HZH_DBQ_ROW_TOTAL is false if no result rows were returned.
     */

     set_var(DICT_HAZEL, "DBQ_ERROR", TYPE_NULL);
     set_var(DICT_HAZEL, "DBQ_ROW_TOTAL", TYPE_INT, 0);
     set_var(DICT_HAZEL, "DBQ_FIELD_TOTAL", TYPE_INT, 0);
     set_var(DICT_HAZEL, "DBQ_FIELDS", TYPE_NULL);

     dbh = Hazel_MySQL__open();
     if (!dbh) {
    set_var(DICT_HAZEL, "DBQ_ERROR", TYPE_STR,
      my_strdup("failed to open database"));
    return my_strdup("");
     }

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     query = get_var_as_string(fields, "SQL");
     if (!*query) {
	  set_var(DICT_HAZEL, "DBQ_ERROR", TYPE_STR, dupsprintf(
		       "failed to read SQL statement"));
	  nuke_var(fields);
	  return my_strdup("");
     }
     else if (mysql_query(dbh, query)) {
	  set_var(DICT_HAZEL, "DBQ_ERROR", TYPE_STR, dupsprintf(
		       "database query failed: %s", mysql_error(dbh)));
	  nuke_var(fields);
	  return my_strdup("");
     }
     else if (!(result = mysql_store_result(dbh))) {
	  set_var(DICT_HAZEL, "DBQ_ERROR", TYPE_STR, dupsprintf(
		       "failed to store query result: %s", mysql_error(dbh)));
	  nuke_var(fields);
	  return my_strdup("");
     }
     else
	  set_var(DICT_HAZEL, "DBQ_ERROR", TYPE_NULL);
     
     totalrows = mysql_affected_rows(dbh);
     set_var(DICT_HAZEL, "DBQ_ROW_TOTAL", TYPE_INT, totalrows);
     totalfields = mysql_num_fields(result);
     set_var(DICT_HAZEL, "DBQ_FIELD_TOTAL", TYPE_INT, totalfields);

     coltokprefix = get_var_as_string(fields, "PREFIX");
     if (!*coltokprefix)
	  coltokprefix = my_strdup("COLUMN");
     else
	  coltokprefix = UPPERCASE(my_strdup(coltokprefix));

     /** Read in the base field names, then construct a list we'll **/
     /** use in our loop to set them. **/

     fieldlist = new_list(3);

     for (i = 0; (current_field = mysql_fetch_field(result)); i++) {
	  key = UPPERCASE(my_strdup(current_field->name));
	  list_append(fieldlist, create_value(TYPE_STR, key));
     }

     set_var(DICT_HAZEL, "DBQ_FIELDS", TYPE_STR,
	     list_serialize(fieldlist, ';'));

     tokenlist = new_list(3);

     for (i = 0; (v = list_fetch(fieldlist, i)); i++) {
	  rowtokenname = dupsprintf("DBR_%s", value_as_string(v));
	  list_append(tokenlist, create_value(TYPE_STR, rowtokenname));
     }

     free_list(fieldlist);

     full = new_text(NULL);

     while ((current_row = mysql_fetch_row(result))) {
	  for (i = 0; (v = list_fetch(tokenlist, i)); i++) {
	       coltokname = dupsprintf("DBR_%s%d", coltokprefix, i);
	       if (!current_row[i]) {
		    set_var(DICT_HAZEL, value_as_string(v), TYPE_NULL);
		    set_var(DICT_HAZEL, coltokname, TYPE_NULL);
	       }
	       else {
		    set_var(DICT_HAZEL, value_as_string(v),
			    TYPE_STR, my_strdup(current_row[i]));
		    set_var(DICT_HAZEL, coltokname,
			    TYPE_STR, my_strdup(current_row[i]));
	       }
	       my_free(coltokname);
	  }

	  set_var(DICT_HAZEL, "DBQ_ROW_COUNT", TYPE_INT, ++rowcount);

	  item = render_HZML_Text(tag->body, FALSE);
	  text_addstring(full, text_tostring(item));
	  free_text(item);
     }

     val = text_tostring(full);
     free_text(full);
     free_list(tokenlist);
     mysql_free_result(result);     
     nuke_var(fields);

     my_free(coltokprefix);
     return val;
}

char *Hazel_MySQL__do_HZML_Hazel_DB_Query(TagDef *tag)
{
     char        *query;
     Var         *fields;
     MYSQL       *dbh;
     MYSQL_RES   *result = NULL;


     /** <Hazel-DB-Query SQL="ShortSQLstatement">
	 LongSQLstatement
	 </Hazel-DB-Query>
     */

     dbh = Hazel_MySQL__open();
     if (!dbh) {
	  set_var(DICT_HAZEL, "DBQ_ERROR", TYPE_STR,
		  my_strdup("failed to open database"));
	  return my_strdup("");
     }

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     query = get_var_as_string(fields, "SQL");
     if (*query)
	  query = my_strdup(query);
     else {
	  Text *item;

	  item = render_HZML_Text(tag->body, FALSE);
	  query = text_tostring(item);
	  free_text(item);
     }

     set_var(DICT_HAZEL, "DBQ_ERROR", TYPE_NULL);
     set_var(DICT_HAZEL, "DBQ_ROW_TOTAL", TYPE_INT, 0);

     if (!*query)
	  set_var(DICT_HAZEL, "DBQ_ERROR", TYPE_STR, my_strdup("empty query"));
     else if (mysql_query(dbh, query))
	  set_var(DICT_HAZEL, "DBQ_ERROR", TYPE_STR, dupsprintf(
		       "database query failed: %s", mysql_error(dbh)));
     else {
	  result = mysql_store_result(dbh);

	  if (!result && (mysql_errno(dbh) != 0))
	       set_var(DICT_HAZEL, "DBQ_ERROR", TYPE_STR, dupsprintf(
			    "failed to store query result: %s",
			    mysql_error(dbh)));
	  else {
	       set_var(DICT_HAZEL, "DBQ_ROW_TOTAL", TYPE_INT,
		       mysql_affected_rows(dbh));
	       set_var(DICT_HAZEL, "DBQ_INSERT_ID", TYPE_INT,
		       mysql_insert_id(dbh));
	       mysql_free_result(result);
	  }
     }

     my_free(query);
     nuke_var(fields);

     return my_strdup("");
}

int Hazel_MySQL__create_users_table(void)
{
  /* users table to mimick format of the old user file */
  /* types ['u' - users, 'd' - data file, 'm' - matches file] */
  /* hzgroup - sometimes there's a group in [BRACKETS] that's output before key/val pairs
     like in the 'data file' type (or like in the OPTIONS file for that matter).  The
     hzgroup field is for this purpose. */
  const char users_table[] = "CREATE TABLE `" USERS_TABLE "` ( \
    `clientid`  VARCHAR(64) NOT NULL, \
    INDEX(clientid), \
    `clientdate`  DATETIME, \
    INDEX(clientdate), \
    `newflag`   INT(1), \
    `type`    CHAR(1), \
    `hzgroup` VARCHAR(128), \
    INDEX(hzgroup), \
    `hzkey`   VARCHAR(128) NOT NULL, \
    `hzval`   TEXT \
  ) ENGINE=InnoDB";

  return Hazel_MySQL__create_table( USERS_TABLE, users_table );
}

int Hazel_MySQL__create_orderseq_table(void)
{
  int created = 0;

  /* special table to keep a sequence number (like old orderseq file) for orders */
  const char orderseq_table[] = "CREATE TABLE `" ORDERSEQ_TABLE "` ( \
    `seqnum` INT(11) PRIMARY KEY DEFAULT 0 \
  ) ENGINE=InnoDB";

  /* Default insert of 0 (defined in create) */
  const char insert_default[] = "INSERT INTO `" ORDERSEQ_TABLE "` VALUES(";

  /* Create the orderseq table */
  if ((created = Hazel_MySQL__create_table( ORDERSEQ_TABLE, orderseq_table )) == -1)
    return -1;

  /* Only if the orderseq table was newly created do we do the initial insert */
  if (created == 1) {
    /* Try to read the old orderseq.txt file and initialize it with that, otherwise,
     * it will be a zero by default
    */
    int seqnum = 0;
    char *udir = NULL, *ordfile = NULL, *insert_query = NULL;
    FILE *fp = NULL;

    udir = Hazel_get_users_path(NULL);
    ordfile = dupsprintf("%s/orderseq.txt", udir);
    my_free(udir);

    if ((fp = fopen(ordfile, "r"))) {
     fscanf(fp, "%d", &seqnum);
     fclose(fp);
     seqnum = max(seqnum, get_var_as_integer(DICT_CONFIG, "MIN_ORDER_SEQ", 0));
    }
    my_free(ordfile);

    if (seqnum <= 0)
     insert_query = dupsprintf("%s)", insert_default); /* just closes the value stmt */
    else
     insert_query = dupsprintf("%s%d)", insert_default, seqnum);

    MYSQL       *handle = NULL;
    /* Initialize orderseq table */
    handle = Hazel_MySQL__open();
    if (!handle) {
      hzdebug("Hazel_MySQL__create_orderseq_table: failed to open database");
      return -1;
    }

    /* Set sequence number */
    if (mysql_query(handle, insert_query)) {
      hzdebug("Hazel_MySQL__create_orderseq_table: could not init sequence number using query [%s]: %s",
        insert_query, mysql_error(handle));
      return -1;
    }

    my_free(insert_query);
  }

  return 0;
}

int Hazel_MySQL__create_cache_table(void)
{
  /* This table will hold a digest field for the index and a text field for the cache data. */
  /* Each record will represent a old style "cache file" */
  const char cache_table[] = "CREATE TABLE `" CACHE_TABLE "` ( \
    `digest`  VARCHAR(64) PRIMARY KEY, \
    `datesaved` DATETIME, \
    INDEX(`datesaved`), \
    `val`     TEXT \
  ) ENGINE=InnoDB";

  return Hazel_MySQL__create_table( CACHE_TABLE, cache_table );
}

int Hazel_MySQL__create_table( const char *table_name, const char *create_stmt )
{
  int must_create = 1;
  MYSQL       *handle = NULL;
  MYSQL_RES   *result = NULL;
  MYSQL_ROW    current_row;

  handle = Hazel_MySQL__open();
  if (!handle) {
    hzdebug("Hazel_MySQL__create_table [%s]: failed to open database", table_name);
    return -1;
  }

  if (!(result = mysql_list_tables(handle, NULL))) {
    hzdebug("Hazel_MySQL__create_table [%s]: failed to list tables: %s",
      table_name, mysql_error(handle));
    mysql_free_result(result);
    return -1;
  }

  while((current_row = mysql_fetch_row(result))) {
    if (strsame(current_row[0], table_name)) {
      must_create = 0;
      break;
    }
  }

  if (must_create) {
    if (mysql_query(handle, create_stmt)) {
      hzdebug("Hazel_MySQL__create_table [%s]: could not create table: %s",
        table_name, mysql_error(handle));
      mysql_free_result(result);
      return -1;
    }
    hzdebug("Hazel_MySQL__create_table: new %s table created", table_name);
  }

  mysql_free_result(result);
  return (must_create) ? 1: 0;
}

/* function to increment the sequence number that can be used in order id with ORDER_SEQ */
int plugin_increment_order_id(Var *parms)
{
  int count = 0;
  MYSQL       *handle = NULL;
  MYSQL_RES   *result = NULL;
  MYSQL_ROW    current_row;

  /* UPDATE and SELECT statements we'll need later */
  const char update_seqnum[] = "UPDATE `" ORDERSEQ_TABLE "` SET `seqnum`=`seqnum`+1";
  const char select_seqnum[] = "SELECT `seqnum` FROM `" ORDERSEQ_TABLE "`";

  /* Open database */
  handle = Hazel_MySQL__open();
  if (!handle) {
    hzdebug("plugin_increment_order_id: failed to open database");
    return PLUGIN_FAILED;
  }

  /* Start our transaction */
  mysql_query(handle, START_TRANSACTION);

  /* Update sequence number */
  if (mysql_query(handle, update_seqnum)) {
    hzdebug("plugin_increment_order_id: could not update sequence number using query [%s]: %s",
      update_seqnum, mysql_error(handle));
    mysql_free_result(result);
    return PLUGIN_FAILED;
  }

  /* Get the sequence number.  If this fails, try to roll back our change above */
  if (mysql_query(handle, select_seqnum)) {
    mysql_query(handle, ROLLBACK_TRANSACTION);    
    hzdebug("plugin_increment_order_id: could not get current sequence number using query [%s]: %s",
      select_seqnum, mysql_error(handle));
    return PLUGIN_FAILED;
  }

  /* Store the results */
  if (!(result = mysql_store_result(handle))) {
    mysql_query(handle, ROLLBACK_TRANSACTION);
    hzdebug("plugin_increment_order_id: failed to store query result: %s",
      mysql_error(handle));
    mysql_free_result(result);
    return PLUGIN_FAILED;
  }

  /* Get the first (and should be only) row in this table */
  current_row = mysql_fetch_row(result);

  /* Now end our transaction */
  mysql_query(handle, COMMIT_TRANSACTION);

  /* Get the count (seqnum) as int */
  count = atoi(current_row[0]);

  /* Make sure sequence is greater than MIN_ORDER_SEQ or reset to zero. */
  count = max(count, get_var_as_integer(DICT_CONFIG, "MIN_ORDER_SEQ", 0));

  /* Set ORDER_SEQ */
  set_var(DICT_HAZEL, "ORDER_SEQ", TYPE_INT, count);

  /* Free up and return PLUGIN_HANDLED */
  mysql_free_result(result);
  return PLUGIN_HANDLED;
}

/* Function to handle writing the client information to users table -- we're basically doing what 
   write_client_to_text() does, except we're putting the results into a table instead of Text var
   with a few little precautions.  Here are the steps:

   * Reset the 'newflag' to 0 (this marks current user data as 'old')
   * Insert all the new data (flag for this data is set to 1)
   * Delete the old data (previously set to old above)

 */
int plugin_write_client(void)
{
  int BUFSIZE = 1024;
  time_t newtime;
  long quantity;
  char buf[BUFSIZE+1];
  char *client_id = NULL, *allvalues, *pstr, *query, *escval = NULL;
  Stream *values_stream;
  Var *p;
  MYSQL       *handle = NULL;

  /* SQL Base Statements for the Write Client function */
  const char reset_newflag_base[] = "UPDATE `" USERS_TABLE "` SET `newflag`=0 WHERE `newflag`=1 AND `clientid`=";
  const char insert_newuserdata_base[] = "INSERT INTO `" USERS_TABLE "` \
    (`clientid`,`clientdate`,`newflag`,`type`,`hzgroup`,`hzkey`,`hzval`) VALUES ";
  const char delete_olduserdata_base[] = "DELETE FROM `" USERS_TABLE "` WHERE `newflag`=0 AND `clientid`=";

  /* Get time to be used for this session */
  newtime = time(NULL);

  /* Current client id */
  client_id = (char *)get_client_id_string();
  if (!*client_id)
    return PLUGIN_FAILED;

  /* Build the INSERT statement like write_client_to_text() would */
  values_stream = new_stream(MY_MAX_STRING);

  /* Add selected items with positive quantities. */
  for (p = DICT_SELECTED->next; p; p = p->next) {
    quantity = var_as_integer(p, 0);

    if (quantity > 0) {
      snprintf(buf, BUFSIZE, "('%s',FROM_UNIXTIME('%lu'),'%d','%c','','%s','%ld'),", Hazel_MySQL__SQL_escape_string(client_id), newtime, 1, 'u', Hazel_MySQL__SQL_escape_string(p->name), quantity);
      stream_puts(values_stream, buf);
    }
  }

  /* Write main user data from DICT_SHOPPER_RAW. */
  for (p = DICT_SHOPPER_RAW->next; p; p = p->next) {
    pstr = var_as_string(p);

    /* Don't save fields without values, as they'll be read */
    /* back in as blank/zero/false anyway. */
    if (!(*pstr))
      continue;

    /* Previously hardcoded exceptions are now added to the field */
    /* rules chain in rules.c:get_field_rules.  The odd SEARCH_KEY_ */
    /* family of exceptions remains. */
    if (strbeg(p->name, "SEARCH_KEY_"))
      continue;

    if (!field_rules_save_field(p->name))
      continue;

    escval = Hazel_MySQL__SQL_escape_string(pstr);
    snprintf(buf, BUFSIZE, "('%s',FROM_UNIXTIME('%lu'),'%d','%c','','_%s','%s'),", Hazel_MySQL__SQL_escape_string(client_id), newtime, 1, 'u', Hazel_MySQL__SQL_escape_string(p->name), escape_nl(escval));
    my_free(escval);
    stream_puts(values_stream, buf);
  }

  /* Add order totals. */
  for (p = DICT_TOTALS->next; p; p = p->next) {
    snprintf(buf, BUFSIZE, "('%s',FROM_UNIXTIME('%lu'),'%d','%c','','%%HZT_%s','%s'),", Hazel_MySQL__SQL_escape_string(client_id), newtime, 1, 'u', Hazel_MySQL__SQL_escape_string(p->name), Hazel_MySQL__SQL_escape_string(var_as_string(p)));
    stream_puts(values_stream, buf);
  }

  /* Empty out the values_stream stream and chop off trailing comma */
  allvalues = empty_stream(values_stream);
  allvalues = trimr(allvalues, ',');

  /* Now that we've cycled through the various DICTs, begin our database activity */

  /* Open database */
  handle = Hazel_MySQL__open();
  if (!handle) {
    hzdebug("plugin_write_client: failed to open database");
    return PLUGIN_FAILED;
  }

  /* Start our transaction */
  mysql_query(handle, START_TRANSACTION);

  /* Mark current data as old */
  query = dupsprintf("%s'%s'", reset_newflag_base, Hazel_MySQL__SQL_escape_string(client_id));
  if (mysql_query(handle, query)) {
    mysql_query(handle, ROLLBACK_TRANSACTION);
    hzdebug("plugin_write_client: could not execute query [%s]: %s", query, mysql_error(handle));
    my_free(query);
    return PLUGIN_FAILED;
  }
  my_free(query);

  /* Insert the new data */
  query = dupsprintf("%s%s", insert_newuserdata_base, allvalues);
  my_free(allvalues);
  if (mysql_query(handle, query)) {
    mysql_query(handle, ROLLBACK_TRANSACTION);
    hzdebug("plugin_write_client: could not execute query [%s]: %s", query, mysql_error(handle));
    my_free(query);
    return PLUGIN_FAILED;
  }
  my_free(query);

  /* Delete the old data */
  query = dupsprintf("%s'%s'", delete_olduserdata_base, Hazel_MySQL__SQL_escape_string(client_id));
  if (mysql_query(handle, query)) {
    mysql_query(handle, ROLLBACK_TRANSACTION);
    hzdebug("plugin_write_client: could not execute query [%s]: %s", query, mysql_error(handle));
    my_free(query);
    return PLUGIN_FAILED;
  }

  /* End our transaction */
  mysql_query(handle, COMMIT_TRANSACTION);

  /* Final query Free */
  my_free(query);

  /* If no userfile creation date stored, set one. */
  if (!get_var_as_boolean(DICT_SHOPPER, "USERFILE_CREATION_DATE"))
    set_dict_shopper_safe("USERFILE_CREATION_DATE", TYPE_INT, newtime);

  return PLUGIN_HANDLED;
}

/* Function to handle reading the client information from the users table */
int plugin_read_client(Var *parms)
{
  int keyidx = 0, validx = 1; /* based on SELECT hzkey,hzval below */
  char *client_id = NULL, *tmp, *query;
  Var *ns_shopper = NULL, *ns_selected = NULL;
  MYSQL       *handle = NULL;
  MYSQL_RES   *result = NULL;
  MYSQL_ROW    current_row;

  /* SELECT statement base for users table read */
  const char readclient_stmt_base[] = "SELECT `hzkey`,`hzval` FROM `" USERS_TABLE "` WHERE `type`='u' AND `newflag`=1 AND `clientid`=";

  /* Current client id */
  client_id = get_var_as_string(parms, "CLIENT");
  if (!*client_id) {
    hzdebug("plugin_read_client: was not passed client id so can't read anything.");
    return PLUGIN_FAILED;
  }

  /* Set pointers to the passed in namespaces */
  ns_shopper = get_var_as_var(parms, "NS_SHOPPER");
  ns_selected = get_var_as_var(parms, "NS_SELECTED");

  /* Open database */
  handle = Hazel_MySQL__open();
  if (!handle) {
    hzdebug("plugin_read_client: failed to open database");
    return PLUGIN_FAILED;
  }

  /* Build and do the SELECT */
  query = dupsprintf("%s'%s'", readclient_stmt_base, Hazel_MySQL__SQL_escape_string(client_id));
  if (mysql_query(handle, query)) {
    hzdebug("plugin_read_client: could not execute query [%s]: %s",
      query, mysql_error(handle));
    my_free(query);
    return PLUGIN_FAILED;
  }

  /* Store the results */
  if (!(result = mysql_store_result(handle))) {
    hzdebug("plugin_read_client: failed to store query results for [%s]: %s",
      query, mysql_error(handle));
    my_free(query);
    mysql_free_result(result);
    return PLUGIN_FAILED;
  }

  /* How many results?  If none, return immediately.  No need to go further */
  if (mysql_num_rows(result) < 1) {
    hzdebug("plugin_read_client: no rows returned for query [%s]", query);
    my_free(query);
    mysql_free_result(result);
    return PLUGIN_FAILED; /* mysql was successful, but we have to FAIL here to force a new client id */
  }

  /* Set FIRST_READ_CLIENT_FIELD into ns_shopper */
  if (ns_shopper)
    set_var(ns_shopper, FIRST_READ_CLIENT_FIELD, TYPE_NULL);

  /* Spin through the actual results */
  while((current_row = mysql_fetch_row(result))) {
    if (*current_row[keyidx] == '%') {
      /* These are totals only used by Hazel.pm.  Ignore. */
      continue;
    } else if (ns_selected && (*current_row[keyidx] != '_')) {
      /* A product.  Only use if it's not already set. */
      if (!get_var(ns_selected, current_row[keyidx]))
        set_var(ns_selected, current_row[keyidx], TYPE_STR, my_strdup(current_row[validx]));
      continue;
    } else if (ns_shopper && !get_var(DICT_INPUT, current_row[keyidx]+1)) {
      /* Saved client data.  Skip the underscore and save unless something
         was already passed in during this session. */
      tmp = unescape_nl(my_strdup(current_row[validx]));
      set_var(ns_shopper, current_row[keyidx]+1, TYPE_STR, tmp);
    }
  }

  /* Set LAST_READ_CLIENT_FIELD into ns_shopper */
  if (ns_shopper)
    set_var(ns_shopper, LAST_READ_CLIENT_FIELD, TYPE_NULL);

  /* Free Up */
  mysql_free_result(result);  
  my_free(query);

  return PLUGIN_HANDLED;
}

/* function to purge the "user files". No files are involved anymore.  We are purging
   old session entries from the users table.                                                      */
int plugin_purge_user_files(Var *parms)
{
  int count = 0, age = -1;
  char *query = NULL, *agestr;
  time_t mdate, thetime;
  MYSQL       *handle = NULL;
  MYSQL_RES   *result = NULL;

  /* Base SQL statements we'll need to purge old session data */
  const char select_users_base[] = "SELECT `clientid` FROM `" USERS_TABLE "` WHERE `type`='u' AND `clientdate`<";
  const char delete_users_base[] = "DELETE FROM `" USERS_TABLE "` WHERE `type`='u' AND `clientdate`<";

  /* Open database */
  handle = Hazel_MySQL__open();
  if (!handle) {
    hzdebug("plugin_purge_user_files: failed to open database");
    return PLUGIN_FAILED;
  }

  /* Determine the cut-off date */
  thetime = time(NULL);
  age = get_user_reap_threshold();
  mdate = thetime - age;
  agestr = my_timesub("%Y-%m-%d %H:%M:%S", &mdate, TIMESUB_LOCAL);
  hzdebug("time = [%d], age = [%d], mdate = [%d], agestr = [%s]", thetime, age, mdate, agestr);

  /* Build QUERY that will SELECT clientids we need to purge */
  query = dupsprintf("%s'%s' GROUP BY `clientid`", select_users_base, agestr);
  if (mysql_query(handle, query)) {
    hzdebug("plugin_purge_user_files: could not select clientids for purging with query [%s]: %s",
      query, mysql_error(handle));
    my_free(query);
    my_free(agestr);
    return PLUGIN_FAILED;
  }

  /* Store the results */
  if (!(result = mysql_store_result(handle))) {
    hzdebug("plugin_purge_user_files: failed to store query result: %s", mysql_error(handle));
    mysql_free_result(result);
    my_free(query);
    my_free(agestr);
    return PLUGIN_FAILED;
  }

  /* How many results?  If none, return immediately.  No need to go further */
  count = mysql_num_rows(result);
  hzdebug("PURGE SELECT QUERY: [%s] Count: [%d]", query, count);
  if (count < 1) {
    hzdebug("plugin_purge_user_files: no sessions found older than [%s].  Nothing purged.", agestr);
    mysql_free_result(result);    
    my_free(query);
    my_free(agestr);
    return PLUGIN_HANDLED;
  }

  /* If we make it here, we have something to purge.  Build that query.  Free the old query and result. */
  mysql_free_result(result);  
  my_free(query);
  query = dupsprintf("%s'%s'", delete_users_base, agestr);

  hzdebug("PURGE DELETE QUERY: [%s]", query);

  /* Start our transaction */
  mysql_query(handle, START_TRANSACTION);

  /* Remove old sessions */
  if (mysql_query(handle, query)) {
    mysql_query(handle, ROLLBACK_TRANSACTION);
    hzdebug("plugin_purge_user_files: could not purge old sessions using query [%s]: %s",
      query, mysql_error(handle));
    my_free(query);
    my_free(agestr);
    return PLUGIN_FAILED;
  }

  /* End our transaction */
  mysql_query(handle, COMMIT_TRANSACTION);

  /* Set TOTAL_NUKED inside parms */
  set_var(parms, "TOTAL_NUKED", TYPE_INT, count);

  /* Free up and return PLUGIN_HANDLED */
  my_free(query);
  my_free(agestr);
  return PLUGIN_HANDLED;
}

/* Function to delete an entire clientid session -- used for "forgetme" action */
int plugin_delete_client_files(void)
{
  char *query = NULL, *client_id = NULL;
  MYSQL       *handle = NULL;

  /* Base SQL statement */
  const char delete_users_base[] = "DELETE FROM `" USERS_TABLE "` WHERE `clientid`=";

  /* Current client id */
  client_id = (char *)get_client_id_string();
  if (!*client_id)
    return PLUGIN_FAILED;

  /* Build the query */
  query = dupsprintf("%s'%s'", delete_users_base, Hazel_MySQL__SQL_escape_string(client_id));

  /* Open database */
  handle = Hazel_MySQL__open();
  if (!handle) {
    hzdebug("plugin_delete_client_files: failed to open database");
    return PLUGIN_FAILED;
  }

  /* Start our transaction */
  mysql_query(handle, START_TRANSACTION);

  /* Remove session */
  if (mysql_query(handle, query)) {
    mysql_query(handle, ROLLBACK_TRANSACTION);
    hzdebug("plugin_delete_client_files: could not purge old session using query [%s]: %s",
      query, mysql_error(handle));
    my_free(query);
    return PLUGIN_FAILED;
  }

  /* End our transaction */
  mysql_query(handle, COMMIT_TRANSACTION);

  /* Free up and return PLUGIN_HANDLED */
  my_free(query);
  return PLUGIN_HANDLED;
}

/* function to check whether a clientid exists in the users table */
int plugin_client_exists(Var *parms)
{
  /* Returned values of 'exists'
     1 if client data exists in the users directory,
     0 if no record of the given client exists.
  */

  int exists = 0;
  char *client_id = NULL, *query = NULL;
  MYSQL       *handle = NULL;
  MYSQL_RES   *result = NULL;

  /* Base SQL statement */
  const char select_users_base[] = "SELECT `clientid` FROM `" USERS_TABLE "` WHERE `type`='u' AND `clientid`=";

  /* Bring in the client id that needs checking */
  client_id = get_var_as_string(parms, "CLIENT");
  if (!*client_id) {
    hzdebug("plugin_client_exists: was not passed a client id to check -- fail");
    return PLUGIN_FAILED;
  }

  /* Build the query */
  query = dupsprintf("%s'%s'", select_users_base, Hazel_MySQL__SQL_escape_string(client_id));

  /* Open database */
  handle = Hazel_MySQL__open();
  if (!handle) {
    hzdebug("plugin_client_exists: failed to open database");
    return PLUGIN_FAILED;
  }

  /* execute SELECT */
  if (mysql_query(handle, query)) {
    hzdebug("plugin_client_exists: could not execute select with query [%s]: %s",
      query, mysql_error(handle));
    my_free(query);
    return PLUGIN_FAILED;
  }

  /* Store the results */
  if (!(result = mysql_store_result(handle))) {
    hzdebug("plugin_client_exists: failed to store query result: %s", mysql_error(handle));
    my_free(query);
    mysql_free_result(result);
    return PLUGIN_FAILED;
  }

  /* How many results?  If there are some, set exists to '1' */
  if (mysql_num_rows(result) > 0)
    exists = 1;

  /* Set EXISTS inside parms */
  set_var(parms, "EXISTS", TYPE_INT, exists);

  /* Free up and return PLUGIN_HANDLED */
  my_free(query);
  mysql_free_result(result);
  return PLUGIN_HANDLED;
}

/* Write a cache record to the database.  If it already exists, it will not be created.
 * So make sure in your code, that you check if cache has expired already first by
 * calling plugin_expire_cache_record() hook.                                           */
int plugin_write_cache_record(Var *parms)
{
  char *query = NULL, *digest = NULL, *val = NULL, *escval = NULL;
  MYSQL       *handle = NULL;
  MYSQL_RES   *result = NULL;
  time_t datesaved;

  /* Base SQL statements we'll need */
  const char select_cache[] = "SELECT `digest` FROM `" CACHE_TABLE "` WHERE `digest`=";
  const char insert_cache[] = "INSERT INTO `" CACHE_TABLE "` (`digest`,`datesaved`,`val`) VALUES (";

  /* Get the digest and val from the *parms Var */
  digest = get_var_as_string(parms, "DIGEST");
  if (!*digest) {
    hzdebug("plugin_write_cache_record: no digest sent, can't add cache record");
    return PLUGIN_FAILED;
  }
  val = get_var_as_string(parms, "VAL");
  if (!*val) {
    hzdebug("plugin_write_cache_record: no val sent, can't add cache record");
    return PLUGIN_FAILED;
  }

  /* Get current date */
  datesaved = time(NULL);

  /* Open database */
  handle = Hazel_MySQL__open();
  if (!handle) {
    hzdebug("plugin_write_cache_record: failed to open database");
    return PLUGIN_FAILED;
  }

  /* Build and do the SELECT */
  query = dupsprintf("%s'%s'", select_cache, Hazel_MySQL__SQL_escape_string(digest));
  if (mysql_query(handle, query)) {
    hzdebug("plugin_write_cache_record: could not execute query [%s]: %s",
      query, mysql_error(handle));
    my_free(query);
    return PLUGIN_FAILED;
  }

  /* Store the results */
  if (!(result = mysql_store_result(handle))) {
    hzdebug("plugin_write_cache_record: failed to store query results for [%s]: %s",
      query, mysql_error(handle));
    my_free(query);
    mysql_free_result(result);
    return PLUGIN_FAILED;
  }

  /* How many results?  If the cache record already exists, we stop right here. */
  if (mysql_num_rows(result) >= 1) {
    hzdebug("plugin_write_cache_record: cache record already exists for [%s].  Not writing new one.", digest);
    my_free(query);
    mysql_free_result(result);
    return PLUGIN_FAILED; /* mysql was successful, but we fail here so Hazel knows we have no data */
  }
  /* Don't need this result anymore */
  mysql_free_result(result);
  my_free(query);

  /* Start our new transaction */
  mysql_query(handle, START_TRANSACTION);

  /* Insert the cache record */
  escval = my_strdup(escape_nl(Hazel_MySQL__SQL_escape_string(val)));
  query = dupsprintf("%s'%s',FROM_UNIXTIME('%lu'),'%s')", insert_cache, Hazel_MySQL__SQL_escape_string(digest),
    datesaved, escval);
  if (mysql_query(handle, query)) {
    mysql_query(handle, ROLLBACK_TRANSACTION);
    hzdebug("plugin_write_cache_record: could not insert cache record with query [%s]: %s",
      query, mysql_error(handle));
    my_free(escval);    
    my_free(query);
    return PLUGIN_FAILED;
  }

  /* End our transaction */
  mysql_query(handle, COMMIT_TRANSACTION);

  /* Free up and return PLUGIN_HANDLED */
  my_free(escval);
  my_free(query);
  return PLUGIN_HANDLED;
}

int plugin_read_cache_record(Var *parms) {
  char *query = NULL, *digest = NULL;
  MYSQL       *handle = NULL;
  MYSQL_RES   *result = NULL;
  MYSQL_ROW   current_row;

  const char select_cache[] = "SELECT `val` FROM `" CACHE_TABLE "` WHERE `digest`=";

  /* Get the digest from the *parms Var */
  digest = get_var_as_string(parms, "DIGEST");
  if (!*digest) {
    hzdebug("plugin_read_cache_record: no digest sent, can't read cache record");
    return PLUGIN_FAILED;
  }

  /* Open database */
  handle = Hazel_MySQL__open();
  if (!handle) {
    hzdebug("plugin_read_cache_record: failed to open database");
    return PLUGIN_FAILED;
  }

  /* Build and do the SELECT */
  query = dupsprintf("%s'%s'", select_cache, Hazel_MySQL__SQL_escape_string(digest));
  if (mysql_query(handle, query)) {
    hzdebug("plugin_read_cache_record: could not execute query [%s]: %s",
      query, mysql_error(handle));
    my_free(query);
    return PLUGIN_FAILED;
  }

  /* Store the results */
  if (!(result = mysql_store_result(handle))) {
    hzdebug("plugin_read_cache_record: failed to store query results for [%s]: %s",
      query, mysql_error(handle));
    my_free(query);
    mysql_free_result(result);
    return PLUGIN_FAILED;
  }

  /* How many results?  If none, return immediately.  No need to go further */
  if (mysql_num_rows(result) < 1) {
    hzdebug("plugin_read_cache_record: no rows returned for query [%s]", query);
    my_free(query);
    mysql_free_result(result);
    return PLUGIN_FAILED; /* mysql was successful, but we fail here so Hazel knows we have no data */
  }

  /* Only take the first row since digest is considered unique */
  current_row = mysql_fetch_row(result);
  if (*current_row[0])
    set_var(parms, "VAL", TYPE_STR, unescape_nl(my_strdup(current_row[0])));

  /* Free up and return PLUGIN_HANDLED */
  my_free(query);
  mysql_free_result(result);
  return PLUGIN_HANDLED;  
}

/* This will wipe the entire cache table and return the total number of records removed
 * back to TOTAL_WIPED inside the *parms Var.
 */
int plugin_wipe_cache(Var *parms) {
  MYSQL       *handle = NULL;

  /* SQL statement that wipes it all */
  const char delete_all[] = "DELETE FROM `" CACHE_TABLE;

  /* Open database */
  handle = Hazel_MySQL__open();
  if (!handle) {
    hzdebug("plugin_wipe_cache: failed to open database");
    return PLUGIN_FAILED;
  }

  /* Start our transaction */
  mysql_query(handle, START_TRANSACTION);

  /* Wipe all the cache files */
  if (mysql_query(handle, delete_all)) {
    hzdebug("plugin_wipe_cache: could not wipe the cache with query [%s]: %s",
      delete_all, mysql_error(handle));
    return PLUGIN_FAILED;
  }

  /* mysql_affected_rows always returns some kind of number, so drop it right into parms */
  set_var(parms, "TOTAL_WIPED", TYPE_INT, mysql_affected_rows(handle));

  /* End our transaction */
  mysql_query(handle, COMMIT_TRANSACTION);

  /* Wow, we have nothing to free */
  return PLUGIN_HANDLED;
}

/* Delete a specific record indexed by the digest.  Use this when you need to purge an old record.
 * Pass FORCE via parms if you want it removed regardless of reap time.                             */
int plugin_expire_cache_record(Var *parms) {
  char *query = NULL, *digest = NULL;
  MYSQL       *handle = NULL;
  bool_t force = FALSE;
  time_t reaptime;

  /* Get the digest from the *parms Var */
  digest = get_var_as_string(parms, "DIGEST");
  if (!*digest) {
    hzdebug("plugin_delete_cache_record: no digest sent");
    return PLUGIN_FAILED;
  }

  /* Base SQL statement */
  const char delete_cache_base[] = "DELETE FROM `" CACHE_TABLE "` WHERE `digest`=";

  /* force is TRUE if we want to expire this cache immediately */
  force = get_var_as_boolean(parms, "FORCE");
  if (force) {
    query = dupsprintf("%s'%s'", delete_cache_base, Hazel_MySQL__SQL_escape_string(digest));
  } else {
    /* GET THE CACHE REAP TIME AND ADD datesaved to DELETE statement */
    reaptime = time(NULL) - get_file_cache_threshold();
    query = dupsprintf("%s'%s' AND `datesaved`<FROM_UNIXTIME('%lu')", delete_cache_base,
            Hazel_MySQL__SQL_escape_string(digest),
            reaptime);
  }

  /* Open database */
  handle = Hazel_MySQL__open();
  if (!handle) {
    hzdebug("plugin_delete_cache_record: failed to open database");
    return PLUGIN_FAILED;
  }

  /* Start our transaction */
  mysql_query(handle, START_TRANSACTION);

  /* Remove session */
  if (mysql_query(handle, query)) {
    mysql_query(handle, ROLLBACK_TRANSACTION);
    hzdebug("plugin_delete_cache_record: could not delete this cache record with query [%s]: %s",
      query, mysql_error(handle));
    my_free(query);
    return PLUGIN_FAILED;
  }

  /* End our transaction */
  mysql_query(handle, COMMIT_TRANSACTION);

  /* Free up and return PLUGIN_HANDLED */
  my_free(query);  
  return PLUGIN_HANDLED;
}

/* Check whether a record exists for the given digest */
int plugin_cache_record_exists(Var *parms) {
  char *digest = NULL, *query = NULL;
  MYSQL       *handle = NULL;
  MYSQL_RES   *result = NULL;

  /* Base SQL statement */
  const char select_cache[] = "SELECT `digest` FROM `" CACHE_TABLE "` WHERE `digest`=";

  /* Bring in the client id that needs checking */
  digest = get_var_as_string(parms, "DIGEST");
  if (!*digest) {
    hzdebug("plugin_cache_record_exists: no digest passed in");
    return PLUGIN_FAILED;
  }

  /* Build the query */
  query = dupsprintf("%s'%s'", select_cache, Hazel_MySQL__SQL_escape_string(digest));

  /* Open database */
  handle = Hazel_MySQL__open();
  if (!handle) {
    hzdebug("plugin_cache_record_exists: failed to open database");
    return PLUGIN_FAILED;
  }

  /* execute SELECT */
  if (mysql_query(handle, query)) {
    hzdebug("plugin_cache_record_exists: could not execute select with query [%s]: %s",
      query, mysql_error(handle));
    my_free(query);
    return PLUGIN_FAILED;
  }

  /* Store the results */
  if (!(result = mysql_store_result(handle))) {
    hzdebug("plugin_cache_record_exists: failed to store query result: %s", mysql_error(handle));
    my_free(query);
    mysql_free_result(result);
    return PLUGIN_FAILED;
  }

  /* How many results?  Set EXISTS inside parms */
  set_var(parms, "EXISTS", TYPE_INT, mysql_num_rows(result));

  /* Free up and return PLUGIN_HANDLED */
  my_free(query);
  mysql_free_result(result);
  return PLUGIN_HANDLED;
}

int plugin_init(void)
{

	register_HZML_function("/HAZEL_DB_ROWS",
			    Hazel_MySQL__do_HZML_Hazel_DB_Rows);
	register_HZML_function("/HAZEL_DB_QUERY",
			    Hazel_MySQL__do_HZML_Hazel_DB_Query);

  /* Makes sure a user file isn't created or written to for functions in Hazel that call
   * Hazel_writable_userfiles() to check.                                                   */
  set_var(DICT_HAZEL, "NOWRITE_USERFILES", TYPE_INT, 1);

  /* This will create all the new tables we need, if necessary.  Returns -1 on any failure. */
  if (Hazel_MySQL__create_users_table() == -1)
    return PLUGIN_FAILED;
  if (Hazel_MySQL__create_orderseq_table() == -1)
    return PLUGIN_FAILED;
  if (Hazel_MySQL__create_cache_table() == -1)
    return PLUGIN_FAILED;

	return PLUGIN_PASS;
}

/**

<Hazel-DB-Rows SQL="sqlstatement">
%HZH_DBR_COLNAME, %HZH_DBR_COLNAME, etc
%HZH_DBQ_ROW_COUNT
</Hazel-DB-Rows>
%HZH_DBQ_FIELDS = "foo;bar;baz"
%HZH_DBQ_ROW_TOTAL
%HZH_DBQ_FIELD_TOTAL

<Hazel-DB-Query SQL="sqlstatement">
or fill this with the SQL
</Hazel-DB-Query>

%HZH_DBQ_ERROR mysql_error(MYSQL *)
true if an error was encountered during a query

templates/hooks/pre_action.hzml:
<Hazel-DB-Query SQL="SET SESSION query_cache_type = ON;" />
(To enable caching of all queries.)

**/
