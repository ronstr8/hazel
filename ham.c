
/*******************************************************************/
/***** Hazel's Admin Module Main Routines **************************/
/*******************************************************************/

#include "ham.h"

/*******************************************************************/
/***** Definitions *************************************************/
/*******************************************************************/

char *build_date = __DATE__;
char *build_time = __TIME__;
char *ham_version = HAZEL_VERSION;

Var *DICT_ORDERS;

/*******************************************************************/
/***** Declarations ************************************************/
/*******************************************************************/

bool_t HAM_auth_challenge(void);

char *HAM_build_form_login(const char *note);
void HAM_action_login();
void HAM_action_logout();

char *HAM_build_form_home(const char *note);
void HAM_action_home(void);

char *HAM_parse_action(void);

/* config actions */
void HAM_action_edit_config(void);
void HAM_action_update_config(void);
void HAM_action_help_config(void);

/* option actions */
void HAM_action_options_home(void);
void HAM_action_list_options(void);
void HAM_action_list_option_groups(void);
void HAM_action_edit_option(void);
void HAM_action_edit_option_group(void);
void HAM_action_read_options_file(void);
void HAM_action_write_options_file(void);
void HAM_action_update_option(void);
void HAM_action_delete_option(void);
void HAM_action_update_option_group(void);
void HAM_action_delete_option_group(void);

/* product actions */
void HAM_action_products_home(void);
void HAM_action_export_products(void);
void HAM_action_edit_product(void);
void HAM_action_update_product(void);
void HAM_action_delete_product(void);
void HAM_action_update_product_fields(void);
void HAM_action_list_products(void);
void HAM_action_import_products(void);
void HAM_action_read_products_file(void);
void HAM_action_write_products_file(void);

void HAM_action_import_image(void);

void HAM_action_edit_security(void);

void HAM_action_update_password(void);

void HAM_action_select_theme(void);

/* order actions */
void HAM_action_list_orders(void);
void HAM_action_detail_order(void);
void HAM_action_orders_home(void);
void HAM_action_export_orders(void);
void HAM_action_delete_order(void);
void HAM_action_restore_order(void);
void HAM_action_purge_orders(void);

/* rules actions */
void HAM_action_rules_home(void);
void HAM_action_list_rules_files(void);
void HAM_action_read_rules_file(void);
void HAM_action_write_rules_file(void);

/* user actions */
void HAM_action_list_users(void);
void HAM_action_add_user(void);
void HAM_action_chpass_user(void);
void HAM_action_delete_user(void);
void HAM_action_restore_user(void);
void HAM_action_purge_users(void);

/* template actions */
void HAM_action_list_templates(void);
void HAM_action_read_template(void);
void HAM_action_write_template(void);

/* HAM update actions */
void HAM_action_updates_home(void);
void HAM_action_update_HAM_base_files(void);
void HAM_action_update_cgi(const char *cgi, unsigned int version);
void HAM_action_update_hazel_cat(void);

/* loops actions */
void HAM_action_loops_home(void);

/* payment methods actions */
void HAM_action_payment_methods_home(void);
void HAM_action_read_payment_methods_file(void);
void HAM_action_write_payment_methods_file(void);
void HAM_action_list_payment_methods(void);
void HAM_action_edit_payment_method(void);
void HAM_action_update_payment_method(void);
void HAM_action_delete_payment_method(void);

/* credit type actions */
void HAM_action_read_credit_types_file(void);
void HAM_action_write_credit_types_file(void);
void HAM_action_list_credit_types(void);
void HAM_action_edit_credit_type(void);
void HAM_action_update_credit_type(void);
void HAM_action_delete_credit_type(void);

/* shipping method actions */
void HAM_action_read_shipping_methods_file(void);
void HAM_action_write_shipping_methods_file(void);
void HAM_action_list_shipping_methods(void);
void HAM_action_edit_shipping_method(void);
void HAM_action_update_shipping_method(void);
void HAM_action_delete_shipping_method(void);

/* state actions */
void HAM_action_read_states_file(void);
void HAM_action_write_states_file(void);
void HAM_action_list_states(void);
void HAM_action_edit_state(void);
void HAM_action_update_state(void);
void HAM_action_delete_state(void);

/* country actions */
void HAM_action_read_countries_file(void);
void HAM_action_write_countries_file(void);
void HAM_action_list_countries(void);
void HAM_action_edit_country(void);
void HAM_action_update_country(void);
void HAM_action_delete_country(void);

void HAM_action_dump_default_config_file(void);
void HAM_action_showreg(void);

/*******************************************************************/
/***** Code ********************************************************/
/*******************************************************************/

void HAM_intercept_path_info()
{
	char  *pathinfo = NULL;

	pathinfo = getenv("PATH_INFO");
	if (!pathinfo || !*pathinfo)
		return;

	if (strword(pathinfo, "style")) {
		char  *content_type = NULL, *fn = NULL, *style = NULL;

		content_type = my_strdup("Content-Type: text/css\r\n");
		HAM_HTTP_headers(content_type);
		my_free(content_type);

		fn = HAM_get_system_pathname("templates/style.css");

		if (fn_exists(fn, "r")) {
			HAM_print_template(fn);
		} else {
			style = HAM_build_default_style();
			HAM_printf("%s", style);
			my_free(style);
		}

		my_free(fn);
	        /* Use raw exit() rather than my_exit() to avoid duplicate
	         * log entries. */
		exit(0);
	}

	return;
}

void HAM_initialize(int argc, char *argv[])
{
	char  *tmpstr = NULL;

	set_traps();
	my_srandom(-1);

	set_var(DICT_HAZEL, "HAM_VERSION", TYPE_STR, my_strdup(ham_version));
	set_var(DICT_HAZEL, "HAZEL_VERSION", TYPE_STR, my_strdup(HAZEL_VERSION));

	set_var(DICT_HAZEL, "HAZEL_ARGC", TYPE_NUM, argc);
	if (argc)
		set_var(DICT_HAZEL, "HAZEL_ARGV0", TYPE_STR, chrsub(my_strdup(argv[0]), '\\', '/'));

	set_var(DICT_TWEAKS, "FILL_PRODUCTS_RAW", TYPE_INT, 1);

#ifdef WIN32
	StartWinsock();
#else
	if (fn_setuid(argv[0]))
		set_var(DICT_HAZEL, "HAM_SETUID", TYPE_INT, 1);
	else
		set_var(DICT_HAZEL, "HAM_SETUID", TYPE_NULL);
#endif

	DICT_ORDERS = new_var("[ORDERS]");

	HAM_HZML_initialize();

	set_var(DICT_URL, "HAM", TYPE_STR, my_strdup(HAM_HTML_form_action_url()));

	tmpstr = dupsprintf("P3P: CP=\"ALL DSP COR CURa ADMa OUR NOR \
	     IND UNI PUR COM NAV STA\"\r\n");
	HAM_HTTP_headers(tmpstr);
	my_free(tmpstr);
}

/* 
 * Search for a passed ACTION_*, or revert to whatever ACTION field
 * was passed.  Returned value should be free'd when finished. 
 * 
 * Return the parsed action as an uppercased string.
 */
char *HAM_parse_action(void)
{
	Var   *v = NULL;
	char  *action = NULL;

	for (v = DICT_INPUT->next; v; v = v->next) {
		if (!strbeg(var_name(v), "ACTION_"))
			continue;

		if (action)
			my_free(action);
		action = my_strdup(var_name(v) + 7);
	}

	if (action)
		return UPPERCASE(action);

	return UPPERCASE(my_strdup(get_var_as_string(DICT_INPUT, "ACTION")));
}

/*******************************************************************/
/***** Main ********************************************************/
/*******************************************************************/

int main(int argc, char *argv[])
{
	char  *action = NULL;

	Hazel_initialize();
	HAM_initialize(argc, argv);

	/** FIXME: Disable access if !is_secure_request()? **/
	if ((argc > 1) && (strisame(argv[1], "-v") || strisame(argv[1], "--version")))
		show_version(0);

	/** Slurp in the config file. **/
	fill_config();

	/** FIXME: ugly little second write of %HZU_HAM-- FIX THIS **/
	set_var(DICT_URL, "HAM", TYPE_STR, my_strdup(HAM_HTML_form_action_url()));

	/** This possibly serves the HAM stylesheet. */
	HAM_intercept_path_info();

	if (!HAM_maybe_receive_multipart())
		fill_query();

#ifndef DISABLE_PLUGINS
	/* Initialize plugins. */
	init_plugins();
#endif

	initialize_client();
	set_client_http_data();
	maybe_repopulate_url_namespace();
	maybe_securify_url();
	rewrite_multiple_input_values();

	action = HAM_parse_action();
	set_dict_shopper_safe("ACTION", TYPE_STR, my_strdup(action));

	if (poll_plugins("HAM_plugin_pre_action", NULL) == PLUGIN_HANDLED) {
		;
	} else if (HAM_auth_challenge()) {
		/* User was validated, so load prefs and route actions. */
		/*hzdebug("HAM_auth_challenge() => authenticated"); */

		HAM_load_user_prefs();

		/** When authed_action is called, we have a HAM_uid() **/
		if (poll_plugins("HAM_plugin_authed_action", NULL) == PLUGIN_HANDLED) {
			;
		} else if (strsame(action, "VERSION")) {
			show_version(1);
		} else if (strsame(action, "SHOWREG")) {
			HAM_action_showreg();
		} else if (strsame(action, "DUMPDEFCFG")) {
			HAM_action_dump_default_config_file();
		} else if (strsame(action, "LOGOUT")) {
			HAM_action_logout();
		} else if (strsame(action, "LOGIN")) {
			HAM_action_login();
		} else if (strsame(action, "EDIT_SECURITY")) {
			HAM_action_edit_security();
		} else if (strsame(action, "UPDATE_PASSWORD")) {
			HAM_action_update_password();
		} else if (HAM_uid() == HAM_UID_INSTALL) {
			/* Only installation actions are allowed for this user. */
			HAM_route_install_action(action);
			hzdebug("route_action() => HAM_UID_INSTALL pass to route_install_action");
		} else if (strsame(action, "EDIT_CONFIG")) {
			HAM_action_edit_config();
		} else if (strsame(action, "HELP_CONFIG")) {
			HAM_action_help_config();
		} else if (strsame(action, "UPDATE_CONFIG")) {
			HAM_action_update_config();
		} else if (strsame(action, "UPDATE_PRODUCT_FIELDS")) {
			HAM_action_update_product_fields();
		} else if (strsame(action, "SELECT_THEME")) {
			HAM_action_select_theme();
		} else if (strsame(action, "ORDERS")) {
			HAM_action_orders_home();
		} else if (strsame(action, "LIST_ORDERS")) {
			HAM_action_list_orders();
		} else if (strsame(action, "DETAIL_ORDER")) {
			HAM_action_detail_order();
		} else if (strsame(action, "DELETE_ORDER")) {
			HAM_action_delete_order();
		} else if (strsame(action, "RESTORE_ORDER")) {
			HAM_action_restore_order();
		} else if (strsame(action, "PURGE_ORDERS")) {
			HAM_action_purge_orders();
		} else if (strsame(action, "OPTIONS")) {
			HAM_action_options_home();
		} else if (strsame(action, "LIST_OPTIONS")) {
			HAM_action_list_options();
		} else if (strsame(action, "LIST_OPTION_GROUPS")) {
			HAM_action_list_option_groups();
		} else if (strsame(action, "EDIT_OPTION")) {
			HAM_action_edit_option();
		} else if (strsame(action, "EDIT_OPTION_GROUP")) {
			HAM_action_edit_option_group();
		} else if (strsame(action, "READ_OPTIONS_FILE")) {
			HAM_action_read_options_file();
		} else if (strsame(action, "WRITE_OPTIONS_FILE")) {
			HAM_action_write_options_file();
		} else if (strsame(action, "UPDATE_OPTION")) {
			HAM_action_update_option();
		} else if (strsame(action, "DELETE_OPTION")) {
			HAM_action_delete_option();
		} else if (strsame(action, "UPDATE_OPTION_GROUP")) {
			HAM_action_update_option_group();
		} else if (strsame(action, "DELETE_OPTION_GROUP")) {
			HAM_action_delete_option_group();
		} else if (strsame(action, "PRODUCTS")) {
			HAM_action_products_home();
		} else if (strsame(action, "LIST_PRODUCTS")) {
			HAM_action_list_products();
		} else if (strsame(action, "EDIT_PRODUCT")) {
			HAM_action_edit_product();
		} else if (strsame(action, "UPDATE_PRODUCT")) {
			HAM_action_update_product();
		} else if (strsame(action, "DELETE_PRODUCT")) {
			HAM_action_delete_product();
		} else if (strsame(action, "IMPORT_PRODUCTS")) {
			HAM_action_import_products();
		} else if (strsame(action, "EXPORT_PRODUCTS")) {
			HAM_action_export_products();
/* This feature is disabled until further notice 
		} else if (strsame(action, "READ_PRODUCTS_FILE")) {
			HAM_action_read_products_file();
		} else if (strsame(action, "WRITE_PRODUCTS_FILE")) {
			HAM_action_write_products_file();
*/
		} else if (strsame(action, "IMPORT_IMAGE")) {
			HAM_action_import_image();
		} else if (strsame(action, "EXPORT_ORDERS")) {
			HAM_action_export_orders();
		} else if (strsame(action, "LIST_USERS")) {
			HAM_action_list_users();
		} else if (strsame(action, "ADD_USER")) {
			HAM_action_add_user();
		} else if (strsame(action, "CHPASS_USER")) {
			HAM_action_chpass_user();
		} else if (strsame(action, "DELETE_USER")) {
			HAM_action_delete_user();
		} else if (strsame(action, "RESTORE_USER")) {
			HAM_action_restore_user();
		} else if (strsame(action, "PURGE_USERS")) {
			HAM_action_purge_users();
		} else if (strsame(action, "TEMPLATES")) {
			HAM_action_list_templates();
		} else if (strsame(action, "LIST_TEMPLATES")) {
			HAM_action_list_templates();
		} else if (strsame(action, "READ_TEMPLATE")) {
			HAM_action_read_template();
		} else if (strsame(action, "WRITE_TEMPLATE")) {
			HAM_action_write_template();
		} else if (strsame(action, "RULES")) {
			HAM_action_rules_home();
		} else if (strsame(action, "LIST_RULES_FILES")) {
			HAM_action_list_rules_files();
		} else if (strsame(action, "READ_RULES_FILE")) {
			HAM_action_read_rules_file();
		} else if (strsame(action, "WRITE_RULES_FILE")) {
			HAM_action_write_rules_file();
		} else if (strsame(action, "UPDATES")) {
			HAM_action_updates_home();
		} else if (strsame(action, "UPDATE_HAM")) {
			HAM_action_update_HAM_base_files();
		} else if (strsame(action, "UPDATE_HAZEL")) {
			HAM_action_update_cgi("hazel", atoi(ham_version));
		} else if (strsame(action, "UPDATE_HAZEL_CGI")) {
			HAM_action_update_cgi("hazel", atoi(ham_version));
		} else if (strsame(action, "UPDATE_HAM_CGI")) {
			HAM_action_update_cgi("ham", atoi(ham_version));
		} else if (strsame(action, "UPDATE_HAZEL_CAT")) {
			HAM_action_update_hazel_cat();
		} else if (strsame(action, "LOOPS")) {
			HAM_action_loops_home();
		} else if (strsame(action, "PAYMENT_METHODS")) {
			HAM_action_payment_methods_home();
		} else if (strsame(action, "READ_PAYMENT_METHODS_FILE")) {
			HAM_action_read_payment_methods_file();
		} else if (strsame(action, "WRITE_PAYMENT_METHODS_FILE")) {
			HAM_action_write_payment_methods_file();
		} else if (strsame(action, "LIST_PAYMENT_METHODS")) {
			HAM_action_list_payment_methods();
		} else if (strsame(action, "EDIT_PAYMENT_METHOD")) {
			HAM_action_edit_payment_method();
		} else if (strsame(action, "UPDATE_PAYMENT_METHOD")) {
			HAM_action_update_payment_method();
		} else if (strsame(action, "DELETE_PAYMENT_METHOD")) {
			HAM_action_delete_payment_method();
		} else if (strsame(action, "READ_CREDIT_TYPES_FILE")) {
			HAM_action_read_credit_types_file();
		} else if (strsame(action, "WRITE_CREDIT_TYPES_FILE")) {
			HAM_action_write_credit_types_file();
		} else if (strsame(action, "LIST_CREDIT_TYPES")) {
			HAM_action_list_credit_types();
		} else if (strsame(action, "EDIT_CREDIT_TYPE")) {
			HAM_action_edit_credit_type();
		} else if (strsame(action, "UPDATE_CREDIT_TYPE")) {
			HAM_action_update_credit_type();
		} else if (strsame(action, "DELETE_CREDIT_TYPE")) {
			HAM_action_delete_credit_type();
		} else if (strsame(action, "READ_SHIPPING_METHODS_FILE")) {
			HAM_action_read_shipping_methods_file();
		} else if (strsame(action, "WRITE_SHIPPING_METHODS_FILE")) {
			HAM_action_write_shipping_methods_file();
		} else if (strsame(action, "LIST_SHIPPING_METHODS")) {
			HAM_action_list_shipping_methods();
		} else if (strsame(action, "EDIT_SHIPPING_METHOD")) {
			HAM_action_edit_shipping_method();
		} else if (strsame(action, "UPDATE_SHIPPING_METHOD")) {
			HAM_action_update_shipping_method();
		} else if (strsame(action, "DELETE_SHIPPING_METHOD")) {
			HAM_action_delete_shipping_method();
		} else if (strsame(action, "READ_STATES_FILE")) {
			HAM_action_read_states_file();
		} else if (strsame(action, "WRITE_STATES_FILE")) {
			HAM_action_write_states_file();
		} else if (strsame(action, "LIST_STATES")) {
			HAM_action_list_states();
		} else if (strsame(action, "EDIT_STATE")) {
			HAM_action_edit_state();
		} else if (strsame(action, "UPDATE_STATE")) {
			HAM_action_update_state();
		} else if (strsame(action, "DELETE_STATE")) {
			HAM_action_delete_state();
		} else if (strsame(action, "READ_COUNTRIES_FILE")) {
			HAM_action_read_countries_file();
		} else if (strsame(action, "WRITE_COUNTRIES_FILE")) {
			HAM_action_write_countries_file();
		} else if (strsame(action, "LIST_COUNTRIES")) {
			HAM_action_list_countries();
		} else if (strsame(action, "EDIT_COUNTRY")) {
			HAM_action_edit_country();
		} else if (strsame(action, "UPDATE_COUNTRY")) {
			HAM_action_update_country();
		} else if (strsame(action, "DELETE_COUNTRY")) {
			HAM_action_delete_country();
		} else if (strsame(action, "HOME")) {
			HAM_action_home();
		} else if (HAM_route_install_action(action)) {
			hzdebug("route_action() => normal UID pass to route_install_action");
		} else {
			if (*action)
				set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, "<div class=\"errmsg\"><p>Unknown HAM action.</p></div>");
			HAM_action_home();
		}
	} else if (strsame(action, "VERSION")) {
		show_version(1);
	} else if (strsame(action, "SHOWREG")) {
		HAM_action_showreg();
	} else if (strsame(action, "LOGIN")) {
		HAM_action_login();
	} else if (strsame(action, "EDIT_SECURITY")) {
		HAM_action_edit_security();
	} else if (strsame(action, "UPDATE_PASSWORD")) {
		HAM_action_update_password();
	} else if (HAM_install_lockfile_exists()) {
		char *output = NULL;

		output = HAM_build_form_login("<p>The HAM is currently \
locked in the install process. It does this by writing a file named \
" HAM_INSTALL_LOCKFILE " in the same directory as itself. That file \
contains the Internet address of the person who initiated the install \
process. If you are that person, your Internet address may have changed in \
the middle of the install. To continue, simply login to your server \
(eg. via FTP) and delete the "HAM_INSTALL_LOCKFILE " file.</p><p>Or, if you \
do have a username and password, login below.</p>");
		HAM_printf("%s", output);
		my_free(output);
	} else {
		HAM_action_login();
	}

	poll_plugins("HAM_plugin_post_action", NULL);

	if (*action)
		my_free(action);

	HAM_save_user_prefs();

	my_exit(0);

	return 0;
}

