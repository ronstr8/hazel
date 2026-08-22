
/*******************************************************************/
/* Local Definitions ***********************************************/
/*******************************************************************/

#include <stdlib.h>
#include <stdio.h>

#include "defines.h"
#include "version.h"
#include "os.h"
#include "cgi.h"
#include "store.h"
#include "hzml.h"
#include "products.h"
#include "client.h"
#include "rules.h"
#include "search.h"
#include "softgoods.h"
#include "http.h"

int    route_action(const char *action, const char *item);

void   actionDEBUG(void);
void   actionSERVE(void);
void   actionRETURN(void);
void   actionBACK(void);
void   actionHOME(void);
void   actionFRAMES(void);
void   actionSOURCE(void);
void   actionDETAIL(void);
void   actionADD(void);
void   actionVIEW(void);
void   actionLOGIN(void);
void   actionLOGOUT(void);
void   actionBIRTH(void);
void   actionCHPASS(void);
void   actionCHECKOUT(void);
void   actionCONFIRM(void);
void   actionFINISH(void);
void   actionFINISH_CyberCash(void);
void   actionPICKUP(bool_t redirect);
void   actionTEST(void);

void   trap_signal(int sig);

void   finish_order(void);
int    do_custom_finish(void);

void   history_add(char *str);
char  *history_fetch(void);

int         maybe_do_custom_cart_filter(void);
int         do_custom_cart_filter(void);
int         do_custom_welcome(void);
const char *do_custom_login(void);
const char *do_custom_birth(void);
const char *do_custom_chpass(void);
void        do_daily_tasks(void);

void   show_version(int web);

bool_t maybe_show_empty_cart(void);
bool_t maybe_show_cheap_cart(void);
bool_t maybe_refuse_bogus_email_domain(void);

bool_t maybe_enforce_minmax_quantities(const char *action);
bool_t enforce_minmax_quantities(void);

bool_t maybe_disallow_cmdline_action(const char *action);

bool_t maybe_perform_custom_action(const char *raw_action);
bool_t Hazel_grab_HZML_hook(const char *hookname);

void   tally_order_if_selected(void);

void   parse_batch_product_input(void);

void cl_dump_products(const char *src);
void cl_dump_shopper(void);
void cl_dump_notes(void);
void cl_dump_totals(void);
void cl_dump_selected(void);
void cl_dump_config(void);
void cl_render_page(const char *page);
void cl_render_template(const char *template);


char  *build_date    = __DATE__;
char  *build_time    = __TIME__;
char  *hazel_version = HAZEL_VERSION;

extern void register_plugin_HZML_functions(void);

/* test suite functions */
void cl_run_test_suite(void);
void run_test(char *name, int condition);

/*******************************************************************/
/* Main ************************************************************/
/*******************************************************************/

int main(int argc, char *argv[])
{
    char      *action = NULL, *item = NULL, *field = NULL, *tmp_str = NULL;
    char      *missing_config = NULL, *why = NULL;
    int        https = 0, is_newbie = 0, was_welcomed = 0;

    /* Initialize global structures. */
    Hazel_initialize();

    /* Prime the signal handler.*/
    set_traps();
    /* Set Hazel's timeout.  (Reset later after config is read.) */
    set_alarm(NULL);

    /* Seed the random number generator. A -1 lets it set its own seed.
     * It might be better to pass (eg.) strlen(getenv("QUERY_STRING"))
     * or somesuch naturally random value. */
    my_srandom(-1);

    /* Set a few globals related to the state of the request. */
    set_var(DICT_HAZEL, "HAZEL_ARGC", TYPE_NUM, argc);
    if (argc)
	set_var(DICT_HAZEL, "HAZEL_ARGV0", TYPE_STR, chrsub(my_strdup(argv[0]), '\\', '/'));

    set_var(DICT_HAZEL, "HAZEL_VERSION", TYPE_STR, my_strdup(HAZEL_VERSION));
    set_var(DICT_HAZEL, "HAZEL_VERSION_NAME", TYPE_STR, my_strdup(HAZEL_VERSION_NAME));
    set_var(DICT_HAZEL, "RANDOM", TYPE_NUM, my_random(0));

    /* Signal whether or not the request is (SSL/HTTPS) secure. */
    https = is_secure_request();
    if (https < 0)
	set_var(DICT_HAZEL, "HTTPS", TYPE_NULL);
    else
	set_var(DICT_HAZEL, "HTTPS", TYPE_INT, https);

    /* free((void *)69); */

    if (argc > 1) {
	int i;

	/* get environment from command line.  if anyone is able to execute
	 * the hazel CGI, then using cmdline options could corrupt the
	 * authenticity of the userdata files */

	/* argv[0] is the filename of the command; use this to ensure hazel
	   is named correctly? */

	/* printf("argv[%d]: \"%s\"%s", i, argv[i], MY_EOL); */

	for (i = 1; i < argc; i++) {
	    if (*argv[i] != '-')
		continue;

	    field = my_strdup(argv[i] + 1);

	    UPPERCASE(field);

	    if (strsame(field, "V") || strsame(field, "VERSION"))
		show_version(0);

	    if (strsame(field, "C"))
		show_version(0);

	    if (i + 1 >= argc) {
		set_var(DICT_INPUT, field, TYPE_NUM, 1);
		set_dict_shopper_safe(field, TYPE_NUM, 1);
	    } else if (strisame(field, "NOTE")) {
		set_var(DICT_NOTES, NULL, TYPE_STR, my_strdup(argv[++i]));
	    } else {
		set_var(DICT_INPUT, field, TYPE_STR, my_strdup(argv[++i]));
		set_dict_shopper_safe(field, TYPE_STR, my_strdup(argv[i]));
	    }

	    my_free(field);
	}
    }

    missing_config = fill_config();
    if (!missing_config)
	    validate_config();

    /* see if we have anything from the web server */
    if (!get_var(DICT_SHOPPER, "CMDLINE"))
	fill_query();

    /* grab action and item for emergency SHOWREG */
    action  = get_var_as_string(DICT_SHOPPER, "ACTION");
    item    = get_var_as_string(DICT_SHOPPER, "ITEM");

    if (strisame(action, "DEBUG") && !maybe_disallow_cmdline_action(action)) {
	actionDEBUG();

	my_exit(0);
    }

    if (missing_config) {
	if (strisame(action, "SHOWREG") && 
	   !maybe_disallow_cmdline_action(action))
	    actionSHOWREG();

	cgidie("%s", missing_config);
    }

    scrub_query();

    /* If FAST_FGETS is true, use the system's fgets instead of our
     * custom hack.  The custom hack is primarily intended to handle
     * files in fucked-up MAC EOL=13 format, so you absolutely should
     * not use that format if specifying FAST_FGETS. */
    fast_fgets = get_var_as_integer(DICT_CONFIG, "FAST_FGETS", 0);

    /* FLOCK_SLEEP_SECONDS and FLOCK_MAX_TRIES allow the merchant to
     * tweak the way Hazel attempts file locking. */
    flock_sleep_seconds = get_var_as_integer(DICT_CONFIG, "FLOCK_SLEEP_SECONDS", LOCK_SLEEP_SECONDS);
    flock_max_tries = get_var_as_integer(DICT_CONFIG, "FLOCK_MAX_TRIES", MAX_LOCK_TRIES);

    Hazel_grab_HZML_hook("init");

#ifndef DISABLE_PLUGINS
    /* Initialize plugins. */
    init_plugins();
    register_plugin_HZML_functions();
#endif

    if (strisame(action, "SHOWREG") && 
        !maybe_disallow_cmdline_action(action)) {

	 actionSHOWREG();
	 my_exit(0);
    }

    set_alarm(NULL);

    /************************************************/
    /***** DIE IF STORE IS CLOSED *******************/
    /************************************************/
    if (get_var_as_boolean(DICT_CONFIG, "CLOSED"))
	croak_custom_message("CLOSED", "message", "Sorry, but our store is currently closed. Contact us at <a href=\"mailto:%HZM_STORE_EMAIL\">%HZM_STORE_EMAIL</a> if you have any questions.", TRUE, NULL);

    /************************************************/
    /***** CHECK REGISTRATION BEFORE PROCEEDING *****/
    /************************************************/
    /************************************************/
    /***** OR NOT NOW THAT WE ARE OPEN SOURCE *******/
    /************************************************/

	if (REQUIRE_REGISTRATION) {
		if ((why = registration_failed(REG_ANY)))
			cgidie("%s", why);

		/* if (is_demo_version()) { "do stuff"; } else
		 * (then nag down in maybe_nag)
		 * maybe rename is_registered_version to is_unregistered_version
		 * which returns a string describing the state of unregistration */
		if (is_unregistered_version()) {
			int days_left;

			days_left = trial_time_left() / 86400;
			if (days_left <= 30) {
				if (days_left > 0)
					tmp_str = dupsprintf("%s (%u Days Left)", get_var_as_string(DICT_CONFIG, "STORE_NAME"), days_left);
				else
					tmp_str = dupsprintf("%s (Last Day)", get_var_as_string(DICT_CONFIG, "STORE_NAME"));

				set_var(DICT_CONFIG, "STORE_NAME", TYPE_STR, tmp_str);
			}
		}
	}

    /* Derive client identity */
    if (identify_client()) { 
	 read_client(); /* read in client data. */
    } else {
	 /* At this point we have no idea who the shopper is and are
	  * ready to allocate a new file.  The merchant can define
	  * scripts to hook in here with their own login procedures. */
	 is_newbie = 1;
	 do_custom_welcome();
    }

    /* Reset SERVE_SECURE to NULL if this request was not served securely. */
    if (!https)
	set_dict_shopper_safe("SERVE_SECURE", TYPE_NULL);

    /* Initialize shopper data with per-session values such as the 
     * %HZU_ACTION URL. This is after the choke test because otherwise a 
     * bogus client might get attached to the error template's %HZU_ACTION. 
     * Unfortunately, the alternative is a missing %HZU_ACTION.  Hrm... */
    initialize_client();

    /* This is done after possibly choking on a client-id,
     * so that check uses the value read from the client file. */
    set_client_http_data();

    /* If the shopper passed or has previously selected a THEME,
     * we might need to reset the %HZU tokens to reflect it. */
    maybe_repopulate_url_namespace();

    /* Switch DOC_BASE to secure if necessary. <19980513> */
    maybe_securify_url();

    /* If it's a newbie, we want to possibly display a welcome
     * page (or a page explaining why they were forgotten!) */
    if (is_newbie) {
	char  *template;

        template = get_template_pathname("welcome");

        if (fn_exists(template, "r")) {
            /*hzdebug("printing \"%s\";", template);*/
	    print_template(template);
	    was_welcomed = 1;
        }

        my_free(template);
    }

    /* Validate shopper identity. validate_client(); */

    /* Call the pre-field.rules plugin hook. */
    poll_plugins("plugin_pre_validate", NULL);

    action  = my_strdup(get_var_as_string(DICT_SHOPPER, "ACTION"));
    item    = my_strdup(get_var_as_string(DICT_SHOPPER, "ITEM"));

    /* Get field rules, validate request. */
    validate_fields(action);

    /* Possible re-write multiple input values now that most of the
     * crucial accesses of the DICT_SHOPPER field are finished. */
    rewrite_multiple_input_values();

    /* Parse possible batch product input. */
    parse_batch_product_input();

    /* Remove all zero-quantity products from the selected list. */
    weed_selected();

    /* Give the merchant a chance to filter products invalid for
     * this shopper. Their API script should output a MSG if there
     * is a problem, thereby forcing Hazel to exit. */
    maybe_do_custom_cart_filter();

    /* Remove all zero-quantity products from the selected list
     * AGAIN after the custom cart filter had a chance. */
    weed_selected();

    if (was_welcomed) {
        ; /* don't route any actions right now */
    } else if (maybe_enforce_minmax_quantities(action)) {
	; /* Wrong quantities, die die die. */
    } else if (REQUIRE_REGISTRATION && maybe_nag()) {
	; /* unregistered shareware nag was triggered */
    } else {
	/* It's possible that DICT_SELECTED has products (added by cookie).  If so,
	 * we need to run tally_order() to get access to %HZT_ vars that otherwise
	 * would not be set. */
        tally_order_if_selected();

        Hazel_grab_HZML_hook("pre_action");

        if (poll_plugins("plugin_pre_action", NULL) == PLUGIN_HANDLED)
             ; /* a plugin handled the action */
        else
             route_action(action, item); /* Route and perform the requested action. */
    }

    /* Call the post-action plugin hook. */
    Hazel_grab_HZML_hook("post_action");
    poll_plugins("plugin_post_action", NULL);

    /* Set last successful ACTION, clearing if it's repeated. */
    if (strsame(get_var_as_string(DICT_SHOPPER, "LAST_ACTION"), action))
	set_dict_shopper_safe("LAST_ACTION", TYPE_STR, my_strdup(""));
    else if (strstr("VIEW|CHECKOUT|CONFIRM", action))
	set_dict_shopper_safe("LAST_ACTION", TYPE_STR, my_strdup(action));

    save_previous_non_hazel_referer();
    write_client();

    do_daily_tasks();

    my_exit(0);

    return 0;
}

