
#include "client.h"

/*******************************************************************/
/* Local Definitions ***********************************************/
/*******************************************************************/

#define MAX_CLIENT_FILE_LINE_LEN MY_MAX_STRING

void   transfer_env(const char *key, const char *newkey);
char  *get_client_fn(const char *client);
char  *get_kept_client_fn(const char *client);
void   delete_client_files(void);

#define MAX_ORDER_FILE_LINE_LEN           MY_MAX_STRING
#define CLIENT_HASH_SEED "E2ra4IZY8QVsduOXBtnqJhDipzUFxv7WgfR0ok3mSHNKlc6AwML9j51TCePbGy"

void   save_invoice_file(void);
void   save_invoice_IPT(const char *order_db);
char  *get_IPT_date(time_t seconds);
void   derive_invoice_subs(void);

#define YEAROFSECONDS (3600*24*365)
#define MAXCLIENTINT  (99999999)
#define FUDGEFACTOR   (11111234)
#define RANDRANGE     (MAXCLIENTINT - (YEAROFSECONDS + FUDGEFACTOR))

/*******************************************************************/
/***** Routines to set, get, and increment the order-id. ***********/
/*******************************************************************/

const char *get_order_id(void)
{
     maybe_set_order_id();

     return get_var_as_string(DICT_SHOPPER, "ORDER_ID");
}

void maybe_set_order_id(void)
{
     char  *cid = NULL, *oid = NULL, *fmt = NULL;

     /* Return if we already have an order-id. */
     if (*get_var_as_string(DICT_SHOPPER, "ORDER_ID"))
	  return;

     /* Die if there hasn't been a client-id assigned yet. */
     cid = (char *)get_client_id();
     if (cid == NULL)
	  return;

     /* Grab an order-id format from the config, or assign a
      * backward-compatible default. */
     fmt = get_var_as_string(DICT_CONFIG, "ORDER_ID_FORMAT");
     if (!*fmt)
	  fmt = "%HZH_DATE-%HZE_CLIENT";

     /* Increment the order sequence */
     /* First, see if a plugin handles this.  Otherwise, do it the old-fashioned way */
     if (poll_plugins("plugin_increment_order_id", NULL) == PLUGIN_HANDLED) {
                /* this was plugin-handled */
                ;
     } else {
                increment_order_id();
     }

     /* Create the new order-id, replacing spaces with zeroes. */
     oid = hzmlsub(fmt);
     chrsub(oid, ' ', '0');

     /* Write the new order-id for access by %HZM_ORDER_ID. */
     set_dict_shopper_safe("ORDER_ID", TYPE_STR, oid);
}

int increment_order_id(void)
{
     char          *fn = NULL, *udir = NULL;
     FILE          *fp = NULL;
     int            count = 0, ocnt = 0, maxopentries = 10;

     udir = Hazel_get_users_path(NULL);
     fn = dupsprintf("%s/orderseq.txt", udir);
     my_free(udir);

     /* if it doesn't exist, try creating one then immediately return */
     if (!fn_exists(fn, "w")) {
	  count = create_orderseq();
	  if (count < 1) cgidie("Failed to create order sequence number file.");
	  return count;
     }

     while ((++ocnt <= maxopentries) && !(fp = fopen(fn, "r+")))
	  sleep (1);

     if (fp) {
         fp_lock_debug(fp, FLOCK_WRITE, fn);
          if (fscanf(fp, "%d", &count) < 1) {
            count = 0;
          }
          count = max(count, get_var_as_integer(DICT_CONFIG, "MIN_ORDER_SEQ", 0));
          count++;
          if (count < 1)
	       cgidie("Failed to read order sequence number.");

          fseek(fp, 0, 0);
          fprintf(fp, "%d%s", count, MY_EOL);
          fp_lock_debug(fp, FLOCK_UNLOCK, fn);
          set_var(DICT_HAZEL, "ORDER_SEQ", TYPE_INT, count);

          fclose(fp);
     }

     my_free(fn);
     if (ocnt > maxopentries) 
	  cgidie("Timed out trying to read order sequence number file.");

     if (count < 1) {
	  cgidie("Sequence number %d invalid.", count);
     }

     return count;
}

/*******************************************************************/
/******** Create New Order Sequence File ***************************/
/******** Returns sequence number or 0 if error ********************/
/*******************************************************************/
int create_orderseq(void)
{
     char  *fn = NULL, *udir = NULL;
     FILE  *fp = NULL;
     int    count = 0, ocnt = 0, maxopentries = 10;

     udir = Hazel_get_users_path(NULL);
     fn = dupsprintf("%s/orderseq.txt", udir);
     my_free(udir);

     while ( (++ocnt <= maxopentries) && !(fp = fopen(fn, "w")) )
	  sleep (1);

     if (fp) {
	  fp_lock_debug(fp, FLOCK_WRITE, fn);

          count = max(count, get_var_as_integer(DICT_CONFIG, "MIN_ORDER_SEQ", 0));
	  if ( count <= 0 )
	        count = 1;

	  fprintf(fp, "%d%s", count, MY_EOL);
	  fp_lock_debug(fp, FLOCK_UNLOCK, fn);
	  set_var(DICT_HAZEL, "ORDER_SEQ", TYPE_INT, count);

	  /*hzdebug("warning: created new orderseq.txt file with count = %d", count);*/
	  fclose(fp);

	  return count;
     }

     return 0;
}

/*******************************************************************/
/***** Client reading, writing, and deletion routines. *************/
/*******************************************************************/

bool_t preread_client(const char *client)
{
     if (!DICT_SHOPPER_PR)
	  DICT_SHOPPER_PR = new_var(NULL);
     if (!DICT_SELECTED_PR)
	  DICT_SELECTED_PR = new_var(NULL);

     return read_client_from_id_into(client, DICT_SHOPPER_PR, DICT_SELECTED_PR);
}

void delete_preread_client(void)
{
     if (DICT_SHOPPER_PR)
	  nuke_var(DICT_SHOPPER_PR);
     if (DICT_SELECTED_PR)
	  nuke_var(DICT_SELECTED_PR);

     DICT_SHOPPER_PR = DICT_SELECTED_PR = NULL;
}

/*
 * Accept the pre-read client data as the data to be used for
 * this session.  Set pre-read pointers NULL to avoid overwriting
 * by successive calls.
 */
void bless_preread_client(void)
{
     if (DICT_SHOPPER_PR) {
	  /* copy_var will convert special chars to html entities */
	  copy_var(DICT_SHOPPER_PR, DICT_SHOPPER, FALSE);
	  copy_var(DICT_SHOPPER_PR, DICT_SHOPPER_RAW, FALSE);
	  nuke_var(DICT_SHOPPER_PR);
     }

     if (DICT_SELECTED_PR) {
	  copy_var(DICT_SELECTED_PR, DICT_SELECTED, FALSE);
	  nuke_var(DICT_SELECTED_PR);
     }

     DICT_SHOPPER_PR = DICT_SELECTED_PR = NULL;

     /* Let read_client know so it doesn't duplicate the effort. */
     if (DICT_SHOPPER_PR && DICT_SELECTED_PR)
	  set_var(DICT_HAZEL, "PREREAD_BLESSED", TYPE_INT, 1);

     return;
}