/*******************************************************************/
/***** Version and Error Reporting *********************************/
/*******************************************************************/

void show_version(int web)
{
	extern char  *build_date, *build_time;

	if (web)
		fputs("Content-type: text/plain\r\n", stdout);

	printf("Hazel Admin Module (\"HAM\") %s\r\n", ham_version);
	printf("\tBuilt %s %s on %s\r\n", build_date, build_time, HOSTTYPE);
	printf("\t%s <%s>\r\n", HAZEL_COPYRIGHT, HAZEL_COPYRIGHT_URL);

	my_exit(0);
}

void trap_signal(int sig)
{
	static bool_t recurse = 0;

	if (recurse)
		exit(1 + sig);
	recurse = 1;

	fputs("Content-type: text/html\r\n", stdout);
	fputs("<html>\r\n<head>\r\n<title>HAM Error</title>\r\n</head>\r\n<body>\
		\r\n<h1>HAM Error</h1>\r\n", stdout);
	printf("<blockquote><p><em>HAM has encountered an error \
		{#%d, \"%s\"}, which prevents the completion of your \
		request. This could be an error in the program code, or a \
		merchant misconfiguration. If the error persists, \
		please contact Netsville.</em></p></blockquote>\r\n", sig, 
		byteMark(NULL));
	printf("\r\n<hr>\r\n<img src=\"%s?signal=%d&version=%s&bytemark=%s\">\
		<address><a href=\"%s\">%s</a></address>\r\n", 
		HAZEL_TRAUMA_URL, sig, ham_version,
		byteMark(NULL), "http://hazel.netsville.com/", 
		"http://hazel.netsville.com/");
	fputs("\r\n</body></html>\r\n", stdout);

	my_exit(1 + sig);
}

/*******************************************************************/
/***** Authentication Gateway **************************************/
/*******************************************************************/

/*
 * Check that the current session is beign used by a connected user.
 * Set %HZH_HAM_UID and eturn TRUE if so, return FALSE if a login
 * screen should be presented in lieu of any passed action.
 * 
 * Return TRUE if user passes the auth challenge, false otherwise.
 */
bool_t HAM_auth_challenge(void)
{
	int     uid = 0;
	bool_t  got_pwd = FALSE;
	char   *fn = NULL, *username = NULL, *password = NULL;

	fn = HAM_get_system_pathname("passwd.txt");
	got_pwd = fn_exists(fn, "r");
	my_free(fn);

        /*hzdebug("HAM_auth_challenge: got_pwd? %s", got_pwd ? "Yes" : "No");*/

	if (!HAM_install_lockfile_exists() && !got_pwd) {
		/* If no lock file and no password file, then create a lockfile */
		/* authorize the session for the install process. */

		/*hzdebug("HAM_auth_challenge: creating install lockfile");*/

		if (HAM_install_lockfile_create()) {
			set_var(DICT_HAZEL, "HAM_LOGIN_METHOD", TYPE_STR, 
				my_strdup("via install lock file"));
			set_var(DICT_HAZEL, "HAM_UID", TYPE_INT, 
				HAM_UID_INSTALL);

			return TRUE;
		} else {
			HAM_die("HAM cannot create the lock file in the \
				current directory. Check that you have \
				permission to write to your cgi-bin \
				directory.");
		}
		/*return FALSE;*/
	}

	uid = HAM_cookie_login();
	if (uid >= 0) {
		/*hzdebug("HAM_auth_challenge: cookie login succeeded"); */

		set_var(DICT_HAZEL, "HAM_LOGIN_METHOD", TYPE_STR, my_strdup("via cookie"));
		set_var(DICT_HAZEL, "HAM_UID", TYPE_INT, uid);

		return TRUE;
	}

	username = get_var_as_string(DICT_INPUT, "HAM_USERNAME");
	password = get_var_as_string(DICT_INPUT, "HAM_PASSWORD");

	uid = HAM_attempt_login(username, password);
	if (uid >= 0) {
		char *cookie = NULL;

		cookie = HAM_cookie_bake(username, password);
		if (cookie) {
			HAM_HTTP_headers(cookie);
			my_free(cookie);
		}

		/*hzdebug("HAM_auth_challenge: cookie=%s;", cookie); */
		/*hzdebug("HAM_auth_challenge: form login succeeded"); */

		set_var(DICT_HAZEL, "HAM_LOGIN_METHOD", TYPE_STR, my_strdup("via form input"));
		set_var(DICT_HAZEL, "HAM_UID", TYPE_INT, uid);

		return TRUE;
	}

	if (HAM_install_lockfile_pass()) {
		/*hzdebug("HAM_auth_challenge: install lockfile exists"); */

		set_var(DICT_HAZEL, "HAM_LOGIN_METHOD", TYPE_STR, my_strdup("via install lock file"));
		set_var(DICT_HAZEL, "HAM_UID", TYPE_INT, HAM_UID_INSTALL);

		return TRUE;
	}

	return FALSE;
}


/*******************************************************************/
/***** Misc. Actions ***********************************************/
/*******************************************************************/

/*
 * Return HTML form requesting login username and password.
 */
char *HAM_build_form_login(const char *note)
{
	char   *tmp = NULL;
	Stream *html = NULL;

	html = new_stream(MY_MAX_STRING);

	tmp = HAM_HTML_head("HAM: Login", NULL);
	stream_puts(html, tmp);
	my_free(tmp);

	if (note)
		stream_puts(html, note);

	stream_printf(html, "<form method=\"POST\" action=\"%s\">\r\n", 
		HAM_HTML_form_action_url());

	stream_puts(html, "<p>First your username:</p>\r\n");
	stream_puts(html, "<input type=\"text\" size=\"40\" \
		name=\"HAM_USERNAME\" value=\"\">\r\n\r\n");

	stream_puts(html, "<p>Then your password:</p>\r\n");
	stream_puts(html, "<input type=\"password\" size=\"40\" \
		name=\"HAM_PASSWORD\" value=\"\">\r\n\r\n");

	/* The action here should be blank, to fall through to the action entered
	 * when the user tried to enter the catalog, or we fill it in here */
	stream_puts(html, "<p><input type=\"submit\" name=\"Action_Home\" \
		value=\"Next\"></p>\r\n");
	stream_puts(html, "<p>Click the button above to submit your input \
		for validation by the HAM.</p>\r\n\r\n");
	stream_puts(html, "</form>\r\n");

	tmp = HAM_HTML_foot();
	stream_puts(html, tmp);
	my_free(tmp);

	return empty_stream(html);
}

void HAM_action_login(void)
{
	char  *fn = NULL;

	fn = HAM_get_system_pathname("templates/login.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_logout(void)
{
	char  *fn = NULL, *cookie = NULL;

	cookie = HAM_cookie_burn();
	HAM_HTTP_headers(cookie);
	my_free(cookie);

	set_var(DICT_HAZEL, "HAM_UID", TYPE_INT, HAM_UID_NOBODY);
	set_var(DICT_HAZEL, "HAM_USERNAME", TYPE_NULL);
	set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, my_strdup("<p>Your cookie \
		has been burned and you have been logged out.</p>"));

	fn = HAM_get_system_pathname("templates/login.html");
	HAM_print_template(fn);
	my_free(fn);
}

/* Return HTML Form with HAM Main Menu. */
char *HAM_build_form_home(const char *note)
{
	char   *tmp = NULL;
	Stream *html = NULL;

	html = new_stream(MY_MAX_STRING);

	tmp = HAM_HTML_head("HAM: Main Menu", NULL);
	stream_puts(html, tmp);
	my_free(tmp);

	if (note)
		stream_puts(html, note);

	tmp = HAM_HTML_foot();
	stream_puts(html, tmp);
	my_free(tmp);

	return empty_stream(html);
}

void HAM_action_home(void)
{
	char  *fn = NULL, *output = NULL;

	fn = HAM_get_system_pathname("templates/home.html");

	if (!HAM_print_template(fn)) {
		output = HAM_build_form_home("<p>Welcome, to the HAM.</p>\r\n");
		HAM_printf("%s", output);
		my_free(output);
	}

	my_free(fn);
}

/*******************************************************************/
/***** Products ****************************************************/
/*******************************************************************/

void HAM_action_products_home(void)
{
	char  *fn = NULL;

	fn = get_products_file_pathname();
	if (!fn_exists(fn, "r")) {
		char  *h3fn = NULL;

		h3fn = strsub(fn, ".txt", "");
		if (fn_exists(h3fn, "r")) {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>\
Your products file is named in the H3 style, without a .txt extension. In \
order to use HAM to edit the file, you must rename it to products.txt and \
set PRODUCTS_FILE:products.txt in your hazel.config.</p>\r\n\r\n</div>\r\n"));
			my_free(h3fn);
		}
	}

	fn = HAM_get_system_pathname("templates/products_home.html");
	HAM_print_template(fn);
	my_free(fn);
}

/*
 * Build a products.txt file in Hazel's products file format
 * from an imported CSV or TAB delimited file. Set a 
 * success message or an error message if something goes wrong. 
 * Load the import_products template.
 */
void HAM_action_import_products(void)
{
	char *fn = NULL, *format = NULL, *result = NULL;
	char *filename = NULL, *r = NULL;
	bool_t overwrite = FALSE;

	HAM_challenge_user("products:w", TRUE);

	fn = get_var_as_string(DICT_INPUT, "UPLOAD_PRODUCTS");
	overwrite = get_var_as_boolean(DICT_INPUT, "OVERWRITE_PRODUCTS");
	/* FIXME: TAB delimited is the default import format */
	if (get_var_as_boolean(DICT_CONFIG, "HAM_IMPORT_FORMAT"))
		format = get_var_as_string(DICT_CONFIG, "HAM_IMPORT_FORMAT");
	else
		format = "TAB";

	if (fn && *fn) {
		result = HAM_products_import(fn, format, overwrite);

		/* get the filename portion of fn */
		r = strrchr(fn, MY_SEP);
		filename = (r != NULL) ? strdupfrom(fn, r) : my_strdup(fn);

		if (result) {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
				dupsprintf("<div class=\"errmsg\"><p>Error importing %s: %s</p></div>", 
				filename, result));
			my_free(result);
		} else {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
				dupsprintf("<div class=\"okmsg\"><p>%s imported successfully.</p></div>", 
				filename));
		}

		my_free(fn);
		my_free(filename);
	}

	HAM_print_template(HAM_get_system_pathname("templates/import_products.html"));
	HAM_log_action("import_products()");
}