int route_action(const char *action, const char *item)
{
    if (!*action) { /*  default action */
	char  *tmp_str = NULL, *path_info = NULL;

	if (maybe_redirect_to_insecure())
	    return 0;

	path_info = getenv("PATH_INFO");
	if (!path_info)
	    path_info = ""; /* Just as a convenience below. */

	if (*path_info && stribeg(path_info, "/pickups/")) {
	    char *r = NULL, *preid = NULL, *id = NULL;

	    /* Skip ahead to after "pickups/" to get the pickup-id bit. */
	    preid = path_info + 9;

	    /*hzdebug("preid = \"%s\";", preid);*/

	    /* Dup the pickup-id until the first slash. Ignore the actual
	     * filename; it's solely a courtesy to the user-agent. */
	    r = strchr(preid, '/');
	    if (r != NULL)
		id = strdupuntil(preid, r);
	    else
		id = my_strdup(preid);

	    /*hzdebug("id = \"%s\";", id); */

	    /* Pass to actionPICKUP with a redirect of FALSE, so that we
	     * don't enter an infinite redirection loop. */
	    set_dict_shopper_safe("ITEM", TYPE_STR, id);
	    actionPICKUP(FALSE);
	} else if (get_var_as_boolean(DICT_CONFIG, "SERVE_PATH_INFO") && 
	           Hazel_is_servable_path_info(path_info)) {
	    if (*path_info == '/')
		path_info++;

	    set_dict_shopper_safe("ACTION", TYPE_STR, my_strdup("SERVE"));
	    set_dict_shopper_safe("ITEM", TYPE_STR, my_strdup(path_info));
	    actionSERVE();
	} else {
	    tmp_str = get_var_as_string(DICT_CONFIG, "DEFAULT_ACTION");
	    if (strsame(tmp_str, "RETURN"))
		actionRETURN();
	    else
		actionHOME();
	}
    } else if (strbeg(action, "CL_")) {
	/* These are actions initiated from the command-line, for use
	 * by the HAM and other Hazel scripts. */
	if (!is_cmdline_action()) { /* no output */
	    ; /* no output */
        } else if (strsame(action, "CL_PRODUCTS")) {
            cl_dump_products(item);
        } else if (strsame(action, "CL_SHOPPER")) {
            cl_dump_shopper();
        } else if (strsame(action, "CL_NOTES")) {
            cl_dump_notes();
        } else if (strsame(action, "CL_TOTALS")) {
            cl_dump_totals();
        } else if (strsame(action, "CL_SELECTED")) {
            cl_dump_selected();
        } else if (strsame(action, "CL_CONFIG")) {
            cl_dump_config();
	} else if (strsame(action, "CL_RENDERP")) {
	    cl_render_page(item);
	} else if (strsame(action, "CL_RENDERT")) {
	    cl_render_template(item);
	} else if (strsame(action, "CL_NEWID")) {
	    /* Generate a new client-id, but don't write a user file
	     * to reserve it.  The calling program should do that, or
	     * otherwise get Hazel to do so. */
	     allocate_new_client(); /* CL_NEWID */
	     printf("CLIENT:%s%s", get_var_as_string(DICT_SHOPPER_RAW, "CLIENT"), MY_EOL);
        } else if (strsame(action, "CL_RUN_TESTS")) {
                cl_run_test_suite();
	} else {
	    ; /* no output */
	}

	exit(0); /* abort before writing anything */
    } else if (maybe_disallow_cmdline_action(action)) {
	cgidie("The action specified is not permitted via traditional CGI input methods.");
    } else if (maybe_perform_custom_action(action)) {
	 ; /* maybe output */
    } else if (strsame(action, "ERROR")) {
	char *fn = NULL, *duped = NULL, *msgid = NULL;

	set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, my_strdup(item));

	msgid = get_var_as_string(DICT_SHOPPER, "MSGID");
	if (!*msgid)
	     msgid = "ERROR";

	duped = my_strdup(item);
	speak_custom_message(msgid, "error", duped, TRUE, NULL);
	my_free(duped); /* done */

	/*fn = get_template_pathname("error");*/
	/*print_template(fn);*/
	/*my_free(fn);*/
    } else if (strsame(action, "MESSAGE") || strsame(action, "NOTE")) {
	cgimsg("%s", (char *)item); /* done */
    } else if (strsame(action, "RETURN_FRAMES") || 
	      (strsame(action, "RETURN") && strisame(item, "FRAMES"))) {
	if (maybe_redirect_to_insecure())
	    return 0; /* done */

	actionFRAMES();
    } else if (strsame(action, "BACK")) {
	actionBACK();
    } else if (strsame(action, "RETURN")) {
	if (get_var_as_boolean(DICT_CONFIG, "RETURN_BACK"))
	    actionBACK();
	else
	    actionRETURN();
    } else if (strsame(action, "HOME")) {
	if (maybe_redirect_to_insecure())
	    return 0;

	actionHOME();
    } else if (strsame(action, "SOURCE")) {
	actionSOURCE();
    } else if (strsame(action, "PICKUP")) {
	actionPICKUP(TRUE);
    } else if (strsame(action, "SERVE")) {
	if (maybe_redirect_to_insecure())
	    return 0;

	actionSERVE();
    } else if (strsame(action, "DETAIL")) {
	if (maybe_redirect_to_insecure())
	    return 0;

	actionDETAIL();
    } else if (stribeg(action, "SEARCH")) {
	if (maybe_redirect_to_insecure())
	    return 0;

	if (strlen(action) > 7)
	    set_dict_shopper_safe("ITEM", TYPE_STR, my_strdup(action+7));

	actionSEARCH();

	clear_previous_non_hazel_referer();
	history_add(my_strdup("search&item=again"));
    } else if (stribeg(action, "AISLE")) {
	if (maybe_redirect_to_insecure())
	    return 0;

	Hazel_action_aisle();

	clear_previous_non_hazel_referer();
	history_add(my_strdup("aisle_again"));
    } else if (strsame(action, "REDO")) {
	hzdeprec("deprecated: action=REDO; use specific action instead.");

	/* FIXME: Redo is good for error-recovery, but bad for the confirmation
	 * screen, as it can possibly lead to infinite loops. */

	actionCHECKOUT();
    } else if (stribeg(action, "ADD_QUIET")) {
	/* is this really necessary?  hmm, maybe in a link, ACTION=ADD_QUIET */
	set_var(DICT_CONFIG, "QUIET_ADD", TYPE_NUM, 1);

	actionADD();
    } else if (strsame(action, "ADD")) {
	char  *r = NULL;

	if (stribeg(item, "QUIET")) {
	    set_var(DICT_CONFIG, "QUIET_ADD", TYPE_NUM, 1);

	    /* if underscore is not in the string item then set ITEM to null */
	    if ((r = strchr(item, '_')) == NULL) {
		set_dict_shopper_safe("ITEM", TYPE_NULL, NULL);
	    } else { /* set ITEM to the everything after the underscore */
		set_dict_shopper_safe("ITEM", TYPE_STR, my_strdup(r+1));
	    }
	}

	actionADD();
    } else if (strsame(action, "SECURE")) {
	char  *last_action;
	char  *secure_href;

	if (!get_var_as_boolean(DICT_CONFIG, "HTTPS_ENABLED"))
	    cgidie("Sorry, but this catalog does not support \"secure\" mode.  The shopkeeper may enable secure mode by setting the <KBD>HTTPS_ENABLED</KBD> field in their <B><TT>hazel.config</TT></B> file to '1' and defining the \"secure\" URL.");

	last_action = get_var_as_string(DICT_CONFIG, "SECURE_ACTION");
	if (!(*last_action)) {
	    last_action = get_var_as_string(DICT_SHOPPER, "LAST_ACTION");
	    if (*last_action && !strsame(last_action, "SECURE")) {
		set_dict_shopper_safe("ACTION", TYPE_STR, my_strdup(last_action));
	    } else {
		last_action = "CHECKOUT";
	    }
	}

	set_dict_shopper_safe("SERVE_SECURE", TYPE_NUM, 1);
	secure_href = dupsprintf("%s=%s&serve_secure=1", get_var_as_string(DICT_URL, "ACTION_SECURE"), last_action);
	print_redirection(secure_href);

	/*status_line(301, secure_href);*/
	/*xprintf("");*/

	my_free(secure_href);
    } else if (strsame(action, "UPDATE")) {
	char  *last_action = NULL;

	last_action = get_var_as_string(DICT_SHOPPER, "LAST_ACTION");
	if (!(*last_action) || strword("UPDATE|REDO|SECURE", last_action))
	    last_action = "CHECKOUT";

	set_dict_shopper_safe("ACTION", TYPE_STR, my_strdup(last_action));

	revalidate_fields(last_action);

	route_action(last_action, "");
    } else if (strsame(action, "CLEAR") || strsame(action, "EMPTY")) {
	nuke_selected();

	speak_custom_message("CART_EMPTIED", "message", "Your cart has been emptied.", TRUE, NULL);
	/*actionVIEW();*/
    } else if (strsame(action, "NUKECART")) {
    /* 20061010 (meb): Use NUKECART if you want to empty the cart without
	 * returning anything to screen. For example, from an API script 
	 * during the FINISH action. */
	nuke_selected();
	return 0;
    } else if (strsame(action, "NUKESESS")) {
        /* 20061010 (meb): User NUKESESS if you want to brutally remove a 
         * user's session -- note hazelcookie(BURN_COOKIE) is NOT
         * called because we're not returning anything to the browser/user */
	delete_client_files();
	nuke_userfile_client_data();
	my_exit(0);
    } else if (strsame(action, "VIEW")) {
	actionVIEW();
    } else if (strsame(action, "LOGIN")) {
	actionLOGIN();
    } else if (strsame(action, "LOGOUT")) {
	actionLOGOUT();
    } else if (strsame(action, "BIRTH")) {
	actionBIRTH();
    } else if (strsame(action, "CHPASS")) {
	actionCHPASS();
    } else if (strsame(action, "CHECKOUT")) {
	if (maybe_redirect_to_secure())
	    return 0;

	actionCHECKOUT();
    } else if (strsame(action, "CONFIRM")) {
	if (maybe_redirect_to_secure())
	    return 0;

        actionCONFIRM();
    } else if (strbeg(action, "FINISH"))  {
        char  *restrictions = NULL;
        
        restrictions = get_var_as_string(DICT_CONFIG, "RESTRICT_COMPLETION");
        if (*restrictions && (striword(restrictions, action) == NULL))
            cgidie("You have used an invalid method to finish your order. Please return to the checkout screen and try again.");
        else if (strsame(action, "FINISH_CYBERCASH"))
            actionFINISH_CyberCash();
        else
            actionFINISH();
    } else if (strsame(action, "CLEANUP")) {
        int    total = 0, seconds = 0;
        
        /* Turn off timeout. */
        seconds = 0;
        set_alarm(&seconds);
        
        xprintf("<HTML>\r\n\r\n<HEAD>\r\n<TITLE>Cleanup</TITLE>\r\n</HEAD>\r\n\r\n<BODY>\r\n\r\n\r\n\r\n");
        xprintf("<UL>\r\n");
        
        total = purge_user_files();
        xprintf("<LI>Deleted %d stale user %s.</LI>\r\n", total, (total == 1) ? "file" : "files");
        
        total = purge_pickups();
        xprintf("<LI>Deleted %d expired or malformed %s from the pickups registry.</LI>\r\n", total, (total == 1) ? "record" : "records");
        
        total = purge_pending_orders();
        xprintf("<LI>Deleted %d stale pending order %s.</LI>\r\n", total, (total == 1) ? "file" : "files");
        
        total = purge_orders();
        if (total >= 0)
             xprintf("<LI>Deleted %d stale orders %s.</LI>\r\n", total, (total == 1) ? "file" : "files");
        else
             xprintf("<LI>No orders directory maintenance performed.</LI>\r\n");
        
        xprintf("</UL>\r\n");
        
        xprintf("</BODY></HTML>\r\n");
    } else if (strsame(action, "CACHEWIPE")) {
        int    total = 0, seconds = 0;
        
        /* Turn off timeout. */
        seconds = 0;
        set_alarm(&seconds);
        
        xprintf("<HTML>\r\n\r\n<HEAD>\r\n<TITLE>Cache Cleanup</TITLE>\r\n</HEAD>\r\n\r\n<BODY>\r\n\r\n\r\n\r\n");
        xprintf("<UL>\r\n");
        
        total = wipe_cache_files();
        xprintf("<LI>Deleted ALL cache files.  A total of %d cache %s.</LI>\r\n", total, (total == 1) ? "file" : "files");
        
        xprintf("</UL>\r\n");
        
        xprintf("</BODY></HTML>\r\n");
    } else if (strsame(action, "SHOWREG") || strsame(action, "YODA")) {
        actionSHOWREG();
    } else if (strsame(action, "VERSION")) {
        show_version(1);
    } else if (strsame(action, "FORGETME")) {
        forget_client();
        speak_custom_message("CLIENT_FORGOTTEN", "message", "You have been forgotten.", TRUE, NULL);
        my_exit(0);
    } else if (strisame(action, "DEBUG2")) {
        actionDEBUG();
        my_exit(0);
    } else if (strisame(action, "TEST")) {
        actionTEST();
    } else {
        cgidie("Hazel doesn't recognize \"%s\" as a valid action.  There is probably an error in the catalog's HTML.", action);
    }

    return 0;
}