Text *read_client_raw(const char *client)
{
     FILE      *fp = NULL;
     char      *fn = NULL;
     Text      *lines = NULL;

     if (get_var_as_boolean(DICT_CONFIG, "DISABLE_USERFILES"))
	  return NULL;

     fn = (char *)get_client_fn(client);
     if (!fn) {
	  return NULL;
     } else if ((fp = fopen(fn, "r"))) {
	  ; /* found a standard user file */
     } else if (get_var_as_boolean(DICT_CONFIG, "KEEP_USER_FILES")) {
	  /* check for a kept user file */

	  fn = (char *)get_kept_client_fn(client);
	  if (!(fp = fopen(fn, "r"))) {
	       my_free(fn);
	       return NULL; /* no user data?  no problem. */
	  } else {
	       hzdebug("using kept client file %s", fn);
	  }
     } else {
	  my_free(fn);
	  return NULL;
     }

     fp_lock_debug(fp, FLOCK_READ, fn);

     lines = new_text(NULL);
     fp_slurp_file(fp, lines, 0);

     fp_lock_debug(fp, FLOCK_UNLOCK, fn);
     fclose(fp);

     my_free(fn);

     return lines;
}

/* 
 * Fundamental client-reading routine, used in main Hazel routines
 * to read in an "identified" client. 
 * 
 * Return TRUE if some data was found for a returning client, 
 * FALSE if we know nothing (and thus can assume the client is a new shopper.) 
 */
bool_t read_client(void)
{
     bool_t   result = FALSE;
     Var     *v = NULL;

     if (get_var_as_boolean(DICT_HAZEL, "PREREAD_BLESSED")) {
	  hzdebugst("using blessed preread userfile");

	  return TRUE;
     }

     result = read_client_from_id_into(get_client_id_string(),
	     DICT_SHOPPER_RAW, DICT_SELECTED);

     /* copy the results from DICT_SHOPPER_RAW into DICT_SHOPPER
      * copy_var will also convert special chars to html entities */
     copy_var(DICT_SHOPPER_RAW, DICT_SHOPPER, FALSE);

     return result;
}

bool_t read_client_from_id_into(const char *client, Var *ns_shopper, Var *ns_selected)
{
        Var *parms;

        parms = create_var(NULL, "CLIENT", create_value(TYPE_STR, client),
                                        "NS_SHOPPER", create_value(TYPE_VAR, ns_shopper),
                                        "NS_SELECTED", create_value(TYPE_VAR, ns_selected), NULL);
        if (poll_plugins("plugin_read_client", parms) == PLUGIN_HANDLED)
                ; /* client read was handled by a plugin */
        else {
                Text  *lines = NULL;

                lines = read_client_raw(client);
                if (!lines) return FALSE;

                set_var(ns_shopper, FIRST_READ_CLIENT_FIELD, TYPE_NULL);
                read_client_from_text(lines, ns_shopper, ns_selected);
                set_var(ns_shopper, LAST_READ_CLIENT_FIELD, TYPE_NULL);

                free_text(lines);
        }

        return TRUE;
}

/*
 * Read `userfile' text from the given Text structure, writing the
 * colon-delimited lines nto the given Vars for shopper data and
 * selected items. If either of the dictionaries is NULL, don't
 * write anything into it.
 */
void read_client_from_text(Text *lines, Var *ns_shopper, Var *ns_selected)
{
     char       *buffer = NULL, *dupval = NULL;
     TextString *ts = NULL;
     ColonBlow   f;

     for (ts = lines->first; ts; ts = ts->next) {
	  buffer = ts->v;

	  if (explode_colon(":", 0, buffer, &f)) {
	       /* A malformed line. */
	       continue;
	  } else if (*f.key == '%') {
	       /* A line beginning with % is used only by Hazel.pm to
	        * read in items such as order totals. We ignore it. */
	       continue;
	  } else if (ns_selected && (*f.key != '_')) {
	       /* A product quantity.  Set iff we don't already have a
	        * quantity recorded for it. */
	       if (!get_var(ns_selected, f.key))
		    set_var(ns_selected, f.key, TYPE_STR, my_strdup(f.val));

	       continue;
	  } else if (ns_shopper && !get_var(DICT_INPUT, f.key+1)){
	       /* If it starts with an underscore, it's saved client data
	        * we should be importing.  Skip over the underscore and save
	        * the field value, unless we already have a value which has
	        * been passed during this session. */
	       dupval = unescape_nl(my_strdup(f.val));
	       set_var(ns_shopper, f.key+1, TYPE_STR, dupval);
	  }
     }
}

/*
 * Write current shopper/client data to a Text structure.  If foracookie
 * is given, we only write the stuff we want in a cookie.
 */
void write_client_to_text(Text *lines, bool_t foracookie)
{
     char     *tmp = NULL, *pstr = NULL;
     Var      *p = NULL;
     long      quantity = 0;

     /* Add selected items with positive quantities. */
     for (p = DICT_SELECTED->next; p; p = p->next) {
	  quantity = var_as_integer(p, 0);

	  if (quantity > 0)
	       text_puts(lines, dupsprintf("%s:%ld%s", p->name, quantity, MY_EOL));
     }

     /* If foracookie and we do have userfiles, then quit right here
      * If foracookie and we do /not/ save userfiles, then do load the
      * userdata for saving into the cookie. */
     if (foracookie && !get_var_as_boolean(DICT_CONFIG, "DISABLE_USERFILES"))
	  return;

     /* Write main user data from DICT_SHOPPER_RAW 
      * (JFS 20100610 Not DICT_SHOPPER anymore).
      */
     for (p = DICT_SHOPPER_RAW->next; p; p = p->next) {
	  pstr = var_as_string(p);

	  /* Don't save fields without values, as they'll be read
	   * back in as blank/zero/false anyway. */
	  if (!(*pstr))
	       continue;

	  /* Previously hardcoded exceptions are now added to the field
	   * rules chain in rules.c:get_field_rules. The odd SEARCH_KEY_
	   * family of exceptions remains. */
	  if (strbeg(p->name, "SEARCH_KEY_"))
	       continue;

	  if (!field_rules_save_field(p->name))
	       continue;

	  /*hzdebug("writing: %s = %s;", var_name(p), var_as_string(p));*/
	  tmp = my_strdup(pstr);
	  text_puts(lines, dupsprintf("_%s:%s%s", p->name, escape_nl(tmp), MY_EOL));
	  my_free(tmp);
     }

     /* None of the remaining items are useful for a cookie. */
     if (foracookie)
	  return;

     /* If no userfile creation date stored, set one. */
     if (!get_var_as_boolean(DICT_SHOPPER, "USERFILE_CREATION_DATE"))
	  set_dict_shopper_safe("USERFILE_CREATION_DATE",
		  TYPE_INT, time(NULL));

     /* Add order totals. */
     for (p = DICT_TOTALS->next; p; p = p->next)
	  text_puts(lines, dupsprintf("%%HZT_%s:%s%s",
		p->name, var_as_string(p), MY_EOL));

     /* Write special ending flag (not written to user file) */
     if (!foracookie)
	  text_puts(lines, dupsprintf("___EOU____%s", MY_EOL));
}