/*
 * Assign a newly imported image to current product's file
 * IMAGE field. Write the products file. Set a success 
 * message or an error message if something goes wrong. 
 * Reload the current product and then load the edit_product
 * template.
 */
void HAM_action_import_image(void)
{
	char *skuid = NULL, *uploadfile = NULL, *errmsg = NULL;
	Var  *newproduct = NULL, *v = NULL, *single = NULL;
	List *updated = NULL;
	char *varname = NULL, *result = NULL, *freetext = NULL;

	HAM_challenge_user("products:w", TRUE);

	uploadfile = get_var_as_string(DICT_INPUT, "UPLOAD_IMAGE");
	if (fn_exists(uploadfile, "r")) {
		errmsg = HAM_products_image_import(uploadfile);
		if (errmsg)
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
				dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>Error \
				uploading file: %s</p>\r\n\r\n</div>\r\n", errmsg));
		else
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
				  dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>Image \
				  uploaded successfully</p>\r\n\r\n</div>\r\n"));
	}

	/* write new image to the products file */
	newproduct = new_var(NULL);
	skuid = UPPERCASE(get_var_as_string(DICT_INPUT, "ITEM"));
	set_var(newproduct, "SKUID", TYPE_STR, skuid);

	/* set the product image to the filename part of the path of the file you just uploaded */
	set_var(newproduct, "IMAGE", TYPE_STR, my_strdup(strrchr(uploadfile, '/') + 1));

	if (*skuid) {
		updated = HAM_products_update(newproduct, &result, FALSE);
		if (result) {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a \
				problem writing to your products file: %s</p>\r\n\r\n\
				</div>\r\n", result));
		} else if (Hazel_list_length(updated)) {
			char *enlisted;

			enlisted = HAM_HTML_enlist_values(updated);
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>The following \
				fields were successfully updated:</p>\r\n\r\n%s\r\n\r\n\
				</div>\r\n", enlisted));
			my_free(enlisted);
		} else {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
				dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>No fields \
				changed; none updated.</p>\r\n\r\n</div>\r\n"));
		}

		single = new_var(NULL);
		set_var(single, skuid, TYPE_NULL);
		fill_products(single);	/* update the products */
		current_product(get_product_root(skuid));	/* reload the current product */
		nuke_var(single);
	}

	HAM_print_template(HAM_get_system_pathname("templates/edit_product.html"));
	HAM_log_action("import_image()");
}

void HAM_action_export_products(void)
{
	char *extension = NULL, *errmsg = NULL;
	char *fn = NULL;

	HAM_challenge_user("products:r", TRUE);

	extension = get_var_as_string(DICT_INPUT, "CONFIRM_EXPORT_PRODUCTS");
	if (!*extension) {
		fn = HAM_get_system_pathname("templates/export_products.html");
		HAM_print_template(fn);
		my_free(fn);
	} else {
		char *rfn, *ffn;
		if (strisame(extension, "Comma"))
			extension = "csv";
		else if (strisame(extension, "Tab"))
			extension = "tab";
		else if (strisame(extension, "Custom"))
			extension = "txt";
		else
			extension = get_var_as_string(DICT_CONFIG, "HAM_EXPORT_FORMAT");

		rfn = dupsprintf("export/products.%s", extension);
		ffn = HAM_get_system_pathname(rfn);
		my_free(rfn);

		errmsg = HAM_products_export(ffn, extension);

		if (errmsg) {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>Error \
				exporting products file: %s</p>\r\n\r\n</div>\r\n", errmsg));
			fn = HAM_get_system_pathname("templates/export_products.html");
			HAM_print_template(fn);
			my_free(fn);
		} else {
			char *suggestedfilename = NULL;

			suggestedfilename = dupsprintf("products.%s", extension);
			deliver_file(ffn, suggestedfilename);
			my_free(suggestedfilename);
		}

		my_free(ffn);
	}

	HAM_log_action("export_products()");
}

void HAM_action_edit_product(void)
{
	char  *fn = NULL, *skuid = NULL;

	HAM_challenge_user("products:r", TRUE);

	skuid = get_var_as_string(DICT_INPUT, "ITEM");
	if (*skuid) {
		Var *single = NULL;

		single = new_var(NULL);

		set_var(single, skuid, TYPE_NULL);
		fill_products(single);
		current_product(get_product_root(skuid));

		nuke_var(single);
	}

	/* sets the %HZM_HAM_PRODUCT_FIELDS variable if not already set */
	(void)HAM_products_get_product_fields();

	fn = HAM_get_system_pathname("templates/edit_product.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_list_products(void)
{
	char  *fn = NULL;

	HAM_challenge_user("products:r", TRUE);

	fn = HAM_get_system_pathname("templates/list_products.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_update_product_fields(void)
{
	List  *updated = NULL;
	char  *fn = NULL, *result = NULL;

	HAM_challenge_user("config:w", TRUE);

	updated = HAM_products_find_all_fields();

	if (Hazel_list_length(updated) > 0) {
		char	*enlisted = NULL, *serialized = NULL;
		List	*configupdated = NULL;
		Var	*newconfig = NULL;

		enlisted = HAM_HTML_enlist_values(updated);
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
		      dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>The following product \
fields were found:</p>\r\n\r\n%s\r\n\r\n</div>\r\n", enlisted));
		my_free(enlisted);

		serialized = list_serialize(updated, ';');
		newconfig = new_var(NULL);
		set_var(newconfig, "HAM_PRODUCT_FIELDS", TYPE_STR, my_strdup(serialized));
		set_var(DICT_CONFIG, "HAM_PRODUCT_FIELDS", TYPE_STR, my_strdup(serialized));
		my_free(serialized);

		result = NULL;
		configupdated = HAM_update_config(newconfig, &result);

		if (result) {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>\
Found product fields, but were unable to update your hazel.config with \
those new fields.\r\n\r\n</div>\r\n"));
			my_free(result);
		}

		if (configupdated)
			free_list(configupdated);
		free_list(updated);
	} else {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
		     dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>No fields found; \
		     use defaults instead.</p>\r\n\r\n</div>\r\n"));
	}

	fn = HAM_get_system_pathname("templates/edit_product.html");
	HAM_print_template(fn);
	my_free(fn);

	HAM_log_action_results("update_product_fields()", updated);
}

/*
* Take any PRODUCT_* fields passed and write them to the products file
* for the PRODUCT_SKUID record given.
*/
void HAM_action_update_product(void)
{
	Var    *newproduct = NULL, *v = NULL;
	List   *updated = NULL;
	bool_t  skuid_only = TRUE;
	char   *varname = NULL, *result = NULL, *freetext = NULL;
	char   *fn = NULL, *skuid = NULL;

	HAM_challenge_user("products:w", TRUE);

	newproduct = new_var(NULL);

	for (v = DICT_INPUT->next; v; v = v->next) {
		varname = var_name(v);

		varname = var_name(v);
		if (!stribeg(varname, "PRODUCT_"))
			continue;

		varname += 8;
		if (strbeg(varname, "_"))
			continue;

		set_var(newproduct, varname, TYPE_STR, 
			my_strdup(var_as_string(v)));

		if (!strsame(varname, "SKUID") && var_as_boolean(v))
			skuid_only = FALSE;
	}

	freetext = get_var_as_string(DICT_INPUT, "PRODUCT__TEXTAREA");
	if (*freetext) {
		Text *unbroken, *broken;
		TextString *ts;
		ColonBlow f;

		unbroken = new_text(my_strdup(freetext));
		broken = break_text(unbroken);
		free_text(unbroken);

		for (ts = broken->first; ts; ts = ts->next) {
			if (explode_colon(":", 0, ts->v, &f))
				continue;

			set_var(newproduct, f.key, TYPE_STR, my_strdup(f.val));

			if (!strsame(f.key, "SKUID") && *f.val)
				skuid_only = FALSE;
		}

		free_text(broken);
	}

	skuid = UPPERCASE(get_var_as_string(newproduct, "SKUID"));

	if (!*skuid) {
		;
	    /** do we need a default %HZH_MESSAGE here? **/
	} else if (skuid_only) {
		;
	    /** just load below, as per default **/
	} else {
		updated = HAM_products_update(newproduct, &result, FALSE);
		if (result) {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			     dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a \
			      problem writing to your products file: %s</p>\r\n\r\n\
			      </div>\r\n", result));
		} else if (Hazel_list_length(updated)) {
			char *enlisted;

			enlisted = HAM_HTML_enlist_values(updated);
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			     dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>The following \
			     fields were successfully updated:</p>\r\n\r\n%s\r\n\r\n\
			     </div>\r\n", enlisted));
			my_free(enlisted);
		} else {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			     dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>No fields \
			     changed; none updated.</p>\r\n\r\n</div>\r\n"));
		}
	}

	if (*skuid) {
		Var *single;

		single = new_var(NULL);

		set_var(single, skuid, TYPE_NULL);
		fill_products(single);
		current_product(get_product_root(skuid));

		nuke_var(single);
	}

	fn = HAM_get_system_pathname("templates/edit_product.html");
	HAM_print_template(fn);
	my_free(fn);

	HAM_log_action_results("update_product()", updated);

	if (updated)
		free_list(updated);

	nuke_var(newproduct);
}

/*
 * Get the PRODUCT_SKUID field from the current form and delete the product 
 * with that SKUID. Set a success or error message and reload the 
 * edit_product.html template. 
 */
void HAM_action_delete_product(void)
{
	Var   *newproduct = NULL;
	List  *updated = NULL;
	char  *result = NULL, *fn = NULL, *skuid = NULL;

	HAM_challenge_user("products:d", TRUE);

	newproduct = new_var(NULL);
	skuid = UPPERCASE(get_var_as_string(DICT_INPUT, "PRODUCT_SKUID"));
	set_var(newproduct, "SKUID", TYPE_STR, UPPERCASE(my_strdup(skuid)));

	if (!*skuid) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>You must \
			specify the SKUID of the product you wish to delete.\
			</p>\r\n\r\n</div>\r\n", result));
	} else if (!get_var_as_boolean(DICT_INPUT, "CONFIRM_DELETE_PRODUCT")) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>You must \
			confirm deletion by checking the confirmation checkbox.\
			</p>\r\n\r\n</div>\r\n", result));
	} else {
		updated = HAM_products_update(newproduct, &result, TRUE);
		if (result) {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>\
				There was a problem writing to your products \
				file: %s</p>\r\n\r\n</div>\r\n", result));
		} else if (Hazel_list_length(updated)) {
			char *enlisted;

			enlisted = HAM_HTML_enlist_values(updated);
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>The \
				following products were successfully \
				deleted:</p>\r\n\r\n%s\r\n\r\n</div>\r\n", enlisted));
			my_free(enlisted);
		} else {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			     dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>%s: \
			     product does not exist.</p>\r\n\r\n</div>\r\n", skuid));
		}
	}

	if (*skuid) {
		Var *single = NULL;

		single = new_var(NULL);

		set_var(single, skuid, TYPE_NULL);
		fill_products(single);
		current_product(get_product_root(skuid));

		nuke_var(single);
	}

	fn = HAM_get_system_pathname("templates/edit_product.html");
	HAM_print_template(fn);
	my_free(fn);

	HAM_log_action_results("delete_product()", updated);

	if (updated)
		free_list(updated);

	nuke_var(newproduct);
}

void HAM_action_read_products_file(void)
{
	char  *fn = NULL, *err = NULL;

	HAM_challenge_user("products:r", TRUE);

	err = HAM_products_read_products_file();
	if (err) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a problem reading your products file: %s</p>\r\n\r\n</div>\r\n", 
			err));
		my_free(err);
	}

	fn = HAM_get_system_pathname("templates/edit_products_file.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_write_products_file(void)
{
	char  *fn = NULL, *err = NULL;

	HAM_challenge_user("products:w", TRUE);

	err = HAM_products_write_products_file();
	if (err) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a problem writing your products file: %s</p>\r\n\r\n</div>\r\n", err));
		my_free(err);
	} else {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			my_strdup("<div class=\"okmsg\">\r\n\r\n<p>New products file written successfully</p>\r\n\r\n</div>\r\n"));
	}

	/* read in the new products file to display it on page reload */
	err = HAM_products_read_products_file();
	if (err) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a problem reading your new products file: %s</p>\r\n\r\n\
			</div>\r\n", err));
		my_free(err);
	}

	fn = HAM_get_system_pathname("templates/edit_products_file.html");
	HAM_print_template(fn);
	my_free(fn);
}

/*******************************************************************/
/***** Options *****************************************************/
/*******************************************************************/