/*******************************************************************/
/* Actions! ********************************************************/
/*******************************************************************/

void actionSERVE(void)
{
    char     *fn = NULL;
    char     *item = NULL, *page = NULL;
    char     *has_hash = NULL;

    item = get_var_as_string(DICT_SHOPPER, "ITEM");
    if (*item) {
	page = my_strdup(item);
    } else {
	item = get_var_as_string(DICT_SHOPPER, "PAGE");
	if (*item)
	    page = my_strdup(item);
	else if (*(item = get_var_as_string(DICT_CONFIG, "START_PAGE")))
	    page = my_strdup(item);
	else
	    cgidie404("No idea what page to serve. Specify a START_PAGE in your hazel.config file.");
    }

    if (strsame(page, "FRAMES")) {
	actionFRAMES();
	return;
    }

    if (!accept_template_filename(page))
	cgidie("Hazel will only serve HTML files within her document root.");

    has_hash = strchr(page, '#');

    if ((has_hash != NULL) && get_var_as_boolean(DICT_CONFIG, "REDIRECT_HASHES")) {
	char *href;

	href = dupsprintf("%s=serve&item=%s", get_var_as_string(DICT_URL, "ACTION"), page);
	print_redirection(href);

	my_free(href);
	my_free(page);

	return;
    }

    fn = get_servable_pathname(page);
    if (fn_exists(fn, "r")) {
	set_dict_shopper_safe("PAGE", TYPE_STR, my_strdup(page));
	print_template(fn);
    } else if (has_hash != NULL) {
	cgidie404("Failed to open \"%s\" for serving. This may be because the catalog owner has specified a hash symbol (#) in the page name.  He should turn on <KBD>REDIRECT_HASHES</KBD> in his <KBD>hazel.config</KBD> file if he wants to do this.", fn);
    } else {
	cgidie404("Failed to open \"%s\" for serving. Make sure it exists in the catalog's document root and is readable.", fn);
    }

    /* We have successfully served a requested page, so clear any non-Hazel
     * referer which might be used to handle a BACK action. */
    clear_previous_non_hazel_referer();
    history_add(dupsprintf("serve&item=%s", page));

    my_free(fn);
    my_free(page);
}

void actionSOURCE(void)
{
    char     *fn = NULL, *page = NULL;
    char      linebuff[MY_MAX_STRING+1];
    FILE     *fp = NULL;

    page = get_var_as_string(DICT_SHOPPER, "ITEM");

    if (!*page)
	cgidie404("No page specified for SOURCE action.");
    else if (!accept_template_filename(page))
	cgidie("Hazel will only serve HTML files within her document root.");

    fn = get_servable_pathname(page);
    if (!(fp = fopen(fn, "r")))
	cgidie404("Failed to view source of \"%s\".  Make sure it exists in the catalog's document root and is readable.", fn);

    my_free(fn);

    /* FIXME: This is bad. Should add contentType() function and use xprintf. */
    printf("Content-type: text/plain\r\n\r\n");

    while (my_fgets(linebuff, MY_MAX_STRING, fp)) {
	printf("%s", linebuff);
	fflush(stdout);
    }

    fclose(fp);
}

void actionFRAMES(void)
{
    char     *fn = NULL, *browser = NULL, *msie_frames = NULL;
    int       frames_behaviour = 0;

    browser     = get_var_as_string(DICT_SHOPPER, "BROWSER_ID");
    msie_frames = get_var_as_string(DICT_CONFIG, "MSIE_FRAMES");

    if ((strword(browser, "MSIE") == NULL) || !(*msie_frames))
	frames_behaviour = 1;
    else if (strisame(msie_frames, "disable"))
	frames_behaviour = 0;   /* proceed as if action = "RETURN" */
    else if (strisame(msie_frames, "custom"))
	frames_behaviour = 2;   /* serve frameset_msie, set frames mode */
    else if (strisame(msie_frames, "explain"))
	frames_behaviour = 3;   /* serve frameset_msie as an APOLOGY */
    else
	frames_behaviour = 1;   /* serve frameset, set frames mode (usual) */

    if  (frames_behaviour == 3) {
	fn = get_template_pathname("frameset_msie");
	print_template(fn);
	my_free(fn);
    } else if (frames_behaviour == 0) {
	actionRETURN();
    } else {
	set_dict_shopper_safe("FRAMES", TYPE_NUM, 1);

	window_target("HZ_FRAMESET");

	fn = get_template_pathname((frames_behaviour == 2) ? "frameset_msie" : "frameset");
	print_template(fn);
	my_free(fn);
    }

    return;
}

void actionHOME(void)
{
    char *start_page = NULL;

    start_page = my_strdup(get_var_as_string(DICT_CONFIG, "START_PAGE"));
    if (*start_page)
        set_dict_shopper_safe("ITEM", TYPE_STR, start_page);
    else /* try index.html */
        set_dict_shopper_safe("ITEM", TYPE_STR, "index.html");

    actionSERVE();
}

/*
 * This is a very rudimentary attempt at a more intelligent `RETURN'
 * action which will redirect to static pages. The problem with it
 * is that it will _always_ go back to the static referer if the
 * shopper ever entered through a static link. This is likely not
 * desired behaviour, since Hazel will have always been initially
 * entered from a static page.
 * 
 * What needs done is to save a field containing either the last
 * page served by Hazel or a URL (stribeg http) so that the shopper
 * is returned through Hazel if they eventually got `back on track'.
 * 
 * As stands, this should only be used with a catalog which will
 * never serve its pages through Hazel.
 */
void actionBACK(void)
{
    char  *referer = NULL, *histurl = NULL;

    referer = previous_non_hazel_referer();
    if (*referer)
	print_redirection(referer);

    histurl = history_fetch();
    if (histurl) {
	print_redirection(histurl);
	my_free(histurl);
    }

    actionRETURN();
}

void actionRETURN(void)
{
    char  *page = NULL;

    /* This bit of redirection belongs in its own routine somewhere. */
    if (maybe_redirect_to_insecure())
	return;

    page = get_var_as_string(DICT_SHOPPER, "PAGE");
    set_dict_shopper_safe("ITEM", TYPE_STR, my_strdup(page));

    actionSERVE();
}

void actionDETAIL(void)
{
    char *fn = NULL, *sku = NULL, *dtemplate = NULL;
    Var  *single = NULL, *proot = NULL;

    sku = get_var_as_string(DICT_SHOPPER, "ITEM");
    if (!*sku) { /* error if no SKUID */
        hzdebug("actionDETAIL: No SKUID entered");
        cgidie("No SKUID entered for product detail.");
    }

    if (*sku && !is_valid_skuid(sku)) { /* error if bad SKUID */
        hzdebug("actionDETAIL: Invalid SKUID [%s]", sku);
        cgidie("Invalid SKUID (\"%s\").", sku);
    }

    UPPERCASE(sku);

    /* DOUBLE-FREE DEBUGGING */
    hzdebugst("DOUBLE-FREE DEBUG: actionDETAIL ITEM = [%s]", sku);

    single = new_var(NULL);
    set_var(single, sku, TYPE_NULL);
    fill_products(single);
    nuke_var(single);

    proot = get_product_root(sku);
    if (proot == NULL) {
        if (!get_var_as_boolean(DICT_CONFIG, "DISABLE_DETAIL_404"))
            cgidie404("SKUID (\"%s\") not found.", sku);
        else {
            char *fn = NULL;
            set_var(DICT_HAZEL, "MISSING_PRODUCT", TYPE_STR, my_strdup(sku));
            fn = get_template_pathname("detail");
            print_template(fn);
            my_free(fn);
        }
    } else {
        current_product(proot);

        dtemplate = get_var_as_string(proot, "DTEMPLATE");
        if (*dtemplate) {
	    char  *id;

	    id = dupsprintf("custom/%s", dtemplate);
	    fn = get_template_pathname(id);
	    my_free(id);
        } else {
            fn = get_template_pathname("detail");
        }

        print_template(fn);
        my_free(fn);
    }

    clear_previous_non_hazel_referer();
    history_add(dupsprintf("detail&item=%s", sku));
}