/*
 * Get rid of everything in DICT_SHOPPER after the FIRST_READ_CLIENT_FIELD.
 * Be sure the CLIENT entry remains intact.
 */
void nuke_userfile_client_data(void)
{
     char  *userid = NULL;
     Var   *target = NULL;

     userid = my_strdup(get_var_as_string(DICT_SHOPPER, "CLIENT"));

     target = get_var(DICT_SHOPPER, FIRST_READ_CLIENT_FIELD);
     if (target) {
	  target->prev->next = NULL;
	  nuke_var(target);
     }

     set_dict_shopper_safe("CLIENT", TYPE_STR, userid);
}

/* 
 * Remove all fields inclusively between the given start and end
 * keys in DICT_SHOPPER.
 */
void wipe_client_region(const char *startkey, const char *endkey)
{
     Var   *stopped = NULL, *restart = NULL;

     stopped = get_var(DICT_SHOPPER, startkey);
     if (!stopped)
	  return;

     restart = get_var(DICT_SHOPPER, endkey);
     if (!restart)
	  return;

     stopped->prev->next = restart->next;
     if (restart->next)
	  restart->next->prev = stopped;

     stopped->prev = restart->next = NULL;
     nuke_var(stopped);

     return;
}

void forget_client(void)
{
     /*untag_client();*/
     burn_cookie();
     delete_client_files();
     nuke_selected();
     nuke_userfile_client_data();
}

void write_client(void)
{
        /* See if a plugin will handle the writing of the client first */
        if (poll_plugins("plugin_write_client", NULL) == PLUGIN_HANDLED)
                return; /* was plugin-handled, return immediately */
        else {
                char     *fn = NULL;
                FILE     *fp = NULL;
                Text     *lines = NULL;

                if (!Hazel_writable_userfiles())
                        return;

                fn = (char *)get_client_fn(NULL);
                if (!fn)
                        return;

                if (!(fp = fopen(fn, "w")))
                        cgidie("Failed to access or create shopper data file \"%s\" for writing.  This usually means that your users directory is not readable or writable by the Hazel CGI, which in turn usually means that your web server is not executing CGI programs as your user id.  In short, Hazel probably doesn't have permission to write the file.", fn);

                /* If no userfile creation date stored, set one. */
                if (!get_var_as_boolean(DICT_SHOPPER, "USERFILE_CREATION_DATE"))
                        set_dict_shopper_safe("USERFILE_CREATION_DATE", TYPE_INT, time(NULL));

                lines = new_text(NULL);
                text_erase(lines);
                write_client_to_text(lines, FALSE);

                fp_lock_debug(fp, FLOCK_WRITE, fn);
                text_fprint_userfile(fp, lines);
                fp_lock_debug(fp, FLOCK_UNLOCK, fn);

                fclose(fp);

                free_text(lines);
                fn_protect(fn);
                my_free(fn);
        }
}

void save_pending_order(void)
{
     FILE       *fp = NULL;
     Text       *rendered = NULL;
     char       *fn = NULL, *order_fn = NULL, *order_id = NULL;

     order_id = get_var_as_string(DICT_SHOPPER, "ORDER_ID");
     if (!*order_id)
	  return;

     order_fn = Hazel_get_pending_orders_path(order_id);

     fn = get_template_pathname("pending_order.txt");
     if (!fn_exists(fn, "r")) {
	  my_free(fn);
	  fn = get_template_pathname("order_format.txt");
     }

     rendered = render_HZML_Invoice(fn);
     my_free(fn);

     if (!(fp = fopen(order_fn, "w")))
	  return;

     fp_lock_debug(fp, FLOCK_WRITE, order_fn);

     text_fprint(fp, rendered);
     free_text(rendered);

     fp_lock_debug(fp, FLOCK_UNLOCK, order_fn);
     fclose(fp);

     fn_protect(order_fn);
     my_free(order_fn);
}

void delete_client_files(void)
{
        char  *udir = NULL, *c = NULL, *f = NULL, *o = NULL;

        /* See if a plugin will handle this */
        /* Pending orders (below) are still files so we're not touching them yet (as of 1/1/2008 meb) */
        if (poll_plugins("plugin_delete_client_files", NULL) == PLUGIN_HANDLED)
                ; /* was plugin-handled */
        else {
                c = (char *)get_client_id();
                if (c == NULL)
                        return;

                udir = Hazel_get_users_path(NULL);

                f = dupsprintf("%s/user%s.txt", udir, c);
                fn_delete(f);
                my_free(f);

                f = dupsprintf("%s/user%s.matches", udir, c);
                fn_delete(f);
                my_free(f);

                f = dupsprintf("%s/data%s.txt", udir, c);
                fn_delete(f);
                my_free(f);

                my_free(udir);
        }

        o = get_var_as_string(DICT_SHOPPER, "ORDER_ID");
        if (*o) {
                f = Hazel_get_pending_orders_path(o);
                fn_delete(f);
                my_free(f);
        }
}

/* Actually, always delete the client, but re-write it according to the 
 * kept_shopper.txt template if KEEP_USER_FILES is set true. 
 * 
 * Return TRUE if there is no existing client data.
 */
bool_t maybe_delete_client(void)
{
     char  *c = NULL, *d = NULL, *fn = NULL, *udir = NULL;
     FILE  *fp = NULL;
     Text  *hzml = NULL;

     delete_client_files();

     if (!get_var_as_boolean(DICT_CONFIG, "KEEP_USER_FILES")) {
	  /*maybe_untag_client();*/
	  return TRUE;
     }

     c = (char *)get_client_id();
     if (c == NULL)
	  return TRUE;

     d = get_var_as_string(DICT_CONFIG, "CAT_DIR");

     /****** Render the template. ******/

     fn = get_template_pathname("kept_shopper.txt");
     hzml = render_HZML_File(fn);

     if (!hzml) {
	  hzerror("failed to read persistent user file template: %s", fn);

	  my_free(fn);
	  return TRUE;
     }

     my_free(fn);

     /****** Write it out. ******/

     udir = Hazel_get_users_path(NULL);
     fn = dupsprintf("%s/kept/user%s.txt", udir, c);
     my_free(udir);

     fp = fopen(fn, "w");

     if (!fp) {
	  hzerror("failed to write persistent user file: %s", fn);

	  my_free(fn);
	  free_text(hzml);
	  return TRUE;
     }

     fp_lock_debug(fp, FLOCK_WRITE, fn);

     text_fprint(fp, hzml);

     fp_lock_debug(fp, FLOCK_UNLOCK, fn);
     fclose(fp);

     fn_protect(fn);

     my_free(fn);
     free_text(hzml);

     /*maybe_tag_client(); */

     return FALSE;
}

/*******************************************************************/
/* Client ID Allocation Routines                                   */
/*******************************************************************/

/* 
 * Check to see if the client file is found within the user's
 * dictionary. 
 */ 