void HAM_action_options_home(void)
{
	char  *fn = NULL;

	fn = get_options_file_pathname();
	if (!fn_exists(fn, "r")) {
		char *h3fn = NULL;

		h3fn = strsub(fn, ".txt", "");
		if (fn_exists(h3fn, "r")) {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>\
Your options file is named in the H3 style, without a .txt extension. \
In order to use the HAM to edit the file, you must rename it to options.txt \
and set OPTIONS_FILE:options.txt in hazel.config.</p>\r\n\r\n</div>\r\n"));
			my_free(h3fn);
		}
	}

	fn = HAM_get_system_pathname("templates/options_home.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_list_options(void)
{
	char  *fn = NULL;

	HAM_challenge_user("options:r", TRUE);

	fn = HAM_get_system_pathname("templates/list_options.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_list_option_groups(void)
{
	char  *fn = NULL;

	HAM_challenge_user("options:r", TRUE);

	fn = HAM_get_system_pathname("templates/list_option_groups.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_edit_option(void)
{
	char  *fn = NULL, *code = NULL, *group = NULL;

	HAM_challenge_user("options:r", TRUE);

	code = get_var_as_string(DICT_INPUT, "CODE");
	group = get_var_as_string(DICT_INPUT, "OPTGROUP");

	if (*code)
		set_var(DICT_HAZEL, "CODE", TYPE_STR, code);
	else
		unset_option_vals();
	
	if (*group)
		set_var(DICT_HAZEL, "OPTGROUP", TYPE_STR, group);

	fn = HAM_get_system_pathname("templates/edit_option.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_edit_option_group(void)
{
	char  *fn = NULL, *option = NULL;

	HAM_challenge_user("options:r", TRUE);

	fn = HAM_get_system_pathname("templates/edit_option_group.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_read_options_file(void)
{
	char  *fn = NULL, *err = NULL;

	HAM_challenge_user("options:r", TRUE);

	err = HAM_options_read_options_file();
	if (err) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a problem reading your options file: %s</p>\r\n\r\n</div>\r\n", err));
		my_free(err);
	}

	fn = HAM_get_system_pathname("templates/edit_options_file.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_write_options_file(void)
{
	char  *fn = NULL, *err = NULL;

	HAM_challenge_user("options:w", TRUE);

	err = HAM_options_write_options_file();
	if (err) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a problem writing your options file: %s</p>\r\n\r\n</div>\r\n", err));
		my_free(err);
	} else {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			my_strdup("<div class=\"okmsg\">\r\n\r\n<p>New options file written successfully</p>\r\n\r\n</div>\r\n"));
	}

	/* read in the new options file to display it on page reload */
	err = HAM_options_read_options_file();
	if (err) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a problem reading your new options file: %s</p>\r\n\r\n\
			</div>\r\n", err));
		my_free(err);
	}

	fn = HAM_get_system_pathname("templates/edit_options_file.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_update_option(void)
{
	Var    *newoption = NULL, *v = NULL;
	bool_t  option_only = TRUE;
	List   *updated = NULL;
	char   *code = NULL, *varname = NULL, *result = NULL;
	char   *output = NULL, *fn = NULL, *optgroup = NULL;
	Stream *html = NULL;

	HAM_challenge_user("options:w", TRUE);

	html = new_stream(MY_MAX_STRING);

	newoption = new_var(NULL);
	for (v = DICT_INPUT->next; v; v = v->next) {
		varname = var_name(v);
		if (!stribeg(varname, "OPTION_"))
			continue;

		varname += 7;
		set_var(newoption, varname, TYPE_STR, 
			my_strdup(var_as_string(v)));

		if (!strsame(varname, "CODE") && var_as_boolean(v))
			option_only = FALSE;
	}

	code = UPPERCASE(get_var_as_string(newoption, "CODE"));

	if (!*code) {
		nuke_var(newoption);
		unset_option_vals();
	} else if (option_only) {
		set_var(DICT_HAZEL, "CODE", TYPE_STR, code);
		get_option_group(code);
	} else {
		updated = HAM_options_update(newoption, &result, FALSE);
		if (result) {
			stream_printf(html, "<div class=\"errmsg\">\r\n\r\n<p>\
				There was a problem writing to your options \
				file: %s</p>\r\n\r\n</div>\r\n", result);
			my_free(result);
		} else if (Hazel_list_length(updated)) {
			char *enlisted;

			enlisted = HAM_HTML_enlist_values(updated);
			stream_printf(html, "<div class=\"okmsg\">\r\n\r\n<p>The \
				following fields were successfully updated:\
				</p>\r\n\r\n%s\r\n\r\n</div>\r\n", enlisted);
			my_free(enlisted);
		} else {
			stream_printf(html, "<div class=\"okmsg\">\r\n\r\n<p>No \
				fields changed; none updated.</p>\r\n\r\n</div>\
				\r\n");
		}

		output = empty_stream(html);

		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, output);
		set_var(DICT_HAZEL, "CODE", TYPE_STR, my_strdup(code));

		get_option_group(code);

		HAM_log_action_results("update_option()", updated);

		if (updated)
			free_list(updated);
		nuke_var(newoption);
	}

	fn = HAM_get_system_pathname("templates/edit_option.html");
	HAM_print_template(fn);
	my_free(fn);
}

/*
 * Get the OPTION_OLDCODE field from the form and delete the option
 * with that name. Set a success or error message and then reload the 
 * edit_option.html template. 
 */
void HAM_action_delete_option(void)
{
	Var   *newoption = NULL;
	List  *updated = NULL;
	char  *result = NULL, *fn = NULL, *optionname = NULL;

	HAM_challenge_user("options:d", TRUE);

	newoption = new_var(NULL);
	optionname = UPPERCASE(get_var_as_string(DICT_INPUT, "OPTION_OLDCODE"));
	set_var(newoption, "OLDCODE", TYPE_STR, optionname);

	if (!*optionname) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>You \
			must first load up an option that you want to \
			delete.</p>\r\n\r\n</div>\r\n", result));
	} else if (!get_var_as_boolean(DICT_INPUT, "CONFIRM_DELETE_OPTION")) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>You must \
			confirm deletion by checking the confirmation checkbox.\
			</p>\r\n\r\n</div>\r\n", result));
	} else {
		updated = HAM_options_update(newoption, &result, TRUE);
		if (result) {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>\
				There was a problem writing to your options \
				file: %s</p>\r\n\r\n</div>\r\n", result));
		} else if (Hazel_list_length(updated)) {
			char *enlisted;

			enlisted = HAM_HTML_enlist_values(updated);
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>The \
				following options were successfully updated:\
				</p>\r\n\r\n%s\r\n\r\n</div>\r\n", enlisted));
			my_free(enlisted);
		} else {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>%s: \
				option does not exist.</p>\r\n\r\n</div>\r\n", 
				optionname));
		}
	}

	fn = HAM_get_system_pathname("templates/edit_option.html");
	HAM_print_template(fn);
	my_free(fn);

	HAM_log_action_results("delete_option()", updated);

	if (updated)
		free_list(updated);

	nuke_var(newoption);
}

/*
* Update option group in options file.
*/
void HAM_action_update_option_group(void)
{
	Var    *newoptgroup = NULL;
	List   *updated = NULL;
	char   *fn = NULL, *result = NULL, *output = NULL;
	Stream *html = NULL;

	HAM_challenge_user("option:w", TRUE);

	html = new_stream(MY_MAX_STRING);

	newoptgroup = new_var(NULL);
	set_var(newoptgroup, "GROUP", TYPE_STR, 
		UPPERCASE(get_var_as_string(DICT_INPUT, "OPTGROUP_GROUP")));
	set_var(newoptgroup, "OLDGROUP", TYPE_STR, 
		UPPERCASE(get_var_as_string(DICT_INPUT, "OPTGROUP_OLDGROUP")));

	updated = HAM_options_update_option_group(newoptgroup, &result, FALSE);

	if (result) {
		stream_printf(html, "<div class=\"errmsg\">\r\n\r\n<p>There was \
			a problem writing your options: %s</p>\r\n\r\n</div>\r\n", 
			result); 
		my_free(result);
	} else if (Hazel_list_length(updated)) {
		char *enlisted;

		enlisted = HAM_HTML_enlist_values(updated);
		stream_printf(html, "<div class=\"okmsg\">\r\n\r\n<p>The \
			following fields were successfully updated:</p>\r\n\r\n\
			%s\r\n\r\n</div>\r\n", enlisted);
		my_free(enlisted);
	} else {
		stream_printf(html, "<div class=\"okmsg\">\r\n\r\n<p>No fields \
			changed; none updated.</p>\r\n\r\n</div>\r\n");
	}

	output = empty_stream(html);
	set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, output);

	HAM_log_action_results("update_option_group()", updated);

	if (updated)
		free_list(updated);

	nuke_var(newoptgroup);

	fn = HAM_get_system_pathname("templates/list_options.html");
	HAM_print_template(fn);
	my_free(fn);
}

/*
 * Get the OPTGROUP_OLDNAME field from the form and delete the option 
 * with that name. Set a success or error message and then reload the 
 * edit_option_group.html template. 
 */
void HAM_action_delete_option_group(void)
{
	Var  *newoptiongroup = NULL;
	List *updated = NULL;
	char *result = NULL, *fn = NULL, *optiongroupname = NULL;

	HAM_challenge_user("options:d", TRUE);

	newoptiongroup = new_var(NULL);
	optiongroupname = UPPERCASE(get_var_as_string(DICT_INPUT, "OPTGROUP_OLDGROUP"));
	set_var(newoptiongroup, "OLDGROUP", TYPE_STR, optiongroupname);

	if (!*optiongroupname) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>You must \
			first load an option group to delete.</p>\r\n\r\n</div>\r\n",
			result));
	} else if (!get_var_as_boolean(DICT_INPUT, 
		"CONFIRM_DELETE_OPTION_GROUP")) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>You must \
			confirm deletion by checking the confirmation \
			checkbox.</p>\r\n\r\n</div>\r\n", result));
	} else {
		updated = HAM_options_update_option_group(newoptiongroup, 
			&result, TRUE);
		if (result) {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>\
				There was a problem writing your options: %s\
				</p>\r\n\r\n</div>\r\n", result));
		} else if (Hazel_list_length(updated)) {
			char *enlisted;

			enlisted = HAM_HTML_enlist_values(updated);
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>The \
				following options were successfully updated:\
				</p>\r\n\r\n%s\r\n\r\n</div>\r\n", enlisted));
			my_free(enlisted);
		} else {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>\
				option group %s does not exist.</p>\r\n\r\n\
				</div>\r\n", optiongroupname));
		}
	}

	fn = HAM_get_system_pathname("templates/list_options.html");
	HAM_print_template(fn);
	my_free(fn);

	HAM_log_action_results("delete_option_group()", updated);

	if (updated)
		free_list(updated);

	my_free(optiongroupname);
	nuke_var(newoptiongroup);
}

void HAM_action_edit_config(void)
{
	char  *fn = NULL;

	HAM_challenge_user("config:r", TRUE);

	fn = HAM_get_system_pathname("templates/edit_config.html");
	HAM_print_template(fn);
	my_free(fn);
}

/* 
 * Take any CONFIG_* fields passed and write them to hazel.config.
 * If hazel.config does not exist, HAM_update_config will write a
 * default one.
 */
void HAM_action_update_config(void)
{
	Var    *newconfig = NULL, *v = NULL;
	List   *updated = NULL;
	char   *varname = NULL;
	char   *result = NULL, *output = NULL, *freetext = NULL;
	Stream *html = NULL;
	char   *fn = NULL;

	HAM_challenge_user("config:w", TRUE);

	html = new_stream(MY_MAX_STRING);

	newconfig = new_var(NULL);

	for (v = DICT_INPUT->next; v; v = v->next) {
		varname = var_name(v);
		if (!stribeg(varname, "CONFIG_"))
			continue;

		varname += 7;
		if (strbeg(varname, "_"))
			continue;

		set_var(newconfig, varname, TYPE_STR, 
			my_strdup(var_as_string(v)));
		/*list_append(updated, create_value(TYPE_STR, 
			my_strdup(varname)));*/
	}

	freetext = get_var_as_string(DICT_INPUT, "CONFIG__TEXTAREA");
	if (*freetext) {
		Text *unbroken, *broken;
		TextString *ts;
		ColonBlow f;

		unbroken = new_text(my_strdup(freetext));
		broken = break_text(unbroken);
		free_text(unbroken);

		for (ts = broken->first; ts; ts = ts->next) {
			if (explode_colon(":", 0, ts->v, &f))
				continue;

			set_var(newconfig, f.key, TYPE_STR, my_strdup(f.val));
		}

		free_text(broken);
	}

	updated = HAM_update_config(newconfig, &result);
	if (result) {
		stream_printf(html, "<div class=\"errmsg\">\r\n\r\n<p>There was \
			a problem writing to your hazel.config file: %s</p>\
			\r\n\r\n</div>\r\n", result);
		my_free(result);
	} else if (Hazel_list_length(updated)) {
		char *enlisted;

		enlisted = HAM_HTML_enlist_values(updated);
		stream_printf(html, "<div class=\"okmsg\">\r\n\r\n<p>The \
			following fields were successfully updated:</p>\
			\r\n\r\n%s\r\n\r\n</div>\r\n", enlisted);
		my_free(enlisted);
	} else {
		stream_printf(html, "<div class=\"okmsg\">\r\n\r\n<p>No fields \
			changed; none updated.</p>\r\n\r\n</div>\r\n");
	}

	output = empty_stream(html);
	set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, output);

	HAM_log_action_results("update_config()", updated);

	if (updated)
		free_list(updated);

	nuke_var(newconfig);

	fn = HAM_get_system_pathname("templates/edit_config.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_edit_security(void)
{
	char  *fn = NULL;

	fn = HAM_get_system_pathname("templates/edit_security.html");
	if (!fn_exists(fn, "r"))
		HAM_die("The security edit template does not exist. \
			Have you finished installing the HAM?");

	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_update_password(void)
{
	char  *admin_name = NULL, *admin_email = NULL;
	char  *admin_name_c = NULL, *admin_email_c = NULL;
	char  *username = NULL;
	char  *result = NULL, *error = NULL;
	char  *fn = NULL;
	HAM_Passwd_Entry *entry = NULL;

	/* Set this as the default template to be displayed, in case of
	 * error.  Reset it below to "message" if we succeed. */
	fn = HAM_get_system_pathname("templates/edit_security.html");

	admin_name = get_var_as_string(DICT_INPUT, "CHECK_ADMIN_NAME");
	admin_email = get_var_as_string(DICT_INPUT, "CHECK_ADMIN_EMAIL");
	admin_name_c = get_var_as_string(DICT_CONFIG, "HAM_ADMIN_NAME");
	admin_email_c = get_var_as_string(DICT_CONFIG, "HAM_ADMIN_EMAIL");
	username = get_var_as_string(DICT_INPUT, "ITEM");

	if (*admin_name_c && !strisame(admin_name, admin_name_c)) {
		error = my_strdup("The HAM_ADMIN_NAME entered does not match \
			that in your hazel.config file.");
	} else if (*admin_email_c && !strisame(admin_email, admin_email_c)) {
		error = my_strdup("The HAM_ADMIN_EMAIL entered does not match \
			that in your hazel.config file.");
	} else if (!*username) {
		error = my_strdup("No username entered. It should be passed \
			as an \"item\" form field.");
	} else if (!(entry = HAM_get_passwd_entry(username))) {
		error = dupsprintf("No such user \"%s.\"", username);
	} else {
		char *passclear, *email_fn;

		passclear = HAM_random_password(5);
		entry->password = HAM_password_hash(passclear);

		result = HAM_update_passwd_entry(entry);
		if (result) {
			error = my_strdup(result);
			my_free(result);
		} else {
			Var *headers;
			Text *body = NULL;
			char *subj_field = NULL;
			char *to_field = NULL;
			char *reply_to = NULL;

			set_var(DICT_HAZEL, "CHANGED_USERNAME", TYPE_STR, 
				my_strdup(username));
			set_var(DICT_HAZEL, "CHANGED_PASSWORD", TYPE_STR, 
				my_strdup(passclear));

			headers = new_var("Mail-Headers");

			subj_field = "New %HZM_STORE_NAME HAM Password";
			subj_field = hzmlsub(subj_field);

			to_field = get_var_as_string(DICT_CONFIG, 
				"HAM_ADMIN_EMAIL");
			if (!*to_field)
				to_field = get_var_as_string(DICT_CONFIG, 
					"STORE_EMAIL");

			if (*to_field) {
				reply_to = to_field;

				set_var(headers, "To", TYPE_STR, 
					my_strdup(to_field));
				set_var(headers, "Subject", TYPE_STR, 
					my_strdup(subj_field));
				set_var(headers, "From", TYPE_STR, 
					my_strdup(reply_to));
				set_var(headers, "Reply-To", TYPE_STR, 
					my_strdup(reply_to));
				set_var(headers, "Return-Path", TYPE_STR, 
					my_strdup(reply_to));

				email_fn = HAM_get_system_pathname("templates/email_password.txt");
				body = render_HZML_Invoice(email_fn);
				my_free(email_fn);

				process_email_template(body, headers, TRUE);

				/** This prevents Hazel from sending headers during her **/
				/** my_send_mail process. **/
				xprintf(NULL);
			}

			my_free(subj_field);

			if (!*to_field) {
				error = my_strdup("Your hazel.config does not contain \
				     a HAM_ADMIN_EMAIL value. Set it to a valid email \
				     address (eg. download it via ftp, edit, and \
				     upload), then try again.");
			} else if (!body || my_send_mail(headers, body)) {
				error = dupsprintf("Failed to send new password to %s. \
				     However, the password <em>was</em> changed. \
				     The HAM administrator should make sure his \
				     HAM_ADMIN_EMAIL and MAIL_PATH (or MAIL_HOST for \
				     Windows servers) fields are correct in \
				     hazel.config, and try changing the password again.",
				     to_field);
			} else {
				set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
					dupsprintf("Sent a new password for user \
					<code>%s</code> to <code>%s</code>. \
					It should arrive shortly.", username, to_field));
				my_free(fn);
				fn = HAM_get_system_pathname("templates/message.html");
			}

			if (body)
				free_text(body);
		}

		free_HAM_Passwd_Entry(entry);
		my_free(passclear);
	}

	if (error) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
		     dupsprintf("<div class=\"errmsg\">%s</div>", error));
		my_free(error);
	}

	HAM_print_template(fn);
	my_free(fn);
}