void actionADD(void) {
    char    *tmp = NULL, *sku = NULL;
    long     q = 0, addq = 1, newq = 0;
    bool_t   frames = FALSE, quiet = FALSE;

    addq = get_var_as_integer(DICT_ARGS, "QUANTITY", 1);

    sku = UPPERCASE(get_var_as_string(DICT_SHOPPER, "ITEM"));
    if (*sku) {
	if (!is_valid_skuid(sku)) { /* error if bad SKUID */
	     hzdebug("actionADD: Invalid SKUID [%s]", sku);
	     cgidie("Invalid SKUID (\"%s\").", sku);
	}
	q = get_selected_quantity(sku);
	if (q <= 0)
	    set_selected_quantity(sku, newq = addq);
	else
	    set_selected_quantity(sku, newq = q + addq);
    }

    frames = (get_var_as_boolean(DICT_SHOPPER, "FRAMES")) && 
        (!strisame(get_var_as_string(DICT_CONFIG, "ADD_TARGET"), "DISABLE"));

    if (frames) {
	window_target("HZ_VIEW");
    } else {
	tmp = get_var_as_string(DICT_CONFIG, "QUIET_ADD");

	if (stribeg(tmp, "http://")) {
	    print_redirection(tmp);
	    return;
	} else if ((quiet = is_true(tmp))) {
	    print_no_content();
	    return;
	}
    }

    if (!frames && maybe_show_empty_cart())
	return;

    fill_products(DICT_SELECTED);
    tally_order(TRUE);

    if (frames) {
	char  *fn = NULL;

	fn = get_template_pathname("view_frame");
	print_template(fn);
	my_free(fn);
    } else if (get_var_as_boolean(DICT_CONFIG, "ENABLE_ADD_REDIRECT")) {
	char  *url = NULL;

	if (*sku)
	    url = dupsprintf("%s=view&PRODUCT_%s=%d", get_var_as_string(DICT_URL, "ACTION"), sku, newq);
	else
	    url = dupsprintf("%s=view", get_var_as_string(DICT_URL, "ACTION"));
	print_redirection(url);
    } else {
	char  *fn = NULL;

	fn = get_template_pathname("view");
	print_template(fn);
	my_free(fn);
    }
}

void actionVIEW(void)
{
    char *fn = NULL;

    if (my_stristr(window_target("HZ_CHECKOUT"), " _top"))
	set_dict_shopper_safe("FRAMES", TYPE_NUM, 0);

    if (maybe_show_empty_cart())
	return;

    fill_products(DICT_SELECTED);
    tally_order(TRUE);

    fn = get_template_pathname("view");
    print_template(fn);
    my_free(fn);
}

/*
 * Call a defined custom login script.  If it does not exist or
 * reports failure, die with that message.  Otherwise, assume
 * the login was a success and continue.
 */
void actionLOGIN(void)
{
    char *error_msg = NULL, *custom_action = NULL;

    if (poll_plugins("plugin_login", NULL) == PLUGIN_HANDLED)
	return;

    error_msg = (char *)do_custom_login();
    if (error_msg != NULL)
	croak_custom_message("LOGIN_FAILURE", "error", error_msg, TRUE, NULL);

    /* Quick hack to allow one to automatically proceed to CHECKOUT
     * if %HZM_LOGIN_ACTION is set to it. */
    custom_action = get_var_as_string(DICT_CONFIG, "LOGIN_ACTION");
    if (strisame(custom_action, "CHECKOUT")) {
	actionCHECKOUT();
	return;
    } else if (strisame(custom_action, "CONFIRM")) {
        actionCONFIRM();
        return;
    }

    /* Default action is to speak the custom LOGIN_SUCCESS message. */
    speak_custom_message("LOGIN_SUCCESS", "message", "Welcome back, %HZE_BILL_FNAME!", TRUE, NULL);
}

/*
 * Just a hook for the members plugin, or any other plugin which
 * supports a plugin_logout.
 */
void actionLOGOUT(void)
{
     if (poll_plugins("plugin_logout", NULL) != PLUGIN_HANDLED) {
	  forget_client();
	  speak_custom_message("LOGOUT_SUCCESS", "message",
		"You have been logged out.", TRUE, NULL);
     }

     /* 20020726: No longer forget the fucking client dammit. */
     /*my_exit(0);*/
}

/*
 * Call a defined custom birth script to create a new user.  If
 * it does not exist or reports failure, die with that message.
 * Otherwise, assume the login was a success and continue.
 */
void actionBIRTH(void)
{
    char *error_msg = NULL, *custom_action = NULL;

    if (poll_plugins("plugin_birth", NULL) == PLUGIN_HANDLED)
	return;

    error_msg = (char *)do_custom_birth();
    if (error_msg != NULL)
	croak_custom_message("BIRTH_FAILURE", "error", error_msg, TRUE, NULL);


    /* Quick hack to allow one to automatically proceed to CHECKOUT
     * if %HZM_LOGIN_ACTION is set to it. */
    custom_action = get_var_as_string(DICT_CONFIG, "BIRTH_ACTION");
    if (strisame(custom_action, "CHECKOUT")) {
	actionCHECKOUT();
	return;
    }

    /* Default action is to speak the custom LOGIN_SUCCESS message. */
    speak_custom_message("BIRTH_SUCCESS", "message", "Thanks for joining!  You will receive an e-mail momentarily with your login and password information.", TRUE, NULL);
}

/* 
 * Call a defined custom birth script to change a user's password.
 * If it does not exist or reports failure, die with that message.
 * Otherwise, assume the password was changed and continue.
 */
void actionCHPASS(void)
{
    char *error_msg = NULL, *custom_action = NULL;

    /** Call a defined custom birth script to change a user's password.
	If it does not exist or reports failure, die with that message.
	Otherwise, assume the password was changed and continue.
    */

    if (poll_plugins("plugin_chpass", NULL) == PLUGIN_HANDLED)
	return;

    error_msg = (char *)do_custom_chpass();
    if (error_msg != NULL)
	croak_custom_message("CHPASS_FAILURE", "error", error_msg, TRUE, NULL);

    /* Quick hack to allow one to automatically proceed to CHECKOUT
     * if %HZM_CHPASS_ACTION is set to it. */
    custom_action = get_var_as_string(DICT_CONFIG, "CHPASS_ACTION");
    if (strisame(custom_action, "CHECKOUT")) {
	actionCHECKOUT();
	return;
    }

    /* Default action is to speak the custom CHPASS_SUCCESS message. */
    speak_custom_message("CHPASS_SUCCESS", "message", 
	"Your password has been changed.", TRUE, NULL);
}

void actionCHECKOUT(void)
{
    char    *fn = NULL;
    char    *why = NULL;

    /********************************************************************/
    /***** Don't allow any checkout actions without a CHECKOUT key. *****/
    /********************************************************************/
    if ((why = registration_failed(REG_CHECKOUT)))
	cgidie("%s", why);

    if (my_stristr(window_target("HZ_CHECKOUT"), " _top"))
	set_dict_shopper_safe("FRAMES", TYPE_NUM, 0);

    if (maybe_show_empty_cart())
	return;

    fill_products(DICT_SELECTED);
    tally_order(TRUE);

    if (maybe_show_cheap_cart())
	return;

    fn = get_template_pathname("checkout");
    print_template(fn);
    my_free(fn);
}

void actionCONFIRM(void)
{
    char    *fn = NULL, *pm = NULL, *script_name = NULL;
    char    *why = NULL;

    /********************************************************************/
    /***** Don't allow any checkout actions without a CHECKOUT key. *****/
    /********************************************************************/
    if ((why = registration_failed(REG_CHECKOUT)))
        cgidie("%s", why);

    if (my_stristr(window_target("HZ_CHECKOUT"), " _top"))
        set_dict_shopper_safe("FRAMES", TYPE_NUM, 0);

    if (maybe_show_empty_cart())
        return;

    fill_products(DICT_SELECTED);
    tally_order(TRUE);

    if (maybe_show_cheap_cart())
        return;

    if (enforce_minmax_quantities())
        return;

    Hazel_grab_HZML_hook("confirm");

    script_name = get_var_as_string(DICT_CONFIG, "MY_CONFIRM");
    if (*script_name)
        do_api_script(script_name);

    maybe_refuse_bogus_email_domain();

    maybe_set_order_id();

    pm = get_var_as_string(DICT_SHOPPER, "PAYMENT_METHOD");
    if (!(*pm)) {
        cgidie("You did not specify a payment method.  Please go back and choose one.");

        return;
    } else {
        char  *tmp_str = NULL;
        
        tmp_str = dupsprintf("payment/%s.html", pm);
        fn = get_template_pathname(tmp_str);
        my_free(tmp_str);
    }

    /* Save the pending order in case we lose it during the payment process. */
    save_pending_order();

    print_template(fn);
    my_free(fn);
}

void actionFINISH(void)
{
    finish_order();
}

/********************************************************************/
/** The following actions handle redirection from external          */
/** scripts which process alternate payment methods. PAYMENT_METHOD */
/** should exist in the user's data file, and will be used by the   */
/** standard finish_order() to derive substitutions for the         */
/** templates.                                                      */
/********************************************************************/

void actionFINISH_CyberCash(void)
{
    if (!is_cmdline_action()) {
	/* should probably die instead */
	actionCHECKOUT();
	return;
    }

    finish_order();
}

void actionPICKUP(bool_t redirect)
{
    Pickup  *pu = NULL;
    char    *id = NULL;
    int      result = 0, seconds = 0;

    /* Unset the alarm so the download doesn't timeout! */
    seconds = 0;
    set_alarm(&seconds);

    /* Don't die if user doesn't have a valid softgood key.
    if (!verify_softgoods_key(NULL))
	cgidie("This catalog does not have a valid softgoods key, and thus does not support the PICKUP action.");
    */

    id = get_var_as_string(DICT_SHOPPER, "ITEM");
    if (!*id)
	croak_custom_message("PICKUP_MISSING_ID", "error", "No file-id was given for the pickup.  You should use the URL given to you in your order confirmation e-mail.", TRUE, NULL);

    pu = verify_pickup(id);
    if (pu == NULL)
	croak_custom_message("PICKUP_INVALID_ID", "error", "The file-id \"%id\" is not available for pickup.  You may have mistyped it, or it may have expired.  Be sure to use the URL exactly as it appeared in your e-mail.  Please call customer support at %HZM_STORE_PHONE if you are having problems downloading ordered merchandise.", TRUE, "%id", id, NULL);

    if (!fn_safe(pu->fn))
	croak_custom_message("PICKUP_CORRUPT_ID", "error", "The filename requested (\"%fn\") contains information which places it outside of the softgoods directory.  Contact the merchant at %HZM_STORE_EMAIL to report this error.", TRUE, "%fn", pu->fn, NULL);

    /* If `redirect' is true, redirect to a URL where the pickup-id and
     * actual filename will be extracted from PATH_INFO.  This should avoid
     * problems with some browsers (MSIE) which ask the shopper to download
     * the file rather than display it. */
    if (redirect && !get_var_as_boolean(DICT_CONFIG, "DISABLE_PICKUP_REDIRECT")) {
	char *url;

	url  = dupsprintf("%s/pickups/%s/%s", get_var_as_string(DICT_URL, "MAIN_NONSECURE"), id, pu->fn);
	print_redirection(url);

	return;
    }

    result = pickup_file(pu->fn, pu->is_inline);
    if (result == -2)
	croak_custom_message("PICKUP_SIZE_FAILED", "error", "Failed to determine the size of \"%fn\".  It should exist as a readable file in the merchant's softgoods directory.  Contact the merchant at %HZM_STORE_EMAIL to report this error.", TRUE, "%fn", pu->fn, NULL);
    else if (result < 0)
	croak_custom_message("PICKUP_OPEN_FAILED", "error", "Failed to open \"%fn\".  It should exist as a readable file in the merchant's softgoods directory.  Contact the merchant at %HZM_STORE_EMAIL to report this error.", TRUE, "%fn", pu->fn, NULL);

    free_pickup(pu);

    /* purge expired pickups */
    purge_pickups();

    /* quit without writing user files */
    my_exit(0);
}