int client_exists(const char *id)
{
        char   *udir = NULL, *fn = NULL;
        int     exists = 0;
        Var     *parms;
        /* Return as below according to whether a client file was
           found in the users directory.

           1 if client data exists in the users directory,
          -1 if they are a 'kept' user, 
           0 if no record of the given client exists.
        */

        /* See if a plugin will handle this, otherwise, do it the old-fashioned way */
        parms = create_var(NULL, "EXISTS", create_value(TYPE_INT, exists),
                                "CLIENT", create_value(TYPE_STR, id), NULL);

        if (poll_plugins("plugin_client_exists", parms) == PLUGIN_HANDLED) {
                /* was plugin-handled, set exists */
                exists = get_var_as_integer(parms, "EXISTS", 0);
        } else {
                udir = Hazel_get_users_path(NULL);

                fn = dupsprintf("%s/user%s.txt", udir, id);
                if (fn_exists(fn, "r")) {
                        exists = 1;
                } else {
                        my_free(fn);
                        fn = dupsprintf("%s/kept/user%s.txt", udir, id);
                        if (fn_exists(fn, "r"))
                                exists = -1;
                }

                my_free(fn);
                my_free(udir);
        }

        return exists;
}


char *is_invalid_client_id(const char *client)
{
     char    *error = NULL;

     if (!client)
	  return "client-id is null";
     else if (!*client)
	  return "client-id is empty";

     return error;
}


char  *Hazel_newer_client_id(void)
{
     int       n = 0;
     char      p[16];
     char     *rev = NULL;

     n = (time(NULL) % YEAROFSECONDS) + my_random(RANDRANGE) + (YEAROFSECONDS - FUDGEFACTOR);
     snprintf(p, 16, "%8.8d", n);
     rev = my_strdup(p);

     hzdebug("yearofseconds=%d; randrange=%d; n=%d; p=%s; rev=%s;", YEAROFSECONDS, RANDRANGE, n, p, rev);
     return rev;
}

char  *Hazel_classic_client_id(void)
{
     int       n = 0;
     char     *p = NULL;

     n = my_random(89999999) + 10000000;
     p = dupsprintf("%8.8d", abs(n));

     return p;
}

char  *Hazel_playground_client_id(void)
{
     int       n = 0, o = 0, nowtime = 0, dayord = 0;
     char     *p = NULL;

     nowtime = time(NULL);

     n = (nowtime % (MAXCLIENTINT-FUDGEFACTOR)) + FUDGEFACTOR;
     o = my_random(89) + 10;
     p = dupsprintf("%2.2d%8.8d", o, n);

     p = dupsprintf("%6.6s%2.2d", Hazel_tobaseXX(nowtime, 62), o);

     dayord = (nowtime / (86400 * 28)) + 1111;
     p = dupsprintf("%4.4d%4.4d", dayord, nowtime % 9999);

     return p;
}

char  *Hazel_longest_client_id(void)
{
     char     *p = NULL;

     p = dupsprintf("%8.8d%10.10d", my_random(89999999) + 10000000,
	  time(NULL));

     return p;
}

char  *Hazel_almost_client_id(void)
{
     char      *final = NULL;

     if (get_var_as_boolean(DICT_CONFIG, "DATE_CLIENTS")) {
	  time_t     i = 0;
	  struct tm *t;

	  i = time(NULL);
	  t = gmtime(&i);

	  final = dupsprintf("%2.2d%5.5d",
			     (t->tm_yday % 89) + 10,
			     my_random(888888) + 111111);
     } else {
	  final = dupsprintf("%8.8d", abs(my_random(89999999) + 10000000));
     }

     return final;
}

char  *new_client_id(void)
{
     char      *final = NULL;

     if (get_var_as_boolean(DICT_CONFIG, "LONG_CLIENT_ID"))
	  final = dupsprintf("%10.10d%10.10d", time(NULL),
			     my_random(1000000000) + 1000000000);
     else
	  final = dupsprintf("%8.8d", abs(my_random(89999999) + 10000000));

     return final;
}

/* 2005-11-07 (meb): New and improved client id generator... Looks like Quinn had
 *                   all the tools for this, but never implemented it for the
 *                   client id.  If you want to add to the mix, pass an allocated
 *                   string through as 'x'.
 * note: this function calls new_client_id() so don't delete it!
 * 2008-05-30 (jfs): *x should be const to protect the pointer from accidental 
 *                   overwriting. the protection of the pointer's
 *                   target provided by the const qualifier is lost when
 *                   the const is thrown away by assigning it to a plain
 *                   type char* pointer.
 */
char *new_client_id_md5(const char *x)
{
     int s = 0, i = 0;

     static int tinybuflen = 2, minibuflen = 4, buflen = 8, 
                midbuflen = 16, intbuflen = 64, bigbuflen = 1024;

     unsigned int di = 0;

     char buffer[intbuflen]; // bigbuflen ];
     char minibuf[intbuflen]; // [ tinybuflen ];
     char timebuf[intbuflen]; // midbuflen ];
     char pidbuf[intbuflen]; // buflen ];
     char ipbuf[bigbuflen]; // ipbuf[ midbuflen ];
     char clientidbuf[intbuflen]; // [ midbuflen ];
     char randbuf[intbuflen]; // [ midbuflen ];

     char *digest = NULL, *digest16 = NULL;

     MD5_CTX ctx;

     snprintf(timebuf, midbuflen, "%d", (int)time(NULL));
     snprintf(pidbuf, buflen, "%d", getpid());

     strncpy(clientidbuf, new_client_id(), midbuflen);
     strncpy(ipbuf, dupsprintf("%s", Hazel_getenv("REMOTE_ADDR")), midbuflen);

     strncpy(randbuf, dupsprintf("%10.10d", my_random(87654321)), midbuflen);

     strncpy(buffer, timebuf, strlen(timebuf));
     strncat(buffer, pidbuf, strlen(pidbuf));
     strncat(buffer, ipbuf, strlen(ipbuf));
     strncat(buffer, clientidbuf, strlen(clientidbuf));
     strncat(buffer, randbuf, strlen(randbuf));

     if (x !=NULL) strncat (buffer, x, strlen(x) );
     s = strlen(buffer);

     Hazel_Digest_MD5Init(&ctx);
     Hazel_Digest_MD5Update(&ctx, buffer, s);
     Hazel_Digest_MD5Final(&ctx);

     di = sizeof(ctx.digest);
     digest = (char *)malloc(sizeof(ctx.digest) * 2 + 1);
     digest16 = (char *)malloc(17);

     *digest = 0;
     for (i = 0; i < 16 ; ++i) { 
         snprintf(minibuf, minibuflen, "%02x", ctx.digest[i]);
         strncat(digest, minibuf, tinybuflen);
     }
     /* strncat (digest, "\0", 1); */

     /* For the 16 char version if CLIENT_ID_16: TRUE is set in hazel.config */
     *digest16 = 0;
     strncat(digest16, digest, 16);

     hzdebugst("new client, buffer = [%s]; full digest = [%s]", buffer, digest);

     /* Option to return a 16 char client id or the regular 32 char */
     return get_var_as_boolean(DICT_CONFIG, "CLIENT_ID_16") ? digest16 : digest;
}

bool_t Hazel_writable_userfiles(void)
{
     if (get_var_as_boolean(DICT_ARGS, "NOWUSER"))
	  return FALSE;
     else if (get_var_as_boolean(DICT_CONFIG, "DISABLE_USERFILES"))
	  return FALSE;

     return TRUE;
}