void HAM_action_help_config(void)
{
	char  *field = NULL, *fn = NULL;
	Var   *help = NULL;

	HAM_challenge_user("config:r", TRUE);

	field = get_var_as_string(DICT_INPUT, "ITEM");
	help = HAM_load_config_field_help(field);

	if (help) {
		set_var(DICT_HAZEL, "HAM_CONFIG_FIELD_FIELD", TYPE_STR, 
			my_strdup(get_var_as_string(help, "FIELD")));
		set_var(DICT_HAZEL, "HAM_CONFIG_FIELD_DESC", TYPE_STR, 
			my_strdup(get_var_as_string(help, "DESC")));
		set_var(DICT_HAZEL, "HAM_CONFIG_FIELD_MAXLEN", TYPE_INT, 
			get_var_as_integer(help, "MAXLEN", -1));
		set_var(DICT_HAZEL, "HAM_CONFIG_FIELD_MINLEN", TYPE_INT, 
			get_var_as_integer(help, "MINLEN", -1));
		set_var(DICT_HAZEL, "HAM_CONFIG_FIELD_MULT", TYPE_STR, 
			my_strdup(get_var_as_string(help, "MULT")));
		set_var(DICT_HAZEL, "HAM_CONFIG_FIELD_TYPE", TYPE_STR, 
			my_strdup(get_var_as_string(help, "TYPE")));
		set_var(DICT_HAZEL, "HAM_CONFIG_FIELD_VALUES", TYPE_STR, 
			my_strdup(get_var_as_string(help, "VALUES")));
		set_var(DICT_HAZEL, "HAM_CONFIG_FIELD_VERSION3", TYPE_STR, 
			my_strdup(get_var_as_string(help, "VERSION3")));
		set_var(DICT_HAZEL, "HAM_CONFIG_FIELD_VERSION4", TYPE_STR, 
			my_strdup(get_var_as_string(help, "VERSION4")));

		nuke_var(help);
	} else {
		set_var(DICT_HAZEL, "FIELD", TYPE_STR, 
			UPPERCASE(my_strdup(field)));
		set_var(DICT_HAZEL, "DESC", TYPE_STR, 
			dupsprintf("No help is available for that field."));
		set_var(DICT_HAZEL, "MAXLEN", TYPE_NULL);
		set_var(DICT_HAZEL, "MINLEN", TYPE_NULL);
		set_var(DICT_HAZEL, "MULT", TYPE_NULL);
		set_var(DICT_HAZEL, "TYPE", TYPE_NULL);
		set_var(DICT_HAZEL, "VALUES", TYPE_NULL);
	}

	fn = HAM_get_system_pathname("templates/help_config.html");
	HAM_print_template(fn);
	my_free(fn);
}

/*
 * Return a List of all available themes.
 */
List *HAM_find_all_themes(char **result)
{
	char   *themedir = NULL;
	Text   *text_results = NULL;
	List   *results = NULL;

	themedir = dupsprintf("%s/themes", 
		get_var_as_string(DICT_CONFIG, "CAT_DIR"));
	text_results = fn_ls(themedir);

	if (text_results) {
		TextString *ts;

		results = new_list(1);

		for (ts = text_results->first; ts; ts = ts->next)
			if (!strbeg(ts->v, "."))
				list_append(results, 
					create_value(TYPE_STR, 
					my_strdup(ts->v)));

		free_text(text_results);
	} else {
		*result = dupsprintf("failed to open %s", themedir);
	}

	my_free(themedir);

	return results;
}

void HAM_action_select_theme(void)
{
	char   *result = NULL;
	List   *available = NULL;
	char   *fn = NULL;

	available = HAM_find_all_themes(&result);

	if (result) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>No themes were \
			found.</p>\r\n\r\n</div>\r\n"));
		my_free(result);
	} else if (Hazel_list_length(available)) {
		char *serialized;

		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>To make a \
			theme active, simply click its name below. Any \
			product changes made afterwards will be made to \
			that theme only.</p>\r\n\r\n</div>\r\n"));

		serialized = list_serialize(available, ';');
		set_var(DICT_HAZEL, "HAM_AVAILABLE_THEMES", TYPE_STR, 
			my_strdup(serialized));
		my_free(serialized);
	} else {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			my_strdup("<div class=\"okmsg\">\r\n\r\n<p>No themes were \
			found.</p>\r\n\r\n</div>\r\n"));
	}

	fn = HAM_get_system_pathname("templates/select_theme.html");
	HAM_print_template(fn);
	my_free(fn);

	if (available)
		free_list(available);
}

/*******************************************************************/
/***** Orders ******************************************************/
/*******************************************************************/

void HAM_action_orders_home(void)
{
	char  *fn = NULL;

	fn = HAM_get_system_pathname("templates/orders_home.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_list_orders(void)
{
	char  *fn = NULL;

	HAM_challenge_user("orders:r", TRUE);

	HAM_fill_orders(NULL);

	fn = HAM_get_system_pathname("templates/list_orders.html");
	HAM_print_template(fn);
	my_free(fn);

	HAM_log_action("list_orders()");
}

void HAM_action_delete_order(void)
{
	char  *oid = NULL, *err = NULL, *fn = NULL;

	HAM_challenge_user("orders:w", TRUE);

	oid = get_var_as_string(DICT_INPUT, "ITEM");
	if (!*oid)
		err = ("Missing order-id to be deleted.");
	else if ((err = HAM_trash_order(oid)))
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
		     dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>Error deleting \
		     order %s: %s</p>\r\n\r\n</div>\r\n", oid, err));
	else
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
		     dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>Order %s \
		     successfully deleted.</p>\r\n\r\n</div>\r\n", oid));

	HAM_fill_orders(NULL);

	fn = HAM_get_system_pathname("templates/list_orders.html");
	HAM_print_template(fn);
	my_free(fn);

	HAM_log_action("delete_order(%s)", oid);
}

void HAM_action_restore_order(void)
{
	char  *oid = NULL, *err = NULL, *fn = NULL;

	HAM_challenge_user("orders:w", TRUE);

	oid = get_var_as_string(DICT_INPUT, "ITEM");
	if (!*oid)
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			my_strdup("<div class=\"errmsg\">\r\n\r\n<p>Missing \
			order-id to be restored.</p>\r\n\r\n</div>"));
	else if ((err = HAM_restore_order(oid)))
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>Error \
			restoring order %s: %s</p>\r\n\r\n</div>\r\n", oid, err));
	else
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>Order %s \
			successfully restored.</p>\r\n\r\n</div>\r\n", oid));

	HAM_fill_orders(NULL);

	fn = HAM_get_system_pathname("templates/list_orders.html");
	HAM_print_template(fn);
	my_free(fn);

	HAM_log_action("restore_order(%s)", oid);
}

void HAM_action_purge_orders(void)
{
	char  *err = NULL, *fn = NULL;

	HAM_challenge_user("orders:w", TRUE);

	if ((err = HAM_purge_deleted_orders()))
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>Error \
			purging orders: %s</p>\r\n\r\n</div>\r\n", err));
	else
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>Trashed \
			orders successfully purged.</p>\r\n\r\n</div>\r\n"));

	HAM_fill_orders(NULL);

	fn = HAM_get_system_pathname("templates/list_orders.html");
	HAM_print_template(fn);
	my_free(fn);

	HAM_log_action("purge_orders()");
}

void HAM_action_detail_order(void)
{
	char  *oid = NULL, *fn = NULL;
	Var   *order = NULL;

	HAM_challenge_user("orders:r", TRUE);

	oid = get_var_as_string(DICT_INPUT, "ITEM");
	if (!*oid)
		HAM_die("Missing order-id to be detailed.");

	HAM_fill_orders(oid);

	order = get_var_as_var(DICT_ORDERS, oid);
	if (!order)
		HAM_die("The order with the order-id indicated does not exist.");

	DICT_CURRENT_ORDER = order;

	fn = HAM_get_system_pathname("templates/detail_order.html");
	HAM_print_template(fn);
	my_free(fn);

	HAM_log_action("detail_order(%s)", oid);

	DICT_CURRENT_ORDER = NULL;
}

void HAM_action_export_orders(void)
{
	char  *ok = NULL, *errmsg = NULL;
	char  *fn = NULL;

	HAM_challenge_user("orders:r", TRUE);

	ok = get_var_as_string(DICT_INPUT, "CONFIRM_EXPORT_ORDERS");
	if (!*ok) {
		fn = HAM_get_system_pathname("templates/export_orders.html");
		HAM_print_template(fn);
		my_free(fn);
	} else {
		char  *rfn = NULL, *ffn = NULL;

		if (strisame(ok, "Comma"))
			ok = "csv";
		else if (strisame(ok, "Tab"))
			ok = "tab";
		else if (strisame(ok, "Custom"))
			ok = "txt";
		else
			ok = get_var_as_string(DICT_CONFIG, 
				"HAM_EXPORT_FORMAT");

		rfn = dupsprintf("export/%s%s", "orders.", ok);
		ffn = HAM_get_system_pathname(rfn);
		my_free(rfn);

		errmsg = HAM_orders_export(ffn, ok);

		if (errmsg) {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>\
				Error exporting orders file: %s</p>\r\n\r\n\
				</div>\r\n", errmsg));
			fn = HAM_get_system_pathname("templates/export_orders.html");
			HAM_print_template(fn);
			my_free(fn);
		} else {
			char *suggestedfilename = NULL;

			suggestedfilename = dupsprintf("orders.%s", ok);
			deliver_file(ffn, suggestedfilename);
			my_free(suggestedfilename);
		}

		my_free(ffn);
	}

	HAM_log_action("export_orders()");
}

void HAM_action_list_users(void)
{
	char  *fn = NULL;

	HAM_challenge_user("users:r", TRUE);

	fn = HAM_get_system_pathname("templates/list_users.html");
	HAM_print_template(fn);
	my_free(fn);
}


void HAM_action_purge_users(void)
{
	char  *fn = NULL, *err = NULL;

	HAM_challenge_user("users:w", TRUE);

	err = HAM_purge_deleted_passwd_entries();
	if (err) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>Failed to \
			purge deleted users: %s</p></div>\r\n\r\n", err));
		my_free(err);
	} else {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			my_strdup("<div class=\"okmsg\">\r\n\r\n<p>Deleted \
			users purged from password file.</p></div>\r\n\r\n"));
	}

	fn = HAM_get_system_pathname("templates/list_users.html");
	HAM_print_template(fn);
	my_free(fn);
}


void HAM_action_delete_user(void)
{
	char  *err = NULL, *username = NULL, *confirm = NULL;
	char  *fn = NULL;
	int    uid = 0;
	HAM_Passwd_Entry *entry = NULL;

	HAM_challenge_user("users:w", TRUE);

	username = get_var_as_string(DICT_ARGS, "USERNAME");
	confirm = get_var_as_string(DICT_ARGS, "CONFIRM_DELETE_USER");

	if (!*username) {
		err = my_strdup("No username entered.");
	} else if (!*confirm) {
		err = my_strdup("You must confirm the user deletion.");
	} else if (!(entry = HAM_get_passwd_entry(username))) {
		err = dupsprintf("No such user: %s", username);
	} else if (entry->password && strbeg(entry->password, 
		HAM_USER_DELETED_PREFIX)) {
		err = dupsprintf("User %s is already deleted.", username);
	} else {
		char *replacestring;

		uid = entry->userid;

		if (entry->password) {
			replacestring = dupsprintf("%s%s", 
				HAM_USER_DELETED_PREFIX, entry->password);
			my_free(entry->password);
		} else {
			replacestring = dupsprintf("%sx", 
				HAM_USER_DELETED_PREFIX);
		}
		entry->password = replacestring;	

		err = HAM_update_passwd_entry(entry);
	}

	if (entry)
		free_HAM_Passwd_Entry(entry);

	if (err) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>Failed to \
			delete user: %s</p></div>\r\n\r\n", err));
		my_free(err);
	} else {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>User %s \
			deleted.</p></div>\r\n\r\n", username));
	}

	fn = HAM_get_system_pathname("templates/list_users.html");
	HAM_print_template(fn);
	my_free(fn);

	HAM_log_action("delete_user(\"%s\")", username);
}

void HAM_action_restore_user(void)
{
	char  *err = NULL, *username = NULL, *confirm = NULL;
	char  *fn = NULL;
	HAM_Passwd_Entry *entry = NULL;

	HAM_challenge_user("users:w", TRUE);

	username = get_var_as_string(DICT_ARGS, "USERNAME");
	confirm = get_var_as_string(DICT_ARGS, "CONFIRM_DELETE_USER");

	if (!*username)
		err = my_strdup("No username entered.");
	else if (!(entry = HAM_get_passwd_entry(username)))
		err = dupsprintf("No such user: %s", username);
	else {
		if (!entry->password || !strbeg(entry->password, 
		    HAM_USER_DELETED_PREFIX)) {
			err = dupsprintf("%s doesn't appear to have been \
				deleted.", username);
		} else {
			char *replacestring;

			replacestring = entry->password;
			replacestring += strlen(HAM_USER_DELETED_PREFIX);
			replacestring = my_strdup(replacestring);
			my_free(entry->password);

			entry->password = replacestring;

			replacestring = dupsprintf("%s%s", 
				HAM_USER_DELETED_PREFIX, entry->password);
			err = HAM_update_passwd_entry(entry);
		}

		free_HAM_Passwd_Entry(entry);
	}

	if (err) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			  dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>Failed to \
			  restore user: %s</p></div>\r\n\r\n", err));
		my_free(err);
	} else {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>User %s \
			restored.</p></div>\r\n\r\n", username));
	}

	fn = HAM_get_system_pathname("templates/list_users.html");
	HAM_print_template(fn);
	my_free(fn);

	HAM_log_action("delete_user(\"%s\")", username);
}

void HAM_action_add_user(void)
{
	char  *err = NULL, *username = NULL, *newpass = NULL;
	char  *fn = NULL;

	HAM_challenge_user("users:a", TRUE);

	username = get_var_as_string(DICT_INPUT, "ITEM");
	err = HAM_username_malformed(username);
	if (err) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>Username is \
			malformed: </p></div>\r\n\r\n", err));
		my_free(err);
	} else {
		newpass = HAM_random_password(5);
		err = HAM_user_add(username, newpass, FALSE);

		if (err) {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
				dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>\
				Failed to create new user: %s</p></div>\r\n\r\n", 
				err));
			my_free(err);
		} else {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>\
				Created user `%s' with password `%s'.</p>\
				</div>\r\n\r\n", username, newpass));
		}

		my_free(newpass);
	}

	fn = HAM_get_system_pathname("templates/list_users.html");
	HAM_print_template(fn);
	my_free(fn);

	HAM_log_action("add_user(\"%s\")", username);
}