/*******************************************************************/
/***** Misc. Functions *********************************************/
/*******************************************************************/

/*
 * This can be called at any time, triggering actual enforcement
 * only if the merchant has specified particular actions at which
 * to check quantities.  Quantities are _always_ checked at the
 * confirm and finish stages.
 */
bool_t maybe_enforce_minmax_quantities(const char *action)
{
    char *tmp_str = NULL;

    tmp_str = get_var_as_string(DICT_CONFIG, "MINMAX_ACTIONS");
    if (!*tmp_str)
	return FALSE;

    /*hzdebug("tmp_str = \"%s\"; action = \"%s\";", tmp_str, action);*/

    if (!striword(tmp_str, action))
	return FALSE;

    /*hzdebug("enforcing...");*/

    return enforce_minmax_quantities();
}

bool_t enforce_minmax_quantities(void)
{
    Var      *p = NULL, *product = NULL;
    int       nowq = 0, minq = 0, maxq = 0;
    char     *msg_str = NULL;
    Stream   *minmsg = NULL, *maxmsg = NULL;

    /*hzdebug("hazel.c:enforce_minmax_quantities filling products");*/
    fill_products(DICT_SELECTED);

    for (p = DICT_SELECTED->next; p != NULL; p = p->next) {
	product = get_product_root(p->name);
	if (product == NULL)
	    continue;

	nowq = get_selected_quantity(p->name);
	minq = get_var_as_integer(product, "MINQ", -1);
	maxq = get_var_as_integer(product, "MAXQ", -1);

	/*hzdebug("skuid = \"%s\"; nowq = %d; minq = %d; maxq = %d;", var_name(p), nowq, minq, maxq);*/

	/* Set to 0 or -1 (unset default) for no minimum quantity. */
	if (nowq < minq) {
	    if (minmsg != NULL)
		stream_add_string(minmsg, ", ");
	    else
		minmsg = new_stream(0);

	    current_product(product);
	    stream_add_string(minmsg, cook_custom_message("MINQ_ELEMENT", "%HZI_NAME (min. %HZI_MINQ)", TRUE, NULL));

	    set_selected_quantity(p->name, minq);
	} else if ((maxq >= 0) && (nowq > maxq)) {
	    if (maxmsg != NULL)
		stream_add_string(maxmsg, ", ");
	    else
		maxmsg = new_stream(0);

	    current_product(product);
	    stream_add_string(maxmsg, cook_custom_message("MAXQ_ELEMENT", "%HZI_NAME (max. %HZI_MAXQ)", TRUE, NULL));
	    set_selected_quantity(p->name, maxq);
	}
    }

    if (minmsg != NULL) {
	msg_str = empty_stream(minmsg);
	speak_custom_message("MINQ_MESSAGE", "error", "A minimum quantity (indicated in parentheses) is required for the following items: %f.  Quantities for those items have been increased to meet the required minimum.", FALSE, "%f", msg_str, NULL);
	my_free(msg_str);
    } else if (maxmsg != NULL) {
	msg_str = empty_stream(maxmsg);
	speak_custom_message("MAXQ_MESSAGE", "error", "You may order no more than the parenthetical quantity for the following items: %f.  Quantities for those items have been decreased to fall within the allowed range.", FALSE, "%f", msg_str, NULL);
	my_free(msg_str);
    } else {
	return FALSE;
    }

    return TRUE;
}

void show_version(int web)
{
    extern char *build_date, *build_time;

    if (web)
	printf("Content-type: text/plain\r\n\r\n");

    printf("Hazel %s%s\r\n", HAZEL_VERSION, FEATURES);
    printf("\tBuilt %s %s on %s\r\n", build_date, build_time, HOSTTYPE);
    printf("\t%s <%s>\r\n", HAZEL_COPYRIGHT, HAZEL_COPYRIGHT_URL);

    my_exit(0);
}

/*
 * Show empty cart message if cart is empty.
 *
 * Return TRUE if cart is empty, return FALSE if cart is not empty.
 */
bool_t maybe_show_empty_cart(void)
{
    char  *fn = NULL;

    /* if cart not empty, return FALSE */
    if (DICT_SELECTED->next != NULL)
	return FALSE;

    fn = get_template_pathname("empty");
    if (fn_exists(fn, "r"))
	print_template(fn);
    else
	speak_custom_message("EMPTY", "message", "Your shopping cart is empty.", TRUE, NULL);
    my_free(fn);

    return TRUE;
}

bool_t maybe_show_cheap_cart(void)
{
    double  min_order = 0.00, max_order = 0.00, subtotal = 0.00;

    min_order = get_var_as_float(DICT_CONFIG, "MINIMUM_ORDER", 0.0);
    max_order = get_var_as_float(DICT_CONFIG, "MAXIMUM_ORDER", 0.0);

    tally_order(FALSE);
    subtotal = get_var_as_float(DICT_TOTALS, "SUBTOTAL", 0.0);

    /* Die if the order is less than %HZM_MINIMUM_ORDER, or greater
     * than %HZM_MAXIMUM_ORDER. */
    if (min_order && (subtotal < min_order)) {
	croak_custom_message("MINORDER", "error", "Sorry, but we require a minimum order of $%HZM_MINIMUM_ORDER.", TRUE, NULL);
    } else if (max_order && (subtotal > max_order)) {
	croak_custom_message("MAXORDER", "error", "Sorry, but we don't allow online orders over $%HZM_MAXIMUM_ORDER. Remove some items from your cart, or call us at %HZM_STORE_PHONE to complete your order.", TRUE, NULL);
    }

    return FALSE;
}

void finish_order(void)
{
    char    *fn = NULL;
    char    *to_field = NULL, *shopper_email = NULL;
    char    *why = NULL;

    /******************************************************************/
    /***** Don't allow an order to finish without a CHECKOUT key. *****/
    /******************************************************************/
    if ((why = registration_failed(REG_CHECKOUT)))
	cgidie("%s", why);

    /***************/
    /***** WUI *****/
    /***************/

    /* Make it expire in two hours so the user can printout */
    /* a receipt, view the source, etc. */
    set_var(DICT_CONFIG, "HTTP_EXPIRES", TYPE_INT,
	    get_var_as_integer(DICT_CONFIG, "HTTP_RECEIPT_EXPIRES", 300));

    /* Maybe pop us out of frames. */
    if (my_stristr(window_target("HZ_CHECKOUT"), " _top"))
	set_dict_shopper_safe("FRAMES", TYPE_NUM, 0);

    /*************************/
    /***** SANITY CHECKS *****/
    /*************************/

    if (get_var_as_boolean(DICT_CONFIG, "LOCKED_FINISH")) {
      Var  *p;

      /* If the finish action is `locked' in this way, we nuke the cart  */
      /* and set only those products explicitly passed during the finish */
      /* action.  This to prevent client-id collisions from adding other */
      /* items to an order while someone else is checking out. */

      nuke_selected();

      for (p = DICT_INPUT->next; p; p = p->next)
          if (stribeg(p->name, "FINAL_PRODUCT_"))
              set_selected_quantity(p->name+14, var_as_integer(p, 0));
    }

    /***** Set an order-id if one doesn't exist. *****/
    maybe_set_order_id();

    /***** Save the pending order here in case of validation error. *****/
    save_pending_order();

    /***** Will redirect to error page if required field is missing. *****/
    revalidate_fields("CONFIRM");

    fill_products(DICT_SELECTED);
    tally_order(FALSE);

    if (maybe_show_empty_cart())
	return;

    if (maybe_show_cheap_cart())
	return;

    if (enforce_minmax_quantities())
	return;

    /***** Possibly call a custom finish script. *****/
    do_custom_finish();

    /***** Ready any softgoods for pickup. *****/
    initialize_pickups();

    /***** Save the final invoice. *****/
    save_invoice();

    /******************/
    /***** THANKS *****/
    /******************/

    /* ALWAYS_KEEP_SESSION will allow cookie & userfile to hang around after the FINISH */
    if (!get_var_as_boolean(DICT_CONFIG, "ALWAYS_KEEP_SESSION")) {
       maybe_burn_cookie();
    }

    fn = get_template_pathname("receipt");
    print_template(fn);
    my_free(fn);

    /*******************/
    /***** CLEANUP *****/
    /*******************/

    redeem_coupons();

    /* ALWAYS_KEEP_SESSION will allow cookie & userfile to hang around after the FINISH */
    if (!get_var_as_boolean(DICT_CONFIG, "ALWAYS_KEEP_SESSION")) {
       maybe_delete_client();
    }

    /*****************/
    /***** EMAIL *****/
    /*****************/

    shopper_email = get_var_as_string(DICT_SHOPPER, "BILL_EMAIL");

    to_field = get_var_as_string(DICT_CONFIG, "ORDER_RECIPIENTS");
    if (*to_field) {
        fn = get_template_pathname("store_invoice.txt");
        mail_invoice(fn, to_field, shopper_email, TRUE);
        my_free(fn);
    }

    /* Save the client e-mail for last, as it is most prone to dying. */

    if (get_var_as_boolean(DICT_CONFIG, "MAIL_SHOPPER") && (*shopper_email)) {
        fn = get_template_pathname("shopper_invoice.txt");
        mail_invoice(fn, shopper_email, get_var_as_string(DICT_CONFIG, "STORE_EMAIL"), FALSE);
        my_free(fn);
    }

    my_exit(0);
}

void actionMAILTO(void)
{
    FILE *fp = NULL;
    Text *rendered = NULL;
    char *e_template = NULL;
    char *f_template = NULL;
    char *f_filename = NULL;
    char *w_template = NULL;
    char *fn = NULL;

    e_template = get_var_as_string(DICT_ARGS, "EMAIL_TEMPLATE");
    f_template = get_var_as_string(DICT_ARGS, "FILE_TEMPLATE");
    f_filename = get_var_as_string(DICT_ARGS, "FILE_FILENAME");
    w_template = get_var_as_string(DICT_ARGS, "WEB_TEMPLATE");

    /******************************************/
    /***** append to a local file *************/
    /******************************************/

    fn = get_template_pathname(f_template);
    rendered = render_HZML_Invoice(fn);
    my_free(fn);

    if (!(fp = fopen(f_filename, "a")))
	cgidie("Failed to open order file (%s) for appending.", f_filename);

    text_fprint(fp, rendered);
    free_text(rendered);

    fclose(fp);
    fn_protect(f_filename);

    /******************************************/
    /***** e-mail a template ******************/
    /******************************************/

    return;
}