void allocate_new_client(void)
{
     char   *id = NULL;
     int     i = 0;

     /* id = new_client_id(); */
     id = new_client_id_md5(0);

     for (i = 1000; i && client_exists(id); i--) {
	  my_free(id);
	  /* id = new_client_id(); */
	  id = new_client_id_md5(0);
     }

     if (i < 1)
	  cgidie("Unable to allocate new client-id.  Please try again later.");

     hzdebugst("assign new client-id %s", id);
     set_dict_shopper_safe("CLIENT", TYPE_STR, my_strdup(id));
     my_free(id);

/*   20130924 (meb): way obsolete
     char *fn = NULL;
     fn = get_client_fn(NULL);
     if (*fn && Hazel_writable_userfiles()) {
	  FILE *fp;

	  if ((fp = fopen(fn, "w"))) {
	       fprintf(fp, "reserved for %s%s", Hazel_getenv("REMOTE_ADDR"), MY_EOL);
	       fclose(fp);
	  }
     }
*/
     return;
}

/*
 * Get the saved client id string.
 * 
 * Return the saved canonical client id string if there is one, else
 * return NULL if no client-id has been assigned.
 */
const char *get_client_id(void)
{
     char *client = NULL;

     client = get_var_as_string(DICT_SHOPPER, "CLIENT");
     if (!*client)
	  return NULL;

     return client;
}

/* 
 * As get_client_id(), but return empty string if NULL.
 */
const char *get_client_id_string(void)
{
     char        *tmp = NULL;

     tmp = (char *)get_client_id();
     return tmp ? tmp : "";
}

char *get_client_fn(const char *client)
{
     char         *id = NULL, *udir = NULL, *fn = NULL;

     if (client && *client) {
	  id = (char *)client;
     } else {
	  id = (char *)get_client_id_string();
	  if (!*id)
	       return NULL;
     }

     udir = Hazel_get_users_path(NULL);
     fn = dupsprintf("%s/user%s.txt", udir, id);
     my_free(udir);

     return fn;
}

char *get_kept_client_fn(const char *client)
{
     char         *id = NULL, *udir = NULL, *fn = NULL;

     if (client && *client) {
	  id = (char *)client;
     } else {
	  id = (char *)get_client_id_string();
	  if (!*id)
	       return NULL;
     }

     udir = Hazel_get_users_path(NULL);
     fn = dupsprintf("%s/kept/user%s.txt", udir, id);
     my_free(udir);

     return fn;
}

/*******************************************************************/
/****** Client identification. *************************************/
/*******************************************************************/

bool_t is_cmdline_action(void)
{
     char        *bad_env = NULL, *env_str = NULL;
     Text        *words = NULL;
     TextString  *ts = NULL;
     bool_t       env_ok = TRUE;

     /* First check that more than one argument was sent.
      * HAZEL_ARGC is set way up in main to the value of
      * the int argc parameter. The first argument (0-indexed)
      * is the filename.
      * If less than one arg, it ain't from the command line. */
     if (get_var_as_integer(DICT_HAZEL, "HAZEL_ARGC", 0) < 3)
          return FALSE;

     if (get_var_as_boolean(DICT_CONFIG, "CMDLINE_FALSE"))
          return FALSE;

     /* If we get to this point, then the number of args passed
      * seem to indicate the action was of command line origin.
      *
      * Now make sure no typical HTTP environment variables
      * are present.  These are user-defined, and if set in
      * conjunction with CMDLINE_ACTIONS could cause Hazel to
      * reject some payment method responses. */
     bad_env = get_var_as_string(DICT_CONFIG, "CMDLINE_BADENV");
     if (!*bad_env)
	  return TRUE;

     words = to_words(bad_env, ';');

     for (ts = words->first; ts != NULL; ts = ts->next) {
	  if (((env_str = getenv(ts->v)) == NULL) || (!*env_str))
	       continue;

	  env_ok = FALSE;
	  break;
     }

     free_text(words);

     /* If the environment check succeeded, we're reasonably
      * sure this request was actually from the command line. */
     return env_ok;
}


char *secondlevel_and_beyond(const char *uri)
{
     char *slash = NULL, *c = NULL;
     int   dots_left = 2;

     slash = strnth(uri, 3, '/');
     if (slash == NULL)
	  slash = (char *)uri + strlen(uri);

     for (c = slash; c != uri; c--)
	  if ((*c == '.') && !--dots_left)
	       break;

     return dots_left ? NULL : c;
}

/* 
 * Return the URL from whence the client came, if and only if it was
 * definitely not a call to Hazel.  Always returns a non-NULL string
 * pointer.  This routine is conservative in that it will reject
 * anything with HAZEL_NAME in it.
 */
char *referer_not_hazel(void)
{
     char  *r = NULL;

     r = (char *)getenv("HTTP_REFERER");
     if (!r)
	  return "";

     /* Case insensitive, in case we're on NT. */
     if (striword(r, get_var_as_string(DICT_CONFIG, "HAZEL_NAME")))
	  return "";

     return r;
}

char *remote_user_hash(void)
{
     const char  *consonants = "bcdfghjklmnpqrstvwxyzBCDFGHJKLMNPQRSTVWXYZ";
     const char  *vowels = "aeiouAEIOU";
     const char  *digits = "0123456789";
     const char  *cc = "eeeiiiooooouuuuuaaaaaeeeiiiooooouuuuuaaaaa";
     const char  *vc = "bfjprbfjpr";
     const char  *nc = "aherilosuyaaherilosuya";
     const char  *dc = "cgklsdhmnx";
     const char  *dv = "aeiouaeiou";
     char        *hashseed = NULL, *hashstr = NULL, *crypted = NULL;
     char         c = '\0';
     static char *word = NULL;
     int          i = 0, j = 0, ic = 0, iv = 0, id = 0, len = 5, cons = 1;

     /* Bad static, bad. But good enough in this instance, since the
      * environment is never going to change per hit to Hazel. */
     if (word)
	  return word;

     hashseed = dupsprintf("%s%s", Hazel_getenv("REMOTE_ADDR"),
			   Hazel_getenv("HTTP_USER_AGENT"));

     hashstr = dupsprintf("%d", my_strhash(hashseed) + 12345);
     crypted = my_strdup(hashstr);

     my_free(hashseed);
     my_free(hashstr);

     word = stralloc(len);

     for (i = 0, j = 0; i < len; i++) {
	  c  = crypted[i];
	  ic = strcindex(consonants, c);
	  iv = strcindex(vowels, c);
	  id = strcindex(digits, c);

	  /*hzdebug("cons = %d; c = '%c'; ic = %d; iv = %d;", cons, c, ic, iv);*/

	  if (id)
	       word[j++] = cons ? dc[id-1] : dv[id-1];
	  else if (cons ? ic : iv)
	       word[j++] = tolower(c);
	  else if (cons && iv)
	       word[j++] = vc[iv-1];
	  else if (!cons && ic)
	       word[j++] = cc[ic-1];
	  else if ((int)c < 10)
	       word[j++] = nc[(int)c];
	  else
	       word[j++] = nc[(int)c % 10];

	  cons = !cons;
     }
     word[j] = 0;
     word[0] = toupper(word[0]);

     my_free(crypted);
     return word;
}