void HAM_action_chpass_user(void)
{
	char  *err = NULL, *fn = NULL;
	char  *username = NULL;
	char  *newpass = NULL, *newpass2 = NULL;
	HAM_Passwd_Entry *entry = NULL;

	HAM_challenge_user("users:w", TRUE);

	username = get_var_as_string(DICT_ARGS, "USERNAME");
	newpass = get_var_as_string(DICT_ARGS, "NEWPASS");
	newpass2 = get_var_as_string(DICT_ARGS, "NEWPASS2");

	if (!*username) {
		err = my_strdup("No username entered.");
	} else if (!*newpass) {
		err = my_strdup("No password entered.");
	} else if (!*newpass2) {
		err = my_strdup("No confirmation of new password entered.");
	} else if (!strsame(newpass, newpass2)) {
		err = my_strdup("New password and confirmation do not match.");
	} else if (!(entry = HAM_get_passwd_entry(username))) {
		err = dupsprintf("No such user: %s", username);
	} else {
	        /** FIXME: leaking hashed password here?? **/
		entry->password = HAM_password_hash(newpass);
		err = HAM_update_passwd_entry(entry);
		free_HAM_Passwd_Entry(entry);
	}

	if (err) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>Failed to \
			change password: %s</p></div>\r\n\r\n", err));
		my_free(err);
	} else {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>Password \
			changed.</p></div>\r\n\r\n", username, newpass));
	}

	fn = HAM_get_system_pathname("templates/list_users.html");
	HAM_print_template(fn);
	my_free(fn);

	HAM_log_action("chpass_user(\"%s\", \"%s\")", username, newpass);
}

/*******************************************************************/
/***** Template Actions  *******************************************/
/*******************************************************************/

void HAM_action_list_templates(void)
{
	char  *fn = NULL;

	HAM_challenge_user("templates:r", TRUE);

	fn = HAM_get_system_pathname("templates/list_templates.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_read_template(void)
{
	char  *template = NULL, *fn = NULL, *err = NULL;

	HAM_challenge_user("templates:r", TRUE);

	template = get_var_as_string(DICT_INPUT, "TEMPLATE");
	err = HAM_templates_read_template_file(template);
	if (err) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There \
			was a problem reading template file: %s</p>\r\n\r\n\
			</div>\r\n", err));
		my_free(err);
	}

	fn = HAM_get_system_pathname("templates/edit_template.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_write_template(void)
{
	char  *template = NULL, *fn = NULL, *err = NULL;

	HAM_challenge_user("templates:w", TRUE);

	template = get_var_as_string(DICT_SHOPPER, "TEMPLATE");
	err = HAM_templates_write_template_file(template);
	if (err) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>\
			There was a problem writing %s: %s</p>\r\n\r\n\
			</div>\r\n", template, err));
		my_free(err);
	} else {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>\
			%s template written successfully</p>\r\n\r\n\
			</div>\r\n", template));
	}

	err = HAM_templates_read_template_file(template);
	if (err) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>\
			There was a problem reading the new\
			template file %s: %s</p>\r\n\r\n</div>\r\n", 
			template, err));
		my_free(err);
	}

	fn = HAM_get_system_pathname("templates/edit_template.html");
	HAM_print_template(fn);
	my_free(fn);
}

/*******************************************************************/
/***** Rules *******************************************************/
/*******************************************************************/

void HAM_action_rules_home(void)
{
	char  *fn = NULL;

	fn = HAM_get_system_pathname("templates/rules_home.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_list_rules_files(void)
{
	char  *fn = NULL, *basedir = NULL, *src = NULL;

	HAM_challenge_user("rules:r", TRUE);

	basedir = get_var_as_string(DICT_INPUT, "BASEDIR");
	src = get_var_as_string(DICT_INPUT, "SRC");

	if (*basedir)
		set_var(DICT_HAZEL, "BASEDIR", TYPE_STR, basedir);
	if (*src)
		set_var(DICT_HAZEL, "SRC", TYPE_STR, src);

	fn = HAM_get_system_pathname("templates/list_rules_files.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_read_rules_file(void)
{
	char  *subdir = NULL, *file = NULL;
	char  *fn = NULL, *err = NULL;

	HAM_challenge_user("rules:r", TRUE);

	subdir = get_var_as_string(DICT_INPUT, "SUBDIR");
	file = get_var_as_string(DICT_INPUT, "FILE");

	err = HAM_rules_read_rules_file(subdir, file);
	if (err) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>\
			There was a problem reading rules file: %s\
			</p>\r\n\r\n</div>\r\n", err));
		my_free(err);
	}

	fn = HAM_get_system_pathname("templates/edit_rules_file.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_write_rules_file(void)
{
	char  *subdir = NULL, *file = NULL;
	char  *fn = NULL, *err = NULL;

	HAM_challenge_user("rules:w", TRUE);

	subdir = get_var_as_string(DICT_SHOPPER, "SUBDIR");
	file = get_var_as_string(DICT_SHOPPER, "RULES_FILE");

	err = HAM_rules_write_rules_file(subdir, file);
	if (err) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>\
			There was a problem writing %s: %s</p>\r\n\r\n\
			</div>\r\n", file, err));
		my_free(err);
	} else {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>\
			%s written successfully</p>\r\n\r\n\
			</div>\r\n", file));
	}

	err = HAM_rules_read_rules_file(subdir, file);
	if (err) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>\
			There was a problem reading the new\
			rules file %s: %s</p>\r\n\r\n</div>\r\n", 
			file, err));
		my_free(err);
	}

	fn = HAM_get_system_pathname("templates/edit_rules_file.html");
	HAM_print_template(fn);
	my_free(fn);
}

/*
 * write the text from passed in textarea into the passed in
 * file name. Convert \r\n line endings to just \n.
 * 
 * Return 0 for success.
 * Return 1 for failed to open file.
 */
int write_file_from_textarea(const char *fn, char *textarea)
{
	FILE *fp = NULL;

	if (!(fp = fopen(fn, "w")))
		return 1;

#ifdef WIN32
	fputs(textarea, fp);
#else
	/* html textareas use \r\n as a line ending, 
	   need to convert \r\n to just \n */
	textarea = strtok(textarea, "\r");
	while (textarea != NULL) {
		fputs(textarea, fp);
		textarea = strtok(NULL, "\r");
	}
#endif

	fclose(fp);

	return 0;
}

/*******************************************************************/
/***** Updates *****************************************************/
/*******************************************************************/

void HAM_action_updates_home(void)
{
	char  *fn = NULL;

	fn = HAM_get_system_pathname("templates/updates_home.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_update_HAM_base_files(void)
{
	List  *results = NULL;
	char  *fn = NULL, *enlisted = NULL;

	fn = dupsprintf("%s/HAM", get_var_as_string(DICT_CONFIG, "CAT_DIR"));
	results = HAM_update_HAM(fn, get_var_as_boolean(DICT_INPUT, "OVERWRITE"));
	my_free(fn);

	enlisted = HAM_HTML_enlist_values(results);
	set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
		dupsprintf("<p>Here are the results of the attempt to update the \
		base HAM files:</p><tt>\r\n\r\n%s\r\n\r\n</tt>\r\n\r\n", enlisted));
	my_free(enlisted);

	free_list(results);

	fn = HAM_get_system_pathname("templates/update_HAM.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_update_cgi(const char *cgi, unsigned int version)
{
	List   *results = NULL;
	char   *fn = NULL, *enlisted = NULL;
	bool_t  overwrite = FALSE;

	overwrite = get_var_as_boolean(DICT_INPUT, "OVERWRITE");
	results = HAM_update_cgi(cgi, version, overwrite);

	enlisted = HAM_HTML_enlist_values(results);
	set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
		dupsprintf("<p>Here are the results of the attempt to update \
to the latest %s binary:</p><tt>\r\n\r\n%s\r\n\r\n</tt>\r\n\r\n", cgi, enlisted));
	my_free(enlisted);

	free_list(results);

	fn = HAM_get_system_pathname("templates/update_hazel.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_update_hazel_cat(void)
{
	List  *results = NULL;
	char  *fn = NULL, *enlisted = NULL;

	results = HAM_update_hazel_cat(get_var_as_string(DICT_CONFIG, "CAT_DIR"), 
		get_var_as_boolean(DICT_INPUT, "OVERWRITE"));

	enlisted = HAM_HTML_enlist_values(results);
	set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
		dupsprintf("<p>Here are the results of the attempt to update the \
		hazel hazel-cat directory:</p><tt>\r\n\r\n%s\r\n\r\n</tt>\r\n\r\n", enlisted));
	my_free(enlisted);

	free_list(results);

	fn = HAM_get_system_pathname("templates/update_Hazel.html");
	HAM_print_template(fn);
	my_free(fn);
}

/*******************************************************************/
/***** Loops *******************************************************/
/*******************************************************************/

void HAM_action_loops_home(void)
{
	char *fn = NULL;

	fn = HAM_get_system_pathname("templates/loops_home.html");
	HAM_print_template(fn);
	my_free(fn);
}

/*******************************************************************/
/***** Payment Methods *********************************************/
/*******************************************************************/

void HAM_action_payment_methods_home(void)
{
	char  *fn = NULL;

	fn = HAM_get_system_pathname("templates/payment_methods_home.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_read_payment_methods_file(void)
{
	char  *fn = NULL, *result = NULL;

	HAM_challenge_user("loops:r", TRUE);

	result = HAM_payment_methods_read_payment_methods_file();
	if (result) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a \
			problem reading your payment methods file: %s</p>\r\n\r\n</div>\r\n",
			result));
		my_free(result);
	}

	fn = HAM_get_system_pathname("templates/edit_payment_methods_file.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_write_payment_methods_file(void)
{
	char  *fn = NULL, *result = NULL;

	HAM_challenge_user("loops:w", TRUE);

	result = HAM_payment_methods_write_payment_methods_file();
	if (result) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a \
			problem writing your payment methods file: \
			%s</p>\r\n\r\n</div>\r\n", result));
		my_free(result);
	} else {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			my_strdup("<div class=\"okmsg\">\r\n\r\n<p>New \
			payment methods file written successfully</p>\r\n\r\n\
			</div>\r\n"));
	}

	/* read in the new payment methods file to display it on page reload */
	result = HAM_payment_methods_read_payment_methods_file();
	if (result) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a \
			problem reading your new payment methods file: \
			%s</p>\r\n\r\n</div>\r\n", result));
		my_free(result);
	}

	fn = HAM_get_system_pathname("templates/edit_payment_methods_file.html");
	HAM_print_template(fn);

	my_free(fn);
}

void HAM_action_list_payment_methods(void)
{
	char *fn = NULL;

	HAM_challenge_user("loops:r", TRUE);

	fn = HAM_get_system_pathname("templates/list_payment_methods.html");
	HAM_print_template(fn);

	my_free(fn);
}

void HAM_action_edit_payment_method(void)
{
	char *fn = NULL, *code = NULL;

	HAM_challenge_user("loops:r", TRUE);

	code = get_var_as_string(DICT_INPUT, "CODE");
	if (*code)
		set_var(DICT_HAZEL, "CODE", TYPE_STR, my_strdup(code));
	else
		unset_var(DICT_HAZEL, "CODE");

	fn = HAM_get_system_pathname("templates/edit_payment_method.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_update_payment_method(void)
{
	Var     *payment_method = NULL, *v = NULL;
	bool_t   payment_method_only = TRUE;
	bool_t   is_disabled = FALSE;
	List    *updated = NULL;
	char    *code = NULL, *varname = NULL, *result = NULL;
	char    *output = NULL, *fn = NULL, *optgroup = NULL;
	Stream  *html = NULL;

	HAM_challenge_user("loops:w", TRUE);

	html = new_stream(MY_MAX_STRING);

	payment_method = new_var(NULL);
	for (v = DICT_INPUT->next; v; v = v->next) {
		varname = UPPERCASE(var_name(v));
		if (!stribeg(varname, "PAYMENT_METHOD_"))
			continue;

		varname += 15;
		if (strsame(varname, "IS_DISABLED"))
			is_disabled = TRUE;
		else 
			set_var(payment_method, varname, TYPE_STR, 
				my_strdup(var_as_string(v)));

		if (!strsame(varname, "CODE") && var_as_boolean(v))
			payment_method_only = FALSE;
	}
	/* always set IS_DISABLED to TRUE or FALSE because the form will
	 * send "on" if checked and will not send at all if not checked */
	set_var(payment_method, "IS_DISABLED", TYPE_BOOLEAN, is_disabled);

	code = get_var_as_string(payment_method, "CODE");

	if (!*code) {
		nuke_var(payment_method);
	} else if (payment_method_only) {
		set_var(DICT_HAZEL, "CODE", TYPE_STR, code);
	} else {
		updated = HAM_payment_methods_update(payment_method, &result, FALSE);
		if (result) {
			stream_printf(html, "<div class=\"errmsg\">\r\n\r\n<p>\
				There was a problem writing your payment_method: \
				%s</p>\r\n\r\n</div>\r\n", result);
			my_free(result);
		} else if (Hazel_list_length(updated)) {
			char *enlisted;

			enlisted = HAM_HTML_enlist_values(updated);
			stream_printf(html, "<div class=\"okmsg\">\r\n\r\n<p>The \
following fields were successfully updated:</p>\r\n\r\n%s\r\n\r\n</div>\r\n", 
				enlisted);
			my_free(enlisted);
		} else {
			stream_printf(html, "<div class=\"okmsg\">\r\n\r\n<p>No \
fields changed; none updated.</p>\r\n\r\n</div>\r\n");
		}

		output = empty_stream(html);

		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, output);
		set_var(DICT_HAZEL, "CODE", TYPE_STR, my_strdup(code));

		HAM_log_action_results("update_payment_method()", updated);

		if (updated)
			free_list(updated);
		nuke_var(payment_method);
	}

	fn = HAM_get_system_pathname("templates/edit_payment_method.html");
	HAM_print_template(fn);
	my_free(fn);
}

/*
* Get the OLDCODE field from the form and delete the payment_method
* with that code. Set a success or error message and then reload the 
* edit_payment_method.html template. 
*/
void HAM_action_delete_payment_method(void)
{
	Var *payment_method = NULL;
	List *updated = NULL;
	char *result = NULL, *fn = NULL, *code = NULL;

	HAM_challenge_user("loops:d", TRUE);

	payment_method = new_var(NULL);
	code = my_strdup(get_var_as_string(DICT_INPUT, "PAYMENT_METHOD_OLDCODE"));
	set_var(payment_method, "OLDCODE", TYPE_STR, code);
	unset_var(payment_method, "CODE");
	unset_var(payment_method, "TEMPLATE");
	unset_var(payment_method, "IS_DISABLED");

	if (!*code) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>You \
must first load up an payment_method that you want to delete.</p>\r\n\r\n</div>\
\r\n", result));
	} else if (!get_var_as_boolean(DICT_INPUT, "CONFIRM_DELETE_PAYMENT_METHOD")) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>You must \
confirm deletion by checking the confirmation checkbox.</p>\r\n\r\n</div>\r\n", 
			result));
	} else {
		updated = HAM_payment_methods_update(payment_method, &result, TRUE);
		if (result) {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>\
There was a problem writing your payment method: %s</p>\r\n\r\n</div>\r\n", 
				result));
		} else if (Hazel_list_length(updated)) {
			char *enlisted;

			enlisted = HAM_HTML_enlist_values(updated);
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>The \
following payment_methods were successfully updated:</p>\r\n\r\n%s\r\n\r\n\
</div>\r\n", enlisted));
			my_free(enlisted);
		} else {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>%s: \
payment method does not exist.</p>\r\n\r\n</div>\r\n", code));
		}
	}

	fn = HAM_get_system_pathname("templates/edit_payment_method.html");
	HAM_print_template(fn);
	my_free(fn);

	HAM_log_action_results("delete_payment_method()", updated);

	if (updated)
		free_list(updated);

	nuke_var(payment_method);
}