int do_custom_finish(void)
{
    char        *scripts = NULL;
    Text        *words = NULL;
    TextString  *ts = NULL;
    int          result = 0, result_total = 0;

    if (poll_plugins("plugin_order_finished", NULL) == PLUGIN_HANDLED)
	return 1;

    if (custom_order_finished() == CUSTOM_HANDLED)
	return 1;

    if (Hazel_grab_HZML_hook("finish"))
        result_total++;

    scripts = get_var_as_string(DICT_CONFIG, "MY_FINISH");
    if (!*scripts)
        return 0;

    words = to_words(scripts, ';');

    for (ts = words->first; ts != NULL; ts = ts->next) {
        result = do_api_script(ts->v);
        if (result)
            hzerror("error: failed to run %s", ts->v);

        result_total += result;
    }

    free_text(words);

    /* FIXME: If the "finish" is critical, a silent failure is going to be
     * bad for the shopkeeper, but throwing a "Something's Wrong" error 
     * template might spook the shopper.  Hrm... */
    return !result_total;
}

int maybe_do_custom_cart_filter(void)
{
    char  *action = NULL, *OK_actions = NULL;

    action = get_var_as_string(DICT_SHOPPER, "ACTION");
    OK_actions = get_var_as_string(DICT_CONFIG, "MY_FILTER_CART_ACTIONS");

    if (stribeg(action, "finish") || striword("view;checkout;confirm", action))
	; /* Always call on checkout actions. */
    else if (*OK_actions && !striword(OK_actions, action))
	return FALSE;

    do_custom_cart_filter();

    return TRUE;
}

int do_custom_cart_filter(void)
{
    char  *script_name = NULL;
    int    result = 0;

    if (poll_plugins("plugin_filter_cart", NULL) == PLUGIN_HANDLED)
	return 1;

    /* Load data for at least all products selected. */
    fill_products(DICT_SELECTED);

    Hazel_grab_HZML_hook("filter_cart");

    script_name = get_var_as_string(DICT_CONFIG, "MY_FILTER_CART");
    if (!script_name || !*script_name)
	return 0;

    result = do_api_script(script_name);

    return !result;
}

/*
 * Attempt to run the MY_WELCOME script specified in the hazel.config
 * file. The meaningful behaviour is to load existing user data
 * (A client-id will have already been assigned.)
 * 
 * Return value is ignored.
 */
int do_custom_welcome(void)
{
    char  *script_name = NULL;
    int    result = 0;

    if (poll_plugins("plugin_welcome", NULL) == PLUGIN_HANDLED)
	return 1;

    Hazel_grab_HZML_hook("welcome");

    script_name = get_var_as_string(DICT_CONFIG, "MY_WELCOME");
    if (!*script_name)
	 return result;

    result = do_api_script(script_name);
    if (result)
	hzerror("error: failed to run MY_WELCOME script %s", script_name);

    return !result;
}

/*
 * Attempt to run the MY_LOGIN script specified in the hazel.config
 * file.  Its primary behaviour is to assign an %HZE_CLIENT id
 * when all other methods of identifying the client have failed.
 * 
 * Return an explanation for a failed login if %HZH_LOGIN_FAILED is set, 
 * else, return NULL.
 */
const char *do_custom_login(void)
{
    char  *script_name = NULL, *error_msg = NULL;
    int    result = 0;

    if (!Hazel_grab_HZML_hook("login")) {
        script_name = get_var_as_string(DICT_CONFIG, "MY_LOGIN");
        if (!*script_name)
             return "Sorry, but this catalog does not support logins.";
        
        result = do_api_script(script_name);
        if (result) {
             hzerror("error: failed to run MY_LOGIN script %s", script_name);
        
             return "Failed to run customer login script.";
        }
    }

    /* Check for failure message from the login script.  This could
     * explain that the supplied username does not exist, is expired,
     * the password was incorrect, etc. */
    error_msg = get_var_as_string(DICT_HAZEL, "LOGIN_FAILED");
    if (*error_msg)
	    return error_msg;

    return NULL;
}

/*
 * Attempt to run the MY_BIRTH script specified in the hazel.config
 * file. It will create a user, assigning a password as desired,
 * and e-mail the customer with details.
 * 
 * Return an explanation for a failed creation if %HZH_BIRTH_FAILED is set, 
 * else, return NULL.
 */
const char *do_custom_birth(void)
{
    char  *script_name = NULL, *error_msg = NULL;

    if (!Hazel_grab_HZML_hook("birth")) {
	 script_name = get_var_as_string(DICT_CONFIG, "MY_BIRTH");
	 if (!*script_name)
	      return "Blank MY_BIRTH variable.";

	 if (do_api_script(script_name)) {
	      hzerror("error: failed to run MY_BIRTH script %s", script_name);
	      return "Failed to run customer birthing script.";
	 }
    }

    /* Check for failure message from the login script.  This could
     * explain that the supplied username already exists, the given
     * passwords do not match, etc. */
    error_msg = get_var_as_string(DICT_HAZEL, "BIRTH_FAILED");
    if (*error_msg)
	return error_msg;

    return NULL;
}

/*
 * Attempt to run the MY_CHPASS script specified in the hazel.config
 * file.  It should change a user's password, and e-mail the customer
 * with details.
 * 
 * return an explanation for a failed action if %HZH_CHPASS_FAILED is set, 
 * else, return NULL.
 */
const char *do_custom_chpass(void)
{
    char  *script_name = NULL, *error_msg = NULL;

    if (!Hazel_grab_HZML_hook("chpass")) {
        script_name = get_var_as_string(DICT_CONFIG, "MY_CHPASS");
        if (!*script_name)
             return "Blank MY_CHPASS variable.";
        
        if (do_api_script(script_name)) {
             hzerror("error: failed to run MY_CHPASS script %s", script_name);
             return "Failed to run password change script.";
        }
    }

    /* Check for failure message from the chpass script.  This should
     * explain the error and provide a way for shopper to recover.
     * passwords do not match, etc. */
    error_msg = get_var_as_string(DICT_HAZEL, "CHPASS_FAILED");
    if (*error_msg)
        return error_msg;

    return NULL;
}

/* 20130924 (meb): removed all traces of the last file from do_daily_tasks().
                   It was not being used at all                                   */
void do_daily_tasks(void)
{
    char    *script_name = NULL;
    int      seconds = 0;

    seconds = 0;
    set_alarm(&seconds);

    /* Only purge users automatically if this is defined. Don't define this on busy sites as it
     * will bring a site to its knees once user_reap_threshold is reached.  Instead, run CLEANUP
     * action periodically */
    if (get_var_as_boolean(DICT_CONFIG, "AUTO_PURGE_USERS")) {
        purge_user_files();
    }

    purge_pickups();
    purge_pending_orders();
    purge_orders();

    Hazel_grab_HZML_hook("daily");

    script_name = get_var_as_string(DICT_CONFIG, "MY_DAILY");
    if (*script_name) do_api_script(script_name);
}

bool_t maybe_disallow_cmdline_action(const char *action)
{
    /*hzerror("action = \"%s\"; HAZEL_ARGC = %d; CMDLINE_ACTIONS = \"%s\"; is_cmdline_action() = %s;", action, get_var_as_integer(DICT_HAZEL, "HAZEL_ARGC", 0), get_var_as_string(DICT_CONFIG, "CMDLINE_ACTIONS"), is_cmdline_action() ? "TRUE" : "FALSE"); */

    /* If the action isn't restricted to command line calls,
     * avoid all checks and allow it to proceed. */
    if (!striword(get_var_as_string(DICT_CONFIG, "CMDLINE_ACTIONS"), action))
	return FALSE;

    /* The action is restricted, check if it came from the command line. */
    if (is_cmdline_action())
	return FALSE;  /* command line, don't abort */

    return TRUE; /* not command line call, ABORT! */
}

bool_t maybe_refuse_bogus_email_domain(void)
{
    char         *email = NULL, *hosts = NULL, *email_host = NULL;
    TextString   *ts = NULL;
    Text         *words = NULL;

    hosts = get_var_as_string(DICT_CONFIG, "BOGUS_EMAIL_DOMAINS");
    if (!*hosts) /* merchant doesn't want this checked */
	return FALSE;

    email = get_var_as_string(DICT_SHOPPER, "BILL_EMAIL");
    if (!*email) /* no email? no problem! */
	return FALSE;

    email_host = strchr(email, '@');
    if (email_host == NULL) /* this should have been refused already */
	return FALSE;
    email_host++;

    words = to_words(hosts, ';');

    for (ts = words->first; ts != NULL; ts = ts->next) {
	if (striend(email_host, ts->v))
	    cgidie("%s", cook_custom_message("BOGUS_EMAIL_DOMAIN", "Due to the number of fraudulent orders from %d, we no longer accept orders from that domain.  Please call us at %HZM_STORE_PHONE to complete your order.", TRUE, "%d", ts->v, NULL));
    }

    free_text(words);

    return FALSE;
}

/* 
 * Please only run this BEFORE route_action(). Its purpose is to check if we have selected products
 * in our cart, and if so, to run tally_order() so totals (%HZT_ vars) are set or updated. This is
 * important because a cookie or some HZML in header.rules may have updated the selected items.
 * But we don't want to unnecessarily run tally_order() multiple times and potentially mess with final 
 * tallies of discounts, tax, surcharges, etc.  So, this will only force a tally_order() run when
 * action in (ADD|VIEW|CHECKOUT|CL_TOTALS).
 */
void tally_order_if_selected(void)
{
    char *action = NULL;

    if (DICT_SELECTED->next) {
	action = get_var_as_string(DICT_SHOPPER, "ACTION");
	if (strstr("ADD|VIEW|CHECKOUT|CL_TOTALS", action))
	    tally_order(TRUE);
        /* Write client if we have products whether tally_order() runs here or not */
        write_client();
    }
}

int test_db_format(void)
{
    Text         *hzml = NULL;
    TextString   *line = NULL;
    char          delim = ';';
    char         *fn = NULL, *p = NULL, *q = NULL, *fname = NULL, *fval = NULL;
    int           size = 0;

    /*printf("Content-type: text/plain\r\n\r\n");*/

    fn = get_template_pathname("db_order.txt");
    /*hzml = render_HZML_File(fn);*/
    hzml = get_possibly_HZMLified_Rules(fn, TRUE);

    if (hzml == NULL) {
	hzerror("couldn't load template %s", fn);
	my_exit(1);
    }

    for (line = hzml->first; line != NULL; line = line->next) {
	hzerror(line->v);

	trimr_ws(line->v);

	if (!*line->v)
	    continue;

	p = strchr(line->v, delim);
	if (p == NULL)
	    continue;

	q = strchr(p+1, delim);
	if (q == NULL)
	    continue;

	fname = strdupuntil(line->v, p);
	size = atoi(p+1);
	fval = my_strdup(q+1);

	/*printf("fieldname = \"%s\"; size = %d; fieldvalue = \"%s\";\r\n", fname, size, fval);*/

	my_free(fname);
	my_free(fval);
    }

    free_text(hzml);

    return 1;
}

void parse_batch_product_input(void)
{
    Var   *p = NULL;
    char  *pkey = NULL, *bindex = NULL, *qkey = NULL, *qstr = NULL;
    char  *skuid = NULL;
    int    q = 0;

    /* Loop through all INPUT fields, saving batch products
     * to the selected structure with their proper batch quantities. */
    for (p = DICT_INPUT->next; p != NULL; p = p->next) {
	pkey = (char *)var_name(p);

	if (!stribeg(pkey, "BATCH_PRODUCT_"))
	    continue;

	/* Advance to the index part, uppercase even though it
	 * should  have been set uppercase when written. */
	bindex = UPPERCASE(pkey + 14);

	/* Ignore an empty `BATCH_PRODUCT_' field. */
	if (!*bindex)
	    continue;

	/* Get the SKUID for this index, skipping if empty. */
	skuid = var_as_string(p);
	if (!*skuid)
	    continue;

	/* Canonicalize it as uppercase. */
	UPPERCASE(skuid);

	/* Build the quantity key from the skuid above. */
	qkey = dupsprintf("BATCH_QUANTITY_%s", bindex);

	/* If no corresponding BATCH_QUANTITY field was sent, add the item
	 * with a quantity of 1.  Otherwise, add the quantity specified by
	 * that field iff it is non-negative.  Else, do nothing. */
        qstr = get_var_as_string(DICT_INPUT, qkey);
        if (!*qstr)
            set_selected_quantity(skuid, 1);
        else if ((q = parse_passed_product_quantity(skuid, qstr)) >= 0)
            set_selected_quantity(skuid, q);


        /* Free the constructed quantity key. */
	my_free(qkey);
    }

    return;
}