void save_previous_non_hazel_referer(void)
{
     char   *r = NULL;

     r = referer_not_hazel();
     if (!*r)
	  return;

     set_dict_shopper_safe("LAST_STATIC_REFERER", TYPE_STR, my_strdup(r));
}

char *previous_non_hazel_referer(void)
{
     return get_var_as_string(DICT_SHOPPER, "LAST_STATIC_REFERER");
}

void clear_previous_non_hazel_referer(void)
{
     set_dict_shopper_safe("LAST_STATIC_REFERER", TYPE_STR, my_strdup(""));
}

/*
 * Return a string describing what Hazel's BACK action should do.
 * If stribeg with http, redirect to a static page.  Otherwise,
 * to_fields the string into DICT_SHOPPER and repeat the action.
 */
char *read_history(void)
{
     char  *r = NULL;

     /* FIXME: In the case referer is an ftp:, file: or other
      * non-http URL. */
     r = previous_non_hazel_referer();
     if (*r)
	  return r;

     return get_var_as_string(DICT_SHOPPER, "LAST_BACKABLE_ACTION");
}

/* 
 * Write data describing an action which can be repeated via the BACK
 * action.  The `info' parameter must be a strdup'd string!
 */
void write_history(char *info)
{
     clear_previous_non_hazel_referer();
     set_dict_shopper_safe("LAST_BACKABLE_ACTION", TYPE_STR, info);
}

/* 
 * Pass to state-tracking mechanism to determine whether this
 * is the continuation of a shopper session.
 * 
 * Return TRUE if client has been identified, return FALSE otherwise.
 */
bool_t identify_client(void)
{
     if (find_passed_client()) {
	  /* Bless any pre-read client and return triumphant. */
	  bless_preread_client();
	  return TRUE;
     }

     /* We didn't find a passed CLIENT, so allocate a new one. */
     allocate_new_client(); /* identify_client() */
     return FALSE;
}

void initialize_client(void)
{
     char      *tmp_str = NULL;

     set_var(DICT_HAZEL, "DATE", TYPE_STR,
	     dupsprintf("%s", my_strdatetime(NULL)));

     tmp_str = get_var_as_string(DICT_SHOPPER, "ACTION");
     if (tmp_str && *tmp_str) /* memory already created */
	  set_dict_shopper_safe("ACTION", TYPE_STR, 
		UPPERCASE(tmp_str));

     initialize_action_url();
}

void set_client_http_data(void)
{
     char  *tmp = NULL, *ua = NULL;
     char  *ru = NULL, *ra = NULL, *rp = NULL, *rh = NULL, *rf = NULL;

     /** Load up the environmental stuff we'll need. **/
     tmp = getenv("REMOTE_USER");
     ru = tmp ? tmp : "";
     tmp = getenv("REMOTE_ADDR");
     ra = tmp ? tmp : "";
     tmp = getenv("REMOTE_PORT");
     rp = tmp ? tmp : "";
     tmp = getenv("REMOTE_HOST");
     rh = tmp ? tmp : "";
     tmp = getenv("HTTP_USER_AGENT");
     ua = tmp ? tmp : "";
     tmp = getenv("HTTP_REFERER");
     rf = tmp ? tmp : "";

     /** Copy some common HTTP ENVironment variables to the %HZH **/
     /** namespace for reference in served templates. **/
     transfer_env("REMOTE_USER", NULL);
     transfer_env("REMOTE_HOST", NULL);
     transfer_env("REMOTE_ADDR", NULL);
     transfer_env("HTTP_USER_AGENT", NULL);
     transfer_env("HTTP_REFERER", NULL);

     if (!get_var_as_boolean(DICT_CONFIG, "MINIMAL_USER_FILES")) {
	  set_dict_shopper_safe("REMOTE_USER", TYPE_STR, my_strdup(ru));
	  set_dict_shopper_safe("REMOTE_HOST", TYPE_STR, my_strdup(rh));
	  set_dict_shopper_safe("REMOTE_ADDR", TYPE_STR, my_strdup(ra));
	  set_dict_shopper_safe("HTTP_USER_AGENT", TYPE_STR, my_strdup(ua));
	  set_dict_shopper_safe("HTTP_REFERER", TYPE_STR, my_strdup(rf));
     }

     /* If we don't already have an %HZE_ORIGIN, populate it
      * with these environment variables. */
     if (!get_var(DICT_SHOPPER, "ORIGIN")) {
	  /** FIXME: Maybe ORIGIN should be left out if MINIMAL_USER_FILES? **/
	  set_dict_shopper_safe("ORIGIN", TYPE_STR,
		  dupsprintf("%s@%s:%s <%s> ; %s via %s", ru,ra,rp,rh,ua,rf));

	  if (!get_var_as_boolean(DICT_CONFIG, "MINIMAL_USER_FILES")) {
	       set_dict_shopper_safe("BROWSER_ID", TYPE_STR, my_strdup(ua));
	       set_dict_shopper_safe("SHOPPER_ID", TYPE_STR,
		       my_strdup(*rh ? rh : ra));
	       set_dict_shopper_safe("REFERER", TYPE_STR, my_strdup(rf));
	  }
     }
}

/* 
 * Transfer the value of the given environment key
 * into the DICT_HAZEL %HZH hash.  If it's NULL, set TYPE_NULL. 
 */
void transfer_env(const char *key, const char *newkey)
{
     char *val = NULL;

     val = (char *)getenv(key);
     if (!val)
	  val = "";

     if (!newkey)
	  newkey = key;

     set_var(DICT_HAZEL, newkey, TYPE_STR, my_strdup(val));
}

char *get_http_user_id(void)
{
     char *p = NULL;

     p = (char *)getenv("REMOTE_USER");
     if (p == NULL) {
	  p = (char *)getenv("REMOTE_HOST");
	  if (p == NULL) {
	       p = (char *)getenv("REMOTE_ADDR");
	  }
     }

     return p;
}


/*******************************************************************/
/****** Client product selection maintenance routines. *************/
/*******************************************************************/

/* 
 * Remove all zero-quantity selections from the SELECTED chain.
 * It would be more readable (but less efficient) to use unset_var
 * here. It should probably be used for the sake of modularity. 
 */
void weed_selected(void)
{
     Var   *p, *next = NULL;

     p = DICT_SELECTED;
     p = p->next;

     while (p) {
	  if (var_as_integer(p, 0) > 0) {
	       p = p->next;

	       continue;
	  }

	  next = p->next;
	  (p->prev)->next = next;   

	  if (next != NULL)
	       next->prev = p->prev;

	  free_var(p);

	  p = next;
     }
}

/* 
 * Remove all selections from the selected chain.
 */
void nuke_selected(void)
{
     Var   *p = NULL;

     p = DICT_SELECTED;
     if (p->next == NULL)
	  return;

     nuke_var(p->next);
     p->next = NULL;
}

bool_t ship_same_as_bill(void)
{
     Var    *v = NULL, *bill = NULL;
     char   *field = NULL;

     for (v = DICT_SHOPPER->next; v != NULL; v = v->next) {
	  if (!stribeg(v->name, "SHIP_"))
	       continue;

	  field = dupsprintf("BILL_%s", v->name + 5);
	  bill = get_var(DICT_SHOPPER, field);
	  my_free(field);

	  if ((bill != NULL) && (!strisame(var_as_string(bill), var_as_string(v))))
	       return FALSE;
     }

     return TRUE;
}