/*******************************************************************/
/***** Credit Types ************************************************/
/*******************************************************************/

void HAM_action_read_credit_types_file(void)
{
	char *fn = NULL;
	char *result = NULL;

	HAM_challenge_user("loops:r", TRUE);

	result = HAM_credit_types_read_credit_types_file();
	if (result) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a \
			problem reading your credit types file: %s</p>\r\n\r\n</div>\r\n",
			result));
		my_free(result);
	}

	fn = HAM_get_system_pathname("templates/edit_credit_types_file.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_write_credit_types_file(void)
{
	char *fn = NULL;
	char *result = NULL;

	HAM_challenge_user("loops:w", TRUE);

	result = HAM_credit_types_write_credit_types_file();
	if (result) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a \
			problem writing your credit types file: \
			%s</p>\r\n\r\n</div>\r\n", result));
		my_free(result);
	} else {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			my_strdup("<div class=\"okmsg\">\r\n\r\n<p>New \
			credit types file written successfully</p>\r\n\r\n\
			</div>\r\n"));
	}

	/* read in the new credit types file to display it on page reload */
	result = HAM_credit_types_read_credit_types_file();
	if (result) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a \
			problem reading your new credit types file: \
			%s</p>\r\n\r\n</div>\r\n", result));
		my_free(result);
	}

	fn = HAM_get_system_pathname("templates/edit_credit_types_file.html");
	HAM_print_template(fn);

	my_free(fn);
}

void HAM_action_list_credit_types(void)
{
	char *fn = NULL;

	HAM_challenge_user("loops:r", TRUE);

	fn = HAM_get_system_pathname("templates/list_credit_types.html");
	HAM_print_template(fn);

	my_free(fn);
}

void HAM_action_edit_credit_type(void)
{
	char *fn = NULL, *code = NULL;

	HAM_challenge_user("credit_types:r", TRUE);

	code = get_var_as_string(DICT_INPUT, "CODE");
	if (*code)
		set_var(DICT_HAZEL, "CODE", TYPE_STR, my_strdup(code));
	else
		unset_var(DICT_HAZEL, "CODE");

	fn = HAM_get_system_pathname("templates/edit_credit_type.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_update_credit_type(void)
{
	Var *credit_type, *v;
	bool_t credit_type_only = TRUE;
	bool_t is_disabled = FALSE;
	List *updated = NULL;
	char *code = NULL, *varname = NULL, *result = NULL;
	char *output = NULL, *fn = NULL, *optgroup = NULL;
	Stream *html;

	HAM_challenge_user("loops:w", TRUE);

	html = new_stream(MY_MAX_STRING);

	credit_type = new_var(NULL);
	for (v = DICT_INPUT->next; v; v = v->next) {
		varname = UPPERCASE(var_name(v));
		if (!stribeg(varname, "CREDIT_TYPE_"))
			continue;

		varname += 12;
		if (strsame(varname, "IS_DISABLED"))
			is_disabled = TRUE;
		else
			set_var(credit_type, varname, TYPE_STR, 
				my_strdup(var_as_string(v)));

		if (!strsame(varname, "CODE") && var_as_boolean(v))
			credit_type_only = FALSE;
	}
	/* always set IS_DISABLED to TRUE or FALSE because the form will
	 * send "on" if checked and will not send at all if not checked */
	set_var(credit_type, "IS_DISABLED", TYPE_BOOLEAN, is_disabled);

	code = get_var_as_string(credit_type, "CODE");

	if (!*code) {
		nuke_var(credit_type);
	} else if (credit_type_only) {
		set_var(DICT_HAZEL, "CODE", TYPE_STR, code);
	} else {
		updated = HAM_credit_types_update(credit_type, &result, FALSE);
		if (result) {
			stream_printf(html, "<div class=\"errmsg\">\r\n\r\n<p>\
				There was a problem writing your credit_type: \
				%s</p>\r\n\r\n</div>\r\n", result);
			my_free(result);
		} else if (Hazel_list_length(updated)) {
			char *enlisted;

			enlisted = HAM_HTML_enlist_values(updated);
			stream_printf(html, "<div class=\"okmsg\">\r\n\r\n<p>The \
following fields were successfully updated:</p>\r\n\r\n%s\r\n\r\n</div>\r\n", 
				enlisted);
			my_free(enlisted);
		} else {
			stream_printf(html, "<div class=\"okmsg\">\r\n\r\n<p>No \
fields changed; none updated.</p>\r\n\r\n</div>\r\n");
		}

		output = empty_stream(html);

		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, output);
		set_var(DICT_HAZEL, "CODE", TYPE_STR, my_strdup(code));

		HAM_log_action_results("update_credit_type()", updated);

		if (updated)
			free_list(updated);
		nuke_var(credit_type);
	}

	fn = HAM_get_system_pathname("templates/edit_credit_type.html");
	HAM_print_template(fn);
	my_free(fn);
}

/*
* Get the OLDCODE field from the form and delete the credit_type
* with that code. Set a success or error message and then reload the 
* edit_credit_type.html template. 
*/
void HAM_action_delete_credit_type(void)
{
	Var *credit_type;
	List *updated = NULL;
	char *result = NULL, *fn, *code;

	HAM_challenge_user("loops:d", TRUE);

	credit_type = new_var(NULL);
	code = my_strdup(get_var_as_string(DICT_INPUT, "CREDIT_TYPE_OLDCODE"));
	set_var(credit_type, "OLDCODE", TYPE_STR, code);
	unset_var(credit_type, "CODE");
	unset_var(credit_type, "DESC");
	unset_var(credit_type, "IS_DISABLED");

	if (!*code) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>You \
must first load up an credit_type that you want to delete.</p>\r\n\r\n</div>\
\r\n", result));
	} else if (!get_var_as_boolean(DICT_INPUT, "CONFIRM_DELETE_CREDIT_TYPE")) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>You must \
confirm deletion by checking the confirmation checkbox.</p>\r\n\r\n</div>\r\n", 
			result));
	} else {
		updated = HAM_credit_types_update(credit_type, &result, TRUE);
		if (result) {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>\
There was a problem writing your credit type: %s</p>\r\n\r\n</div>\r\n", 
				result));
		} else if (Hazel_list_length(updated)) {
			char *enlisted;

			enlisted = HAM_HTML_enlist_values(updated);
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>The \
following credit types were successfully updated:</p>\r\n\r\n%s\r\n\r\n\
</div>\r\n", enlisted));
			my_free(enlisted);
		} else {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>%s: \
credit type does not exist.</p>\r\n\r\n</div>\r\n", code));
		}
	}

	fn = HAM_get_system_pathname("templates/edit_credit_type.html");
	HAM_print_template(fn);
	my_free(fn);

	HAM_log_action_results("delete_credit_type()", updated);

	if (updated)
		free_list(updated);

	nuke_var(credit_type);
}

/*******************************************************************/
/***** Shipping Methods *********************************************/
/*******************************************************************/

void HAM_action_read_shipping_methods_file(void)
{
	char *fn = NULL;
	char *result = NULL;

	HAM_challenge_user("loops:r", TRUE);

	result = HAM_shipping_methods_read_shipping_methods_file();
	if (result) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a \
			problem reading your shipping methods file: %s</p>\r\n\r\n</div>\r\n",
			result));
		my_free(result);
	}

	fn = HAM_get_system_pathname("templates/edit_shipping_methods_file.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_write_shipping_methods_file(void)
{
	char *fn = NULL;
	char *result = NULL;

	HAM_challenge_user("loops:w", TRUE);

	result = HAM_shipping_methods_write_shipping_methods_file();
	if (result) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a \
			problem writing your shipping methods file: \
			%s</p>\r\n\r\n</div>\r\n", result));
		my_free(result);
	} else {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			my_strdup("<div class=\"okmsg\">\r\n\r\n<p>New \
			shipping methods file written successfully</p>\r\n\r\n\
			</div>\r\n"));
	}

	/* read in the new shipping methods file to display it on page reload */
	result = HAM_shipping_methods_read_shipping_methods_file();
	if (result) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a \
			problem reading your new shipping methods file: \
			%s</p>\r\n\r\n</div>\r\n", result));
		my_free(result);
	}

	fn = HAM_get_system_pathname("templates/edit_shipping_methods_file.html");
	HAM_print_template(fn);

	my_free(fn);
}

void HAM_action_list_shipping_methods(void)
{
	char *fn = NULL;

	HAM_challenge_user("shipping_methods:r", TRUE);

	fn = HAM_get_system_pathname("templates/list_shipping_methods.html");
	HAM_print_template(fn);

	my_free(fn);
}

void HAM_action_edit_shipping_method(void)
{
	char *fn = NULL, *code = NULL;

	HAM_challenge_user("loops:r", TRUE);

	code = get_var_as_string(DICT_INPUT, "CODE");
	if (*code)
		set_var(DICT_HAZEL, "CODE", TYPE_STR, my_strdup(code));
	else
		unset_var(DICT_HAZEL, "CODE");

	fn = HAM_get_system_pathname("templates/edit_shipping_method.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_update_shipping_method(void)
{
	Var *shipping_method, *v;
	bool_t shipping_method_only = TRUE;
	bool_t is_disabled = FALSE;
	List *updated = NULL;
	char *code = NULL, *varname = NULL, *result = NULL;
	char *output = NULL, *fn = NULL, *optgroup = NULL;
	Stream *html;

	HAM_challenge_user("loops:w", TRUE);

	html = new_stream(MY_MAX_STRING);

	shipping_method = new_var(NULL);
	for (v = DICT_INPUT->next; v; v = v->next) {
		varname = UPPERCASE(var_name(v));
		if (!stribeg(varname, "SHIPPING_METHOD_"))
			continue;
		varname += 16;

		if (strsame(varname, "IS_DISABLED"))
			is_disabled = TRUE;
		else 
			set_var(shipping_method, varname, TYPE_STR, 
				my_strdup(var_as_string(v)));

		if (!strsame(varname, "CODE") && var_as_boolean(v))
			shipping_method_only = FALSE;
	}
	/* always set IS_DISABLED to TRUE or FALSE because the form will
	 * send "on" if checked and will not send at all if not checked */
	set_var(shipping_method, "IS_DISABLED", TYPE_BOOLEAN, is_disabled);

	code = get_var_as_string(shipping_method, "CODE");

	if (!*code) {
		nuke_var(shipping_method);
	} else if (shipping_method_only) {
		set_var(DICT_HAZEL, "CODE", TYPE_STR, code);
	} else {
		updated = HAM_shipping_methods_update(shipping_method, &result, FALSE);
		if (result) {
			stream_printf(html, "<div class=\"errmsg\">\r\n\r\n<p>\
				There was a problem writing your shipping_method: \
				%s</p>\r\n\r\n</div>\r\n", result);
			my_free(result);
		} else if (Hazel_list_length(updated)) {
			char *enlisted;

			enlisted = HAM_HTML_enlist_values(updated);
			stream_printf(html, "<div class=\"okmsg\">\r\n\r\n<p>The \
following fields were successfully updated:</p>\r\n\r\n%s\r\n\r\n</div>\r\n", 
				enlisted);
			my_free(enlisted);
		} else {
			stream_printf(html, "<div class=\"okmsg\">\r\n\r\n<p>No \
fields changed; none updated.</p>\r\n\r\n</div>\r\n");
		}

		output = empty_stream(html);

		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, output);
		set_var(DICT_HAZEL, "CODE", TYPE_STR, my_strdup(code));

		HAM_log_action_results("update_shipping_method()", updated);

		if (updated)
			free_list(updated);
		nuke_var(shipping_method);
	}

	fn = HAM_get_system_pathname("templates/edit_shipping_method.html");
	HAM_print_template(fn);
	my_free(fn);
}

/*
* Get the OLDCODE field from the form and delete the shipping_method
* with that code. Set a success or error message and then reload the 
* edit_shipping_method.html template. 
*/
void HAM_action_delete_shipping_method(void)
{
	Var *shipping_method = NULL;
	List *updated = NULL;
	char *result = NULL, *fn = NULL, *code = NULL;

	HAM_challenge_user("loops:d", TRUE);

	shipping_method = new_var(NULL);
	code = my_strdup(get_var_as_string(DICT_INPUT, "SHIPPING_METHOD_OLDCODE"));
	set_var(shipping_method, "OLDCODE", TYPE_STR, code);
	unset_var(shipping_method, "CODE");
	unset_var(shipping_method, "TEMPLATE");
	unset_var(shipping_method, "IS_DISABLED");

	if (!*code) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>You \
must first load up an shipping_method that you want to delete.</p>\r\n\r\n</div>\
\r\n", result));
	} else if (!get_var_as_boolean(DICT_INPUT, "CONFIRM_DELETE_SHIPPING_METHOD")) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>You must \
confirm deletion by checking the confirmation checkbox.</p>\r\n\r\n</div>\r\n", 
			result));
	} else {
		updated = HAM_shipping_methods_update(shipping_method, &result, TRUE);
		if (result) {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>\
There was a problem writing your shipping method: %s</p>\r\n\r\n</div>\r\n", 
				result));
		} else if (Hazel_list_length(updated)) {
			char *enlisted;

			enlisted = HAM_HTML_enlist_values(updated);
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>The \
following shipping_methods were successfully updated:</p>\r\n\r\n%s\r\n\r\n\
</div>\r\n", enlisted));
			my_free(enlisted);
		} else {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>%s: \
shipping method does not exist.</p>\r\n\r\n</div>\r\n", code));
		}
	}

	fn = HAM_get_system_pathname("templates/edit_shipping_method.html");
	HAM_print_template(fn);
	my_free(fn);

	HAM_log_action_results("delete_shipping_method()", updated);

	if (updated)
		free_list(updated);

	nuke_var(shipping_method);
}

/*******************************************************************/
/***** States ************************************************/
/*******************************************************************/

void HAM_action_read_states_file(void)
{
	char *fn = NULL;
	char *result = NULL;

	HAM_challenge_user("loops:r", TRUE);

	result = HAM_states_read_states_file();
	if (result) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a \
			problem reading your states file: %s</p>\r\n\r\n</div>\r\n",
			result));
		my_free(result);
	}

	fn = HAM_get_system_pathname("templates/edit_states_file.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_write_states_file(void)
{
	char *fn = NULL;
	char *result = NULL;

	HAM_challenge_user("loops:w", TRUE);

	result = HAM_states_write_states_file();
	if (result) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a \
			problem writing your states file: \
			%s</p>\r\n\r\n</div>\r\n", result));
		my_free(result);
	} else {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			my_strdup("<div class=\"okmsg\">\r\n\r\n<p>New \
			states file written successfully</p>\r\n\r\n\
			</div>\r\n"));
	}

	/* read in the new states file to display it on page reload */
	result = HAM_states_read_states_file();
	if (result) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a \
			problem reading your new states file: \
			%s</p>\r\n\r\n</div>\r\n", result));
		my_free(result);
	}

	fn = HAM_get_system_pathname("templates/edit_states_file.html");
	HAM_print_template(fn);

	my_free(fn);
}