void cl_dump_products(const char *src)
{
    Var        *products = NULL;
    Var        *p = NULL, *q = NULL, *r = NULL;
    Text       *words = NULL;
    TextString *ts = NULL;

    /* disable all web-based output */
    xprintf(NULL);

    products = new_var(NULL);

    words = to_words(src, ';');

    for (ts = words->first; ts != NULL; ts = ts->next)
	set_var(products, ts->v, TYPE_NULL);

    free_text(words);

    fill_products(products);

    for (p = products->next; p != NULL; p = p->next) {
	r = get_product_root(var_name(p));
	if (r == NULL)
	    continue;

	printf("SKUID:%s\r\n", var_as_string(r));
	for (q = r; q != NULL; q = q->next) {
	    if (strsame(var_name(q), "SKUID"))
		continue;
	    printf("%s:%s\r\n", var_name(q), var_as_string(q));
	}
    }

    nuke_var(products);
}

void cl_dump_shopper(void)
{
    Var        *v = NULL;

    /* disable all web-based output */
    xprintf(NULL);

    /* print out all shopper (raw) vars */
    for (v = DICT_SHOPPER_RAW->next; v; v = v->next) {
        printf("%s:%s%s", var_name(v), var_as_string(v), MY_EOL);
    }
}

void cl_dump_notes(void)
{
    Var        *v = NULL;

    /* disable all web-based output */
    xprintf(NULL);

    /* print out all notes vars */
    for (v = DICT_NOTES->next; v; v = v->next) {
        printf("%s%s", var_as_string(v), MY_EOL);
    }
}

void cl_dump_totals(void)
{
    Var        *v = NULL;

    /* disable all web-based output */
    xprintf(NULL);

    /* print out all totals vars */
    for (v = DICT_TOTALS->next; v; v = v->next) {
        printf("%s:%s%s", var_name(v), var_as_string(v), MY_EOL);
    }
}

void cl_dump_selected(void)
{
    Var        *v = NULL;

    /* disable all web-based output */
    xprintf(NULL);

    /* print out all cart vars */
    for (v = DICT_SELECTED->next; v; v = v->next) {
        printf("%s:%s%s", var_name(v), var_as_string(v), MY_EOL);
    }
}

void cl_dump_config(void)
{
    Var        *v = NULL;

    /* disable all web-based output */
    xprintf(NULL);

    /* print out all config vars */
    for (v = DICT_CONFIG->next; v; v = v->next) {
        printf("%s:%s%s", var_name(v), var_as_string(v), MY_EOL);
    }
}

void cl_render_page(const char *page)
{
    char  *fn = NULL;

    xprintf(NULL);

    fn = get_servable_pathname(page);
    fprint_HZML_File(stdout, fn);
    my_free(fn);

    return;
}

void cl_render_template(const char *template)
{
    char  *fn = NULL;

    xprintf(NULL);

    fn = get_template_pathname(template);
    fprint_HZML_File(stdout, fn);
    my_free(fn);

    return;
}

void actionTEST(void)
{
     Var          *matches = NULL, *defaults = NULL, *v = NULL;
     SearchQuery  *query = NULL;
     Text         *lines = NULL;
     /*char         *email = NULL;*/

     defaults = new_var(NULL);
     set_var(defaults, "BILL_FNAME",  TYPE_STR, my_strdup("Testor"));
     set_var(defaults, "BILL_LNAME",  TYPE_STR, my_strdup("Fazigu"));
     set_var(defaults, "BILL_COMPANY", TYPE_STR, my_strdup("ACME"));
     set_var(defaults, "BILL_STREET",  TYPE_STR, my_strdup("Noplace"));
     set_var(defaults, "BILL_STREET2", TYPE_STR, my_strdup("Nofloor"));
     set_var(defaults, "BILL_CITY",    TYPE_STR, my_strdup("Nowhere"));
     set_var(defaults, "BILL_STATE",   TYPE_STR, my_strdup("NY"));
     set_var(defaults, "BILL_COUNTRY",     TYPE_STR, my_strdup("US"));
     set_var(defaults, "BILL_POSTAL_CODE", TYPE_STR, my_strdup("55555"));
     set_var(defaults, "BILL_PHONE", TYPE_STR, my_strdup("555/555-5555"));
     set_var(defaults, "BILL_FAX",   TYPE_STR, my_strdup("555/555-5555"));
     for (v = defaults->next; v; v = v->next)
	  if (!get_var_as_boolean(DICT_SHOPPER, var_name(v)))
	       set_dict_shopper_safe(var_name(v), TYPE_STR,
		       my_strdup(var_as_string(v)));
     nuke_var(defaults);

     /* No longer insert a test email address
     email = get_var_as_string(DICT_CONFIG, "STORE_EMAIL");
     if (!*email)
          email = "test@fazigu.org";
     set_dict_shopper_safe("BILL_EMAIL", TYPE_STR, my_strdup(email));
     */

     matches = new_var(NULL);
     query = new_SearchQuery("+PRICE>0", 1, FALSE, TRUE);
     if (query) {
	  doSearch(query, FALSE);
	  if (query->skuids)
	       list_into_var(query->skuids, matches);
	  fill_products(matches);

	  if (matches->next)
	       set_selected_quantity(var_name(matches->next), 1);

	  nuke_var(matches);
	  free_SearchQuery(query);
     }

     if (!get_var_as_boolean(DICT_SHOPPER, "PAYMENT_METHOD")) {
	  lines = get_loop_text("payment_methods.txt");
	  if (lines && lines->first)
	       set_dict_shopper_safe("PAYMENT_METHOD", TYPE_STR,
		       strdupuntil(lines->first->v, strchr(lines->first->v, ';')));
     }

     if (!get_var_as_boolean(DICT_SHOPPER, "SHIP_METHOD")) {
	  lines = get_loop_text("ship_methods.txt");
	  if (lines && lines->first)
	       set_dict_shopper_safe("SHIP_METHOD", TYPE_STR,
		       strdupuntil(lines->first->v, strchr(lines->first->v, ';')));
     }

     if (!get_var_as_boolean(DICT_SHOPPER, "SHIP_REGION")) {
	  lines = get_loop_text("ship_regions.txt");
	  if (lines && lines->first)
	       set_dict_shopper_safe("SHIP_REGION", TYPE_STR,
		       strdupuntil(lines->first->v, strchr(lines->first->v, ';')));
     }

     if (!get_var_as_boolean(DICT_SHOPPER, "TAX_REGION")) {
	  lines = get_loop_text("tax_regions.txt");
	  if (lines && lines->first)
	       set_dict_shopper_safe("TAX_REGION", TYPE_STR,
		       strdupuntil(lines->first->v, strchr(lines->first->v, ';')));
     }

     set_dict_shopper_safe("SHIP_SAME_AS_BILL", TYPE_INT, 1);

     actionCHECKOUT();
}

void fill_required_fields(void)
{
    Var *p = NULL;

    /*get_field_rules("CHECKOUT");*/

    for (p = DICT_FIELDS; p != NULL; p = p->next)
	if (strchr("+!", *var_as_string(p)))
	    set_dict_shopper_safe(p->name, TYPE_INT, 8);
}

/*
 * Record the given query string into Hazel's history, to be later
 * fetched when the shopper wants to "go back."
 */
void history_add(char *str)
{
    set_dict_shopper_safe("ACTION_HISTORY", TYPE_STR, str);
}

/*
 * Fetch the user's action history.
 * 
 * Return NULL if no history to fetch. Otherwise return a URL to
 * which the shopper may be redirected which will repeat their
 * last significant non-checkout action.
 */
char *history_fetch(void)
{
    char  *querystring = NULL;
   
    querystring = get_var_as_string(DICT_SHOPPER, "ACTION_HISTORY");
    if (!*querystring)
	return NULL;

    return dupsprintf("%s=%s", get_var_as_string(DICT_URL, "ACTION_NONSECURE"),
	querystring);
}