/*******************************************************************/
/***** Invoice Utilities *******************************************/
/*******************************************************************/

void mail_invoice(const char *fn, const char *to_field,
		  const char *reply_to_field, bool_t encrypt)
{
     Var        *headers = NULL, *parms = NULL;
     TextString *ts = NULL;
     Text       *body = NULL;
     char       *tmp = NULL;
     char       *store_email = NULL, *reply_to = NULL, *subj_field = NULL;
     int         result = 0;

     headers = new_var("Mail-Headers");

     subj_field = get_var_as_string(DICT_CONFIG, "ORDER_SUBJECT");
     if (!*subj_field)
	  subj_field = "%HZM_STORE_NAME Hazel Order";

     subj_field  = hzmlsub(subj_field);

     store_email = get_var_as_string(DICT_CONFIG, "STORE_EMAIL");

     if ((reply_to_field == NULL) || (*reply_to_field))
	  reply_to = (char *)reply_to_field;
     else if (*store_email)
	  reply_to = store_email;
     else
	  reply_to = NULL;

     set_var(headers, "To", TYPE_STR, my_strdup(to_field));

     set_var(headers, "Subject", TYPE_STR, my_strdup(subj_field));

     if (reply_to != NULL)
	  set_var(headers, "From", TYPE_STR, my_strdup(reply_to));

     if (reply_to != NULL)
	  set_var(headers, "Reply-To", TYPE_STR, my_strdup(reply_to));

     if (*store_email)
	  set_var(headers, "Errors-To", TYPE_STR, my_strdup(store_email));

     tmp = get_var_as_string(DICT_CONFIG, "STORE_HOMEPAGE");
     if (*tmp)
	  set_var(headers, "X-URL", TYPE_STR, my_strdup(tmp));

	if (*store_email)
		set_var(headers, "Return-Path", TYPE_STR, my_strdup(store_email));
	else if (reply_to != NULL)
		set_var(headers, "Return-Path", TYPE_STR, my_strdup(reply_to));

     body = render_HZML_Invoice(fn);
     /* run it through the first time to slurp in any included headers
      * we'll run it through again if we did any encrypting, to catch
      * the smime headers */
     body = process_email_template(body, headers, TRUE);

     if (encrypt) {
	  parms = create_var(NULL, "HEADERS", create_value(TYPE_VAR, headers),
			     "BODY", create_value(TYPE_TEXT, body), NULL);
	  if (poll_plugins("plugin_encrypt_mail", parms) == PLUGIN_HANDLED) {
		hzdebug("Store Invoice mail was encrypted.");

		/* Extract out the potentially updated headers and encrypted body */
		headers = get_var_as_var(parms, "HEADERS");
		body = get_var_as_text(parms, "BODY");

		/* Strip leading spaces off.
		for (ts = body->first; ts; ts = ts->next)
			if (strwhite(ts->v))
				text_delete(body, ts);
			else
				break;
		*/

		/*body = process_email_template(body, headers, TRUE);*/
	  }
     }

     result = my_send_mail(headers, body);
     if (result)
	  cgidie("Failed to send order invoice e-mail to %s.", to_field);

     nuke_var(headers);
     free_text(body);
     my_free(subj_field);
}

void save_invoice(void)
{
     FILE       *fp = NULL;
     Text       *rendered = NULL;
     Var	*parms = NULL;
     char       *tmp = NULL, *fn = NULL;
     char       *orders_dir = NULL, *orders_fn = NULL, *format = NULL;

     orders_dir = Hazel_get_orders_path(NULL);
     if (fn_exists(orders_dir, "r"))
	  format = "FILE";
     else
	  format = get_var_as_string(DICT_CONFIG, "ORDERS_DB_FORMAT");

     my_free(orders_dir);

     if (strisame(format, "FILE")) {
	  save_invoice_file();
	  return;
     }

     tmp = get_var_as_string(DICT_CONFIG, "ORDERS_DB");
     if (!(*tmp))
	  return;

     orders_fn = dupsprintf("%s/%s",
			    get_var_as_string(DICT_CONFIG, "CAT_DIR"), tmp);

     if (strisame(format, "IPT")) {
	  save_invoice_IPT(orders_fn);
     } else if (strisame(format, "TABS")) {
	  TextString  *ts;

	  fn = get_template_pathname("order_format.txt");
	  rendered = render_HZML_Invoice(fn);
	  my_free(fn);

	  if (!(fp = fopen(orders_fn, "a")))
	       cgidie("Failed to open orders database (%s) for appending.",
		      orders_fn);

	  fp_lock_debug(fp, FLOCK_WRITE, orders_fn);

	  for (ts = rendered->first; ts != NULL; ts = ts->next) {
	       tmp = my_strdup(ts->v);

	       trimr_ws(tmp);
	       chrsub(tmp, '\011', ' ');
	       chrsub(tmp, '\012', '+');
	       chrsub(tmp, '\015', '+');

	       fprintf(fp, "%s\t", tmp);

	       my_free(tmp);
	  }

	  free_text(rendered);

	  fprintf(fp, "%s", MY_EOL);

	  fp_lock_debug(fp, FLOCK_UNLOCK, orders_fn);
	  fclose(fp);
     } else {
	  fn = get_template_pathname("order_format.txt");
	  rendered = render_HZML_Invoice(fn);
	  my_free(fn);

	  /* poll for possible order encryption right here */
	  parms = create_var(NULL, "ORDER", create_value(TYPE_TEXT, rendered), NULL);
	  poll_plugins("plugin_encrypt_order", parms);

	  if (!(fp = fopen(orders_fn, "a")))
	       cgidie("Failed to open orders database (%s) for appending.",
		      orders_fn);

	  fp_lock_debug(fp, FLOCK_WRITE, orders_fn);

	  text_fprint(fp, rendered);
	  free_text(rendered);

	  fp_lock_debug(fp, FLOCK_UNLOCK, orders_fn);
	  fclose(fp);
     }

     fn_protect(orders_fn);
     my_free(orders_fn);
}

void save_invoice_file(void)
{
     FILE       *fp = NULL;
     Text       *rendered = NULL;
     Var	*parms = NULL;
     char       *fn = NULL, *order_fn = NULL, *order_id = NULL;

     order_id = get_var_as_string(DICT_SHOPPER, "ORDER_ID");
     if (!*order_id)
	  cgidie("Cannot save order file without an order-id.");

     order_fn = Hazel_get_orders_path(order_id);

     fn = get_template_pathname("order_format.txt");
     rendered = render_HZML_Invoice(fn);
     my_free(fn);

     /* poll for possible order encryption right here */
     parms = create_var(NULL, "ORDER", create_value(TYPE_TEXT, rendered), NULL);
     poll_plugins("plugin_encrypt_order", parms);
     
     if (!(fp = fopen(order_fn, "w")))
	  cgidie("Failed to open order file (%s) for writing.", order_fn);

     fp_lock_debug(fp, FLOCK_WRITE, order_fn);

     text_fprint(fp, rendered);
     free_text(rendered);

     fp_lock_debug(fp, FLOCK_UNLOCK, order_fn);
     fclose(fp);

     fn_protect(order_fn);
     my_free(order_fn);
}