void HAM_action_list_states(void)
{
	char *fn = NULL;

	HAM_challenge_user("loops:r", TRUE);

	fn = HAM_get_system_pathname("templates/list_states.html");
	HAM_print_template(fn);

	my_free(fn);
}

void HAM_action_edit_state(void)
{
	char *fn = NULL, *code = NULL;

	HAM_challenge_user("states:r", TRUE);

	code = get_var_as_string(DICT_INPUT, "CODE");
	if (*code)
		set_var(DICT_HAZEL, "CODE", TYPE_STR, my_strdup(code));
	else
		unset_var(DICT_HAZEL, "CODE");

	fn = HAM_get_system_pathname("templates/edit_state.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_update_state(void)
{
	Var *state, *v;
	bool_t state_only = TRUE;
	bool_t is_disabled = FALSE;
	List *updated = NULL;
	char *code = NULL, *varname = NULL, *result = NULL;
	char *output = NULL, *fn = NULL, *optgroup = NULL;
	Stream *html;

	HAM_challenge_user("loops:w", TRUE);

	html = new_stream(MY_MAX_STRING);

	state = new_var(NULL);
	for (v = DICT_INPUT->next; v; v = v->next) {
		varname = UPPERCASE(var_name(v));
		if (!stribeg(varname, "STATE_"))
			continue;

		varname += 6;
		if (strsame(varname, "IS_DISABLED"))
			is_disabled = TRUE;
		else
			set_var(state, varname, TYPE_STR, 
				my_strdup(var_as_string(v)));

		if (!strsame(varname, "CODE") && var_as_boolean(v))
			state_only = FALSE;
	}
	/* always set IS_DISABLED to TRUE or FALSE because the form will
	 * send "on" if checked and will not send at all if not checked */
	set_var(state, "IS_DISABLED", TYPE_BOOLEAN, is_disabled);

	code = get_var_as_string(state, "CODE");

	if (!*code) {
		nuke_var(state);
	} else if (state_only) {
		set_var(DICT_HAZEL, "CODE", TYPE_STR, code);
	} else {
		updated = HAM_states_update(state, &result, FALSE);
		if (result) {
			stream_printf(html, "<div class=\"errmsg\">\r\n\r\n<p>\
				There was a problem writing your state: \
				%s</p>\r\n\r\n</div>\r\n", result);
			my_free(result);
		} else if (Hazel_list_length(updated)) {
			char *enlisted;

			enlisted = HAM_HTML_enlist_values(updated);
			stream_printf(html, "<div class=\"okmsg\">\r\n\r\n<p>The \
following fields were successfully updated:</p>\r\n\r\n%s\r\n\r\n</div>\r\n", 
				enlisted);
			my_free(enlisted);
		} else {
			stream_printf(html, "<div class=\"okmsg\">\r\n\r\n<p>No \
fields changed; none updated.</p>\r\n\r\n</div>\r\n");
		}

		output = empty_stream(html);

		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, output);
		set_var(DICT_HAZEL, "CODE", TYPE_STR, my_strdup(code));

		HAM_log_action_results("update_state()", updated);

		if (updated)
			free_list(updated);
		nuke_var(state);
	}

	fn = HAM_get_system_pathname("templates/edit_state.html");
	HAM_print_template(fn);
	my_free(fn);
}

/*
* Get the OLDCODE field from the form and delete the state
* with that code. Set a success or error message and then reload the 
* edit_state.html template. 
*/
void HAM_action_delete_state(void)
{
	Var *state;
	List *updated = NULL;
	char *result = NULL, *fn, *code;

	HAM_challenge_user("loops:d", TRUE);

	state = new_var(NULL);
	code = my_strdup(get_var_as_string(DICT_INPUT, "STATE_OLDCODE"));
	set_var(state, "OLDCODE", TYPE_STR, code);
	unset_var(state, "CODE");
	unset_var(state, "DESC");
	unset_var(state, "IS_DISABLED");

	if (!*code) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>You \
must first load up an state that you want to delete.</p>\r\n\r\n</div>\
\r\n", result));
	} else if (!get_var_as_boolean(DICT_INPUT, "CONFIRM_DELETE_STATE")) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>You must \
confirm deletion by checking the confirmation checkbox.</p>\r\n\r\n</div>\r\n", 
			result));
	} else {
		updated = HAM_states_update(state, &result, TRUE);
		if (result) {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>\
There was a problem writing your state: %s</p>\r\n\r\n</div>\r\n", 
				result));
		} else if (Hazel_list_length(updated)) {
			char *enlisted;

			enlisted = HAM_HTML_enlist_values(updated);
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>The \
following states were successfully updated:</p>\r\n\r\n%s\r\n\r\n\
</div>\r\n", enlisted));
			my_free(enlisted);
		} else {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>%s: \
state does not exist.</p>\r\n\r\n</div>\r\n", code));
		}
	}

	fn = HAM_get_system_pathname("templates/edit_state.html");
	HAM_print_template(fn);
	my_free(fn);

	HAM_log_action_results("delete_state()", updated);

	if (updated)
		free_list(updated);

	nuke_var(state);
}

/*******************************************************************/
/***** Countries ************************************************/
/*******************************************************************/

void HAM_action_read_countries_file(void)
{
	char *fn = NULL;
	char *result = NULL;

	HAM_challenge_user("loops:r", TRUE);

	result = HAM_countries_read_countries_file();
	if (result) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a \
			problem reading your countries file: %s</p>\r\n\r\n</div>\r\n",
			result));
		my_free(result);
	}

	fn = HAM_get_system_pathname("templates/edit_countries_file.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_write_countries_file(void)
{
	char *fn = NULL;
	char *result = NULL;

	HAM_challenge_user("loops:w", TRUE);

	result = HAM_countries_write_countries_file();
	if (result) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a \
			problem writing your countries file: \
			%s</p>\r\n\r\n</div>\r\n", result));
		my_free(result);
	} else {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
			my_strdup("<div class=\"okmsg\">\r\n\r\n<p>New \
			countries file written successfully</p>\r\n\r\n\
			</div>\r\n"));
	}

	/* read in the new countries file to display it on page reload */
	result = HAM_countries_read_countries_file();
	if (result) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>There was a \
			problem reading your new countries file: \
			%s</p>\r\n\r\n</div>\r\n", result));
		my_free(result);
	}

	fn = HAM_get_system_pathname("templates/edit_countries_file.html");
	HAM_print_template(fn);

	my_free(fn);
}

void HAM_action_list_countries(void)
{
	char *fn = NULL;

	HAM_challenge_user("loops:r", TRUE);

	fn = HAM_get_system_pathname("templates/list_countries.html");
	HAM_print_template(fn);

	my_free(fn);
}

void HAM_action_edit_country(void)
{
	char *fn = NULL, *code = NULL;

	HAM_challenge_user("countries:r", TRUE);

	code = get_var_as_string(DICT_INPUT, "CODE");
	if (*code)
		set_var(DICT_HAZEL, "CODE", TYPE_STR, my_strdup(code));
	else
		unset_var(DICT_HAZEL, "CODE");

	fn = HAM_get_system_pathname("templates/edit_country.html");
	HAM_print_template(fn);
	my_free(fn);
}

void HAM_action_update_country(void)
{
	Var *country, *v;
	bool_t country_only = TRUE;
	bool_t is_disabled = FALSE;
	List *updated = NULL;
	char *code = NULL, *varname = NULL, *result = NULL;
	char *output = NULL, *fn = NULL, *optgroup = NULL;
	Stream *html;

	HAM_challenge_user("loops:w", TRUE);

	html = new_stream(MY_MAX_STRING);

	country = new_var(NULL);
	for (v = DICT_INPUT->next; v; v = v->next) {
		varname = UPPERCASE(var_name(v));
		if (!stribeg(varname, "COUNTRY_"))
			continue;

		varname += 8;
		if (strsame(varname, "IS_DISABLED"))
			is_disabled = TRUE;
		else
			set_var(country, varname, TYPE_STR, 
				my_strdup(var_as_string(v)));

		if (!strsame(varname, "CODE") && var_as_boolean(v))
			country_only = FALSE;
	}
	/* always set IS_DISABLED to TRUE or FALSE because the form will
	 * send "on" if checked and will not send at all if not checked */
	set_var(country, "IS_DISABLED", TYPE_BOOLEAN, is_disabled);

	code = get_var_as_string(country, "CODE");

	if (!*code) {
		nuke_var(country);
	} else if (country_only) {
		set_var(DICT_HAZEL, "CODE", TYPE_STR, code);
	} else {
		updated = HAM_countries_update(country, &result, FALSE);
		if (result) {
			stream_printf(html, "<div class=\"errmsg\">\r\n\r\n<p>\
				There was a problem writing your country: \
				%s</p>\r\n\r\n</div>\r\n", result);
			my_free(result);
		} else if (Hazel_list_length(updated)) {
			char *enlisted;

			enlisted = HAM_HTML_enlist_values(updated);
			stream_printf(html, "<div class=\"okmsg\">\r\n\r\n<p>The \
following fields were successfully updated:</p>\r\n\r\n%s\r\n\r\n</div>\r\n", 
				enlisted);
			my_free(enlisted);
		} else {
			stream_printf(html, "<div class=\"okmsg\">\r\n\r\n<p>No \
fields changed; none updated.</p>\r\n\r\n</div>\r\n");
		}

		output = empty_stream(html);

		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, output);
		set_var(DICT_HAZEL, "CODE", TYPE_STR, my_strdup(code));

		HAM_log_action_results("update_country()", updated);

		if (updated)
			free_list(updated);
		nuke_var(country);
	}

	fn = HAM_get_system_pathname("templates/edit_country.html");
	HAM_print_template(fn);
	my_free(fn);
}

/*
* Get the OLDCODE field from the form and delete the country
* with that code. Set a success or error message and then reload the 
* edit_country.html template. 
*/
void HAM_action_delete_country(void)
{
	Var *country;
	List *updated = NULL;
	char *result = NULL, *fn, *code;

	HAM_challenge_user("loops:d", TRUE);

	country = new_var(NULL);
	code = my_strdup(get_var_as_string(DICT_INPUT, "COUNTRY_OLDCODE"));
	set_var(country, "OLDCODE", TYPE_STR, code);
	unset_var(country, "CODE");
	unset_var(country, "DESC");
	unset_var(country, "IS_DISABLED");

	if (!*code) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>You \
must first load up an country that you want to delete.</p>\r\n\r\n</div>\
\r\n", result));
	} else if (!get_var_as_boolean(DICT_INPUT, "CONFIRM_DELETE_COUNTRY")) {
		set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
			dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>You must \
confirm deletion by checking the confirmation checkbox.</p>\r\n\r\n</div>\r\n", 
			result));
	} else {
		updated = HAM_countries_update(country, &result, TRUE);
		if (result) {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>\
There was a problem writing your country: %s</p>\r\n\r\n</div>\r\n", 
				result));
		} else if (Hazel_list_length(updated)) {
			char *enlisted;

			enlisted = HAM_HTML_enlist_values(updated);
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"okmsg\">\r\n\r\n<p>The \
following countries were successfully updated:</p>\r\n\r\n%s\r\n\r\n\
</div>\r\n", enlisted));
			my_free(enlisted);
		} else {
			set_var(DICT_HAZEL, "MESSAGE", TYPE_STR,
				dupsprintf("<div class=\"errmsg\">\r\n\r\n<p>%s: \
country does not exist.</p>\r\n\r\n</div>\r\n", code));
		}
	}

	fn = HAM_get_system_pathname("templates/edit_country.html");
	HAM_print_template(fn);
	my_free(fn);

	HAM_log_action_results("delete_country()", updated);

	if (updated)
		free_list(updated);

	nuke_var(country);
}

/*******************************************************************/
/***** Other Methods ***********************************************/
/*******************************************************************/

void HAM_action_dump_default_config_file(void)
{
	xprintf("%s", HAZEL_CONFIG_STRING);
}

void HAM_action_showreg(void)
{
	char   *version = NULL, *tmp_str = NULL, *tmp_str2 = NULL;
	extern char *build_date, *build_time;
	char   *plugdata = NULL;

	version = get_var_as_string(DICT_HAZEL, "HAM_VERSION");

	xprintf("<html>\r\n");
	xprintf("<head><title>%s Registration Information</title></head>\r\n", 
		get_var_as_string(DICT_CONFIG, "STORE_NAME"));
	xprintf("<body bgcolor=\"white\">\r\n\r\n");

	xprintf("<h1>%s</h1>\r\n\r\n", get_var_as_string(DICT_CONFIG, 
		"STORE_NAME"));

	xprintf("<tt><pre>\r\n");

	xprintf("Version:   %s\r\n", version);
	xprintf("Serial:    %s\r\n", get_var_as_string(DICT_CONFIG, 
		"HAZEL_SERNO"));
	xprintf("Built:     %s %s", build_date, build_time);
	xprintf(" on %s\r\n", HOSTTYPE);
	xprintf("Notes:    %s\r\n", FEATURES);
	tmp_str = my_strdup(my_uname());
	chrsub(tmp_str, '\t', ' ');
	xprintf("System:    %s\r\n", tmp_str);

	tmp_str = getenv("SERVER_SOFTWARE");
	tmp_str2 = getenv("SERVER_PROTOCOL");
	if ((tmp_str != NULL) && (tmp_str2 != NULL))
		xprintf("Server:    %s (%s)\r\n", tmp_str, tmp_str2);

	xprintf("\r\n");

	xprintf("</pre></tt>\r\n");

	plugdata = poll_plugin_versions();
	xprintf("<h2>Plugins</h2>\r\n<pre>\r\n%s\r\n</pre>", plugdata);
	my_free(plugdata);

	xprintf("\r\n<hr>");
	xprintf("<em><a href=\"http://hazel.netsville.com\">Hazel</a> was \
		born and raised in <a href=\"http://www.netsville.com/\">\
		Netsville</a>.</em>\r\n");
	xprintf("\r\n</body>\r\n\r\n</html>\r\n");
}

char *HAM_export_line_tab(List *fieldnames, Var *item)
{
     Value   *v = NULL;
     int      i = 0;
     Stream  *s = NULL;

     s = new_stream(MY_MAX_STRING);

     for (i = 0; (v = list_fetch(fieldnames, i)); i++) {
	  if (i)
	       stream_putc(s, '\t');

	  if (item)
	       stream_puts(s, get_var_as_string(item, value_as_string(v)));
	  else
	       stream_puts(s, value_as_string(v));
     }

     return empty_stream(s);
}

char *HAM_export_line_csv(List *fieldnames, Var *item)
{
     Value   *v = NULL;
     int      i = 0;
     char    *valstr = NULL, *valquoted = NULL;
     Stream  *s = NULL;

     s = new_stream(MY_MAX_STRING);

     for (i = 0; (v = list_fetch(fieldnames, i)); i++) {
	  if (i)
	       stream_putc(s, ',');

	  if (item)
	       valstr = get_var_as_string(item, value_as_string(v));
	  else
	       valstr = value_as_string(v);

	  valquoted = strsub(valstr, "\"", "\"\"");
	  stream_printf(s, "\"%s\"", valquoted);
	  my_free(valquoted);
     }

     return empty_stream(s);
}