void actionDEBUG(void)
{
    printf("Content-type: text/plain\r\n\r\n\r\n");

    if (1) {
	fill_config();
	validate_config();
    }

    if (1) {
	 int count = 0, i = 0;

	 count = get_var_as_integer(DICT_INPUT, "COUNT", 100);
	 count = min(max(count, 0), 10000);

	 for (i = 0; i < count; i++) {
	      /*printf("%s\r\n", new_client_id());*/
	      printf("%s\r\n", new_client_id_md5(0));
	 }
    }

    if (0) {
         /*printf("%s\r\n",Hazel_cookie_domain(my_strdup("http://64.224.173.205/cgi-bin")));*/
         /*printf("%s\r\n", Hazel_cookie_domain(my_strdup("http://www.fazigu.org/cgi-bin")));*/
         /*printf("%s\r\n", Hazel_cookie_domain(my_strdup("http://fazigu.org/cgi-bin")));*/
    }

    if (0) {
	 Var  *tmpvar = NULL;
	 char *ruleline = NULL, *ruleline2 = NULL;
	 double result = -1.0;

	 tmpvar = new_var("FOO");
	 value_set(tmpvar->value, TYPE_FLOAT, 3.0045);

	 ruleline  = my_strdup("1-3.00:");
	 ruleline2 = my_strdup(ruleline);

	 result = rulecmp_num(tmpvar, ruleline);
	 printf("%f %s => %f\r\n", var_as_float(tmpvar, -1), ruleline2, result);
    }

    if (0) {
	struct Foo {
	    char *msg;
	    int   i;
	};
	Var   *v = NULL;
	struct Foo foo, *foop = NULL;

	set_var(DICT_TOTALS, "FOO", TYPE_STR, my_strdup("success!"));
	set_var(DICT_CONFIG, "DICT_CONFIG", TYPE_VOID, DICT_TOTALS);

	v = (Var *)get_var_as_void(DICT_CONFIG, "DICT_CONFIG");
	printf("DICT_CONFIG=\"%s\";\r\n", get_var_as_string(v, "FOO"));

	foo.msg = "success!";
	foo.i   = 69;
	set_var(DICT_CONFIG, "FOOP", TYPE_VOID, &foo);

	foop = (struct Foo *)get_var_as_void(DICT_CONFIG, "FOOP");
	printf("FOOP->msg =\"%s\"; FOOP->int = %d;\r\n", foop->msg, foop->i);

    }

    if (0) {
	List   *l = NULL;
	char   *s = NULL, DELIM = ';';
	int     LISTLEN = 100, i = 0;

	printf("\r\nCreating new list...\r\n\r\n");
	l = new_list(1);

	printf("\r\nPrinting initialized values...\r\n\r\n");
	for (i = 0; i < LISTLEN; i++)
	    printf("INI:%d=%s;\r\n", i, value_as_string(list_fetch(l, i)));

	printf("\r\nSetting values...\r\n\r\n");
	for (i = 0; i < LISTLEN; i++)
	    list_append(l, create_value(TYPE_INT, i * i));

	printf("\r\nSerializing...\r\n\r\n");
	s = list_serialize(l, DELIM);
	printf("%s\r\n", s);

	printf("\r\nFreeing old list...\r\n\r\n");
	free_list(l);

	printf("\r\nDe-serializing...\r\n\r\n");
	l = list_deserialize(s, DELIM);

	printf("\r\nPrinting set values...\r\n\r\n");
	for (i = 0; i < LISTLEN; i++)
	    printf("SET:%d=%s;\r\n", i, value_as_string(list_fetch(l, i)));

	printf("\r\nTruncating...\r\n\r\n");
	list_truncate(l, LISTLEN / 2);

	printf("\r\nFreeing...\r\n\r\n");
	free_list(l);
    }

    if (0) {
	char        *ref = NULL, *str = NULL, *ref2 = NULL, *str2 = NULL;
	int          i = 0, URI_LEN = 2;
	char        *uri[] = {"HTTP_CGI_BIN", "HTTPS_CGI_BIN"};

	ref = (char *)getenv("HTTP_REFERER");
	if (ref == NULL)
	    ref = get_var_as_string(DICT_INPUT, "REF");

	printf("<<%s>>\r\n", ref);

	for (i = 0; i < URI_LEN; i++) {
	    str = get_var_as_string(DICT_CONFIG, uri[i]);

	    ref2 = secondlevel_and_beyond(ref);
	    if (ref2 == NULL)
		continue;

	    str2 = secondlevel_and_beyond(str);
	    if (str2 == NULL)
		continue;

	    printf("<<%s>> vs. <<%s>> => ", ref2, str2);

	    if (stribeg(ref, str)) {
		printf("RAW\r\n");
	    }
	    else if (stribeg(ref2, str2)) {
		printf("STRIPPED\r\n");
	    }
	    else {
		printf("NONE\r\n");
	    }
	}
    }

    if (0) {
	char *big = "https://hazel.netsville.com", *little = "https";

	if (stribeg(big, little))
	    printf("\"%s\" begins with \"%s\";", big, little);
	else
	    printf("\"%s\" does NOT begin with \"%s\";", big, little);
    }

    if (0) {
	char *clear = NULL, *ccopy = NULL, *encoded = NULL, *decoded = NULL, *key = NULL;
	int   i = 0, j = 0;

#define CREDIT_CRYPT_SEED "sOcFkm5UZoYCl2xG4bPq3SzDHitBaQ0egw176RufyTrvILdjWE8NMnp9XJhAKV"

	clear = get_var_as_string(DICT_INPUT, "CLEAR");
	/* This could be anything. Should use a get_private_key() method. */
 	key   = get_var_as_string(DICT_CONFIG, "HARDGOODS_KEY"); 
        /*key = get_var_as_string(DICT_INPUT, "KEY");*/
	if (!*key)
	    return;

	ccopy = stralloc(strlen(clear));
	ccopy[0] = 0;

	printf("clear = \"%s\";\r\n", clear);

	for (i = 0, j = 0; clear[i]; i++) {
	    ccopy[i] = (clear[i] ^ key[j])+1;

            /*printf("%d\r\n", ccopy[i]);*/

	    if (!key[++j])
		j = 0;
	}
	ccopy[i] = 0;

	encoded = my_encrypt_string_2(ccopy, CREDIT_CRYPT_SEED, 52);
	printf("encrypted = \"%s\";\r\n", encoded);


	ccopy = stralloc(strlen(encoded));
	ccopy[0] = 0;

	decoded = my_decrypt_string_2(encoded, CREDIT_CRYPT_SEED);
	for (i = 0, j = 0; decoded[i]; i++) {
	    ccopy[i] = key[j] ^ (decoded[i]-1);

	    if (!key[++j])
		j = 0;
	}
	ccopy[i] = 0;

	printf("decrypted = \"%s\";\r\n", ccopy);
    }
}

void trap_signal(int sig)
{
     static bool_t recurse = FALSE;

     if (recurse)
	  exit(1+sig); 
     recurse = 1;

#ifndef WIN32
     if (sig == SIGALRM) {
	  cgidie("Hazel could not complete your request in her allotted process time of %d seconds.  Please try again, or contact the webmaster of this site if the problem persists.", get_timeout_seconds());
	  my_exit(1 + sig);
     }

     if (sig == SIGINT) {
	  printf("Content-type: text/html\r\n\r\n");
	  printf("<html>\r\n\r\n<head>\r\n<title>Hazel Error</title>\r\n</head>\r\n\r\n<body bgcolor=#ffffff>\r\n<h1>Hazel Error</h1>\r\n\r\n");
	  printf("<blockquote><p><em>Hazel caught an interrupt signal and exited immediately.  This was most likely done by the user because Hazel was taking too long to complete something.  Please check Hazel's log files for more information.</em></p></blockquote>\r\n");
	  exit(1 + sig);
     }
#endif

     printf("Content-type: text/html\r\n\r\n");
     printf("<html>\r\n\r\n<head>\r\n<title>Hazel Error</title>\r\n</head>\r\n\r\n<body bgcolor=#ffffff>\r\n<h1>Hazel Error</h1>\r\n\r\n");

     printf("<blockquote><p><em>Hazel has encountered an error {#%d, \"%s\"},which prevents the completion of your request. This could be an error in the Hazel program, or a merchant misconfiguration.  If the error persists, please contact the webmaster of this site.</em></p></blockquote>\r\n", sig, byteMark(NULL));

     printf("\r\n<hr>\r\n<img src=\"%s?signal=%d&version=%s&bytemark=%s\"><address><a href=\"%s\">%s</a></address>\r\n", HAZEL_TRAUMA_URL, sig, hazel_version, byteMark(NULL), "http://hazel.netsville.com/", "http://hazel.netsville.com/");

     printf("\r\n</body></html>\r\n");

     /* 20071110 meb: changed this to exit immediately instead of using my_exit() */
     exit(1 + sig);
}

bool_t maybe_perform_custom_action(const char *raw_action)
{
     char   *action = NULL;
     char   *action_template_relpath = NULL;
     char   *action_template_fullpath = NULL;
     bool_t  performed_action = FALSE;

     action = my_strdup(raw_action);
     lowercase(action);

     action_template_relpath  = dupsprintf("actions/%s.html", action);
     action_template_fullpath = get_template_pathname(action_template_relpath);

     /*hzdebug("raw_action = %s;", raw_action);*/
     /*hzdebug("action = %s;", action);*/
     /*hzdebug("action_template_relpath = %s;", action_template_relpath);*/
     /*hzdebug("action_template_fullpath = %s;", action_template_fullpath);*/

     if (fn_exists(action_template_fullpath, "r")) {
	  print_template(action_template_fullpath);
	  performed_action = TRUE;
     }

     my_free(action_template_fullpath);
     my_free(action_template_relpath);
     my_free(action);

     return performed_action;
}

bool_t Hazel_grab_HZML_hook(const char *hookname)
{
     char   *hook = NULL;
     char   *template_relpath = NULL;
     char   *template_fullpath = NULL;
     bool_t  grabbed_hook = FALSE;

     hook = my_strdup(hookname);
     lowercase(hook);

     template_relpath  = dupsprintf("hooks/%s.hzml", hook);
     template_fullpath = get_template_pathname(template_relpath);
     if (fn_exists(template_fullpath, "r")) {
		grabbed_hook = interpret_HZML_File(template_fullpath) ? TRUE : FALSE;     	
     }

     my_free(template_fullpath);
     my_free(template_relpath);
     my_free(hook);

     return grabbed_hook;
}

void run_test(char *name, int condition)
{
     printf("%-64s%16s%s", name, 
          (condition) ? "    PASSED    " : "!!! FAILED !!!", MY_EOL);
}

void cl_run_test_suite(void)
{
     char  *clientid = NULL, *tmp_str = NULL;
     int    condition = 0, i = 0;
     extern char *required_config_fields[];

     /* disable all web-based output */
     xprintf(NULL);

     /* required config field tests */
     for (i = 0; required_config_fields[i][0]; i++) {
          tmp_str = dupsprintf("required field %s set", required_config_fields[i]);
          condition = (strlen(required_config_fields[i]) > 0);
          run_test(tmp_str, condition);
          my_free(tmp_str);
     }

     /* client id tests */
     set_var(DICT_CONFIG, "CLIENT_ID_16", TYPE_INT, 1);
     allocate_new_client();
     clientid = find_passed_client();
     condition = (strlen(clientid) == 16);
     run_test("16 character client id", condition);

     set_var(DICT_CONFIG, "CLIENT_ID_16", TYPE_INT, 0);
     allocate_new_client();
     clientid = find_passed_client();
     condition = (strlen(clientid) == 32);
     run_test("32 character client id", condition);

     /* option code delimiter tests */
     set_var(DICT_CONFIG, "OPTION_CODE_DELIMITER", TYPE_STR, 
          dupsprintf("%c", OPTION_CODE_DELIMITER));
     condition = (get_option_code_delimiter() == OPTION_CODE_DELIMITER);
     run_test("option code delimiter default", condition);

     set_var(DICT_CONFIG, "OPTION_CODE_DELIMITER", TYPE_STR, "+");
     condition = (get_option_code_delimiter() == '+');
     run_test("option code delimiter alternative", condition);

     /* hazel cookie name tests */
     set_var(DICT_CONFIG, "HAZEL_COOKIE_NAME", TYPE_STR, HAZEL_COOKIE_NAME);
     condition = strsame(get_hazel_cookie_name(), HAZEL_COOKIE_NAME);
     run_test("hazel cookie name default", condition);

     set_var(DICT_CONFIG, "HAZEL_COOKIE_NAME", TYPE_STR, "alternativename");
     condition = strsame(get_hazel_cookie_name(), "alternativename");
     run_test("hazel cookie name alternative", condition);

     /* hazel cart cookie name tests */
     set_var(DICT_CONFIG, "CART_COOKIE_NAME", TYPE_STR, CART_COOKIE_NAME);
     condition = strsame(get_hazel_cart_cookie_name(), CART_COOKIE_NAME);
     run_test("cart cookie name default", condition);

     set_var(DICT_CONFIG, "CART_COOKIE_NAME", TYPE_STR, "alternativename");
     condition = strsame(get_hazel_cart_cookie_name(), "alternativename");
     run_test("cart cookie name alternative", condition);

     /* cart cookie delimiter tests */
     set_var(DICT_CONFIG, "CART_COOKIE_DELIMITER", TYPE_STR, 
          dupsprintf("%c", CART_COOKIE_DELIMITER));
     condition = (get_hazel_cart_cookie_delimiter() == CART_COOKIE_DELIMITER);
     run_test("cart cookie delimiter default", condition);

     set_var(DICT_CONFIG, "CART_COOKIE_DELIMITER", TYPE_STR, "~");
     condition = (get_hazel_cart_cookie_delimiter() == '~');
     run_test("cart cookie delimiter alternative", condition);

     /* cart cookie quantity delimiter tests */
     set_var(DICT_CONFIG, "CART_COOKIE_QUANTITY_DELIMITER", TYPE_STR, 
          dupsprintf("%c", CART_COOKIE_DELIMITER));
     condition = (get_hazel_cart_cookie_quantity_delimiter() == 
          CART_COOKIE_QUANTITY_DELIMITER);
     run_test("cart cookie quantity delimiter default", condition);

     set_var(DICT_CONFIG, "CART_COOKIE_QUANTITY_DELIMITER", TYPE_STR, "~");
     condition = (get_hazel_cart_cookie_quantity_delimiter() == '~');
     run_test("cart cookie quantity delimiter alternative", condition);
}