void save_invoice_IPT(const char *order_db)
{
     FILE    *fp  = NULL;
     char    *the_date = NULL;
     char     buff[MAX_ORDER_FILE_LINE_LEN];
     Var     *item = NULL, *p = NULL, *olditem = NULL;
     int      h_count = 0, d_count = 0, i_count = 0;
     char    *header = NULL, *htemplate = NULL, *dtemplate = NULL;
     char    *footer = NULL, *parsed = NULL;

     the_date = get_IPT_date(time(NULL));
     set_var(DICT_CONFIG, "DATE_IPT", TYPE_STR, my_strdup(the_date));

     header = hzmlsub(get_var_as_string(DICT_CONFIG, "IPT_HEADER"));
     htemplate = get_var_as_string(DICT_CONFIG, "IPT_HTEMPLATE");
     dtemplate = get_var_as_string(DICT_CONFIG, "IPT_DTEMPLATE");

     /*hzerror("Opening orders file \"%s\" ...", order_db);*/

     if (!(fp = fopen(order_db, "r"))) {
	  if (!(fp = fopen(order_db, "w")))
	       cgidie("Failed to create new IPT-format orders file %s.", order_db);
	  fp_lock_debug(fp, FLOCK_WRITE, order_db);
	  fprintf(fp, "%s%s", header, MY_EOL);
     } else {
	  Text   *orders;

	  fp_lock_debug(fp, FLOCK_READ, order_db);

	  /* Create a new Text structure to hold previous orders */
	  orders = new_text(NULL);

	  /* Ignore the first line */
	  my_fgets(buff, MAX_ORDER_FILE_LINE_LEN, fp);

	  /* Save the file to a Text structure, and hope it isn't too big */
	  while (my_fgets(buff, MAX_ORDER_FILE_LINE_LEN, fp)) {
	       if (*buff == 'H')
		    h_count++;
	       else if (*buff == 'D')
		    d_count++;
	       else /* malformed, thus end of file */
		    break;

	       text_addstring(orders, my_strdup(buff));
	  }

	  /* Close it */
	  fp_lock_debug(fp, FLOCK_UNLOCK, order_db);
	  fclose(fp);

	  /* Re-open it in write mode */
	  if (!(fp = fopen(order_db, "w")))
	       cgidie("Failed to update IPT-format orders file %s.", order_db);

	  /* Write the header line */
	  fp_lock_debug(fp, FLOCK_WRITE, order_db);
	  fprintf(fp, "%s%s", header, MY_EOL);

	  /* Write the previous orders */
	  text_fprint(fp, orders);
	  free_text(orders);

	  /* Ready for the rest! */
     }


     /*hzerror("Opened, initialized, writing ...");*/

     /* Write the new billing and shipping info */
     h_count++;
     set_var(DICT_CONFIG, "IPT_HCOUNT", TYPE_NUM, h_count);

     parsed = hzmlsub(htemplate);
     fprintf(fp, "%s%s", parsed, MY_EOL);
     my_free(parsed);

     /* Write the new items */
     for (p = DICT_SELECTED->next; p != NULL; p = p->next) {
	  item = get_product_root(p->name);
	  if (item == NULL)
	       continue;

	  d_count++;
	  i_count++;

	  set_var(item, "IPT_SEQ", TYPE_NUM, i_count);

	  olditem = current_product(NULL);
	  current_product(item);
	  parsed = hzmlsub(dtemplate);
	  current_product(olditem);

	  fprintf(fp, "%s%s", parsed, MY_EOL);
	  my_free(parsed);
     }

     set_var(DICT_CONFIG, "IPT_DCOUNT", TYPE_NUM, d_count);
     set_var(DICT_CONFIG, "IPT_TCOUNT", TYPE_NUM, d_count + h_count);

     footer = hzmlsub(get_var_as_string(DICT_CONFIG, "IPT_FOOTER"));
     fprintf(fp, "%s%s", footer, MY_EOL);

     fp_lock_debug(fp, FLOCK_UNLOCK, order_db);
     fclose(fp);

     my_free(header);
     my_free(footer);
     my_free(htemplate);
     my_free(dtemplate);
}

char *get_IPT_date(time_t seconds)
{
     static char timeIPT[16] = "";  /* YYMMDDhhmmss */
     struct tm  *mytime = NULL;

     if (*timeIPT)
	  return timeIPT;

     mytime = localtime(&seconds);

     sprintf(timeIPT, "%2.2d%2.2d%2.2d%2.2d%2.2d%2.2d",
	     mytime->tm_year, mytime->tm_mon+1, mytime->tm_mday,
	     mytime->tm_hour, mytime->tm_min, mytime->tm_sec);

     return timeIPT;
}

void derive_invoice_subs(void)
{
     static char  *pi = NULL;

     if (pi != NULL)
	  return;

     pi = get_var_as_string(DICT_SHOPPER, "PAYMENT_INFO");
     if (!*pi)
	  pi = hzmlsub("%HZE_CREDIT_CODE (%HZE_CREDIT_TYPE; expires %HZE_CREDIT_MONTH/%HZE_CREDIT_YEAR), issued to \"%HZE_CREDIT_NAME\"");

     set_var(DICT_HAZEL, "PAYMENT_INFO", TYPE_STR, pi);
}

Text *render_HZML_Invoice(const char *fn)
{
     Text *rendered = NULL;

     derive_invoice_subs();

     rendered = render_HZML_File(fn);
     if (rendered == NULL)
	  cgidie("Failed to open order invoice template \"%s\".", fn);

     return rendered;
}

Text *process_email_template(Text *rendered, Var *headers,
			     bool_t delete_found_headers)
{
     TextString  *ts = NULL;
     char        *r = NULL, *linedup = NULL;
     bool_t       gotaheader = FALSE;
     ColonBlow    f;
     Var         *oldheader = NULL;

     if (!get_var_as_boolean(DICT_CONFIG, "REPLACE_EMAIL_HEADERS"))
	  return rendered;

     for (ts = rendered->first; ts != NULL; ts = ts->next) {
	  if (strwhite(ts->v)) {
	       if (gotaheader)
		    text_delete(rendered, ts);

	       break;
	  }

	  r = strchr(ts->v, ':');
	  if (r == NULL)
	       break;

	  linedup = my_strdup(ts->v);

	  /* No colon, no header. */
	  if (explode_colon(":", 0, linedup, &f)) {
	       my_free(linedup);
	       break;
	  }

	  /* Spaces in key, no header. */
	  if (strchr(f.key, ' ') != NULL) {
	       my_free(linedup);
	       break;
	  }

	  oldheader = get_var_case_insensitive(headers, f.key);
	  if (oldheader != NULL)
	       var_value_set(oldheader, TYPE_STR, my_strdup(f.val));
	  else
	       set_var(headers, f.key, TYPE_STR, my_strdup(f.val));

	  gotaheader = TRUE;

	  if (delete_found_headers)
	       text_delete(rendered, ts);
     }

     return rendered;
}
