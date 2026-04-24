
#include "ham_orders.h"

/*******************************************************************/
/***** Definitions *************************************************/
/*******************************************************************/

/*******************************************************************/
/***** Declarations ************************************************/
/*******************************************************************/

List *HAM_orders_find_all_fields(char **result);
char *HAM_slurp_next_order(FILE *fp, const char *oid, bool_t single);

/*******************************************************************/
/***** Code ********************************************************/
/*******************************************************************/

char *HAM_purge_deleted_orders(void)
{
     char        *err = NULL, *oid = NULL;
     char        *fn = NULL, *orderdir = NULL, *trashdir = NULL, *ext = NULL;
     Text        *allfiles = NULL;
     TextString  *ts = NULL;
     int          totalpurged = 0;

     orderdir = Hazel_get_orders_path(NULL);
     trashdir = Hazel_get_trash_orders_path(NULL);
     my_free(orderdir);
     
     allfiles = fn_ls(trashdir);
     if (!allfiles) {
	  err = dupsprintf("no orders found in trash folder %s", trashdir);
	  my_free(trashdir);
	  return err;
     }
     
     for (ts = allfiles->first; ts; ts = ts->next) {
	  ext = striend(ts->v, ".txt");
	  if (!ext)
	       continue;

	  oid = strdupuntil(ts->v, ext);
	  if (fn_safe(oid)) {
	       fn = dupsprintf("%s/%s", trashdir, ts->v);
	       if (!fn_delete(fn))
		    totalpurged++;
	       my_free(fn);
	  }

	  my_free(oid);
     }

     if (!totalpurged)
	  err = dupsprintf("no orders deleted from trash folder %s", trashdir);

     my_free(trashdir);

     return err;
}

char *HAM_trash_order_file(const char *oid)
{
     char   *origpath = NULL, *destpath = NULL;
     char   *origfile = NULL, *destfile = NULL;
     char   *err = NULL;

     if (!fn_safe(oid))
	  return dupsprintf("%s is an invalid order-id", oid);

     origpath = Hazel_get_orders_path(NULL);
     origfile = dupsprintf("%s/%s.txt", origpath, oid);
     destpath = Hazel_get_trash_orders_path(NULL);
     destfile = dupsprintf("%s/%s.txt", destpath, oid);
     my_free(origpath);

     if (!fn_exists(destpath, "r") && fn_mkdir(destpath, FALSE))
	  err = dupsprintf("failed to create trash folder %s", destpath);
     else if (fn_rename(origfile, destfile))
	  err = dupsprintf("failed to move order %s into trash", oid);

     my_free(origfile);
     my_free(destfile);
     my_free(destpath);

     return err;
}

char *HAM_restore_order(const char *oid)
{
     char   *origpath = NULL, *destpath = NULL;
     char   *origfile = NULL, *destfile = NULL;
     char   *err = NULL;

     if (!fn_safe(oid))
	  return dupsprintf("%s is an invalid order-id", oid);

     destpath = Hazel_get_orders_path(NULL);
     destfile = dupsprintf("%s/%s.txt", destpath, oid);
     origpath = Hazel_get_trash_orders_path(NULL);
     origfile = dupsprintf("%s/%s.txt", origpath, oid);
     my_free(origpath);

     if (fn_rename(origfile, destfile))
	  err = dupsprintf("failed to restore order %s from trash", oid);

     my_free(origfile);
     my_free(destfile);
     my_free(destpath);

     return err;
}

char *HAM_trash_order(const char *oid)
{
     char   *origfile = NULL;
     char   *err = NULL;

     origfile = Hazel_get_orders_path(oid);
     
     if (fn_exists(origfile, "r"))
	  err = HAM_trash_order_file(oid);
     else
	  err = dupsprintf("order not found in %s", origfile);

     my_free(origfile);

     return err;
}

char *HAM_slurp_next_order(FILE *fp, const char *oid, bool_t single)
{
     Var        *order = NULL;
     char        buffer[MY_MAX_STRING+1] = "";
     char       *returnoid = NULL, *skuid = NULL;
     bool_t      getting_items = FALSE;
     Stream     *selected = NULL;
     ColonBlow   f;

     order = new_var(oid);
     selected = new_stream(0);

     while (my_fgets(buffer, MY_MAX_STRING, fp)) {
	  if (strbeg(buffer, "[SELECTED]")) {
	       getting_items = TRUE;
	  } else if (getting_items && strbeg(buffer, "[")) {
	       getting_items = FALSE;
	  } else if (explode_colon(":", 0, buffer, &f)) {
	       continue;
	  } else if (!single && strsame(f.key, "ORDER_ID")) {
	       returnoid = my_strdup(f.val);
	       break;
	  } else if (getting_items) {
	       if (strbeg(f.key, "PRODUCT_")) {
		    skuid = f.key;
		    skuid += 8;
	       } else {
		    skuid = f.key;
	       }

	       stream_printf(selected, ";%s:%s", skuid, f.val);
	  } else {
	       set_var(order, f.key, TYPE_STR, my_strdup(f.val));
	  }
     }

     if (!get_var_as_boolean(order, "SELECTED"))
	  set_var(order, "SELECTED", TYPE_STR, empty_stream(selected));
     else
	  free_stream(selected);

     /*hzdebug("adding oid %s", oid);*/
     set_var(order, "ORDER_ID", TYPE_STR, my_strdup(oid));
     set_var(DICT_ORDERS, oid, TYPE_VAR, order);

     return returnoid;
}

void HAM_annotate_orders(void)
{
     Var   *oids = NULL, *order = NULL;
     char  *exporthistoryfn = NULL;
     FILE  *exporthistoryfp = NULL;

     exporthistoryfn = HAM_get_user_pathname(HAM_uid(), "exportedoid.txt");
     exporthistoryfp = fopen(exporthistoryfn, "rt");
     my_free(exporthistoryfn);

     if (!exporthistoryfp)
	  return;

     oids = new_var(NULL);
     fp_parse_prefs(exporthistoryfp, oids, TRUE);

     for (order = DICT_ORDERS->next; order; order = order->next)
	  set_var(var_as_var(order), "HAM_LAST_EXPORTED", TYPE_STR,
		  my_strdup(get_var_as_string(oids, var_name(order))));

     nuke_var(oids);
}

char *HAM_fill_orders_from_orders_file(const char *whichoid)
{
     char      *ordersfn = NULL, *oid = NULL, *returnoid = NULL;
     char      *foundit = NULL;
     char      *fn = NULL, buffer[MY_MAX_STRING+1];
     ColonBlow  f;
     FILE      *fp = NULL;

     ordersfn = get_var_as_string(DICT_CONFIG, "ORDERS_DB");
     if (!*ordersfn)
	  ordersfn = "orders.txt";

     fn = dupsprintf("%s/%s",
	  get_var_as_string(DICT_CONFIG, "CAT_DIR"), ordersfn);
     my_free(ordersfn);

     fp = fopen(fn, "rt");
     my_free(fn);

     if (!fp)
	  return foundit;  /** initialized as NULL above **/

     fp_lock_debug(fp, FLOCK_READ, fn);

     /** This main loop serves only to skip over the lines of unwanted **/
     /** orders.  See inner loop for actual order slurpage. **/
     while (!foundit && my_fgets(buffer, MY_MAX_STRING, fp)) {
	  if (explode_colon(":", 0, buffer, &f))
	       continue;
	  if (!strsame(f.key, "ORDER_ID"))
	       continue;

	  oid = my_strdup(f.val);

	  if (whichoid && strisame(oid, whichoid)) {
	       foundit = my_strdup(oid);
	  } else if (whichoid) {
	       my_free(oid);
	       continue;
	  }

	  hzdebug("oid=\"%s\"; whichoid=\"%s\"; strisame? %d;",
		  oid, whichoid, strisame(oid, whichoid));

	  /** Set returnoid to oid, which we free after the loop below. **/
	  returnoid = oid;

	  /** Each iteration of this loop slurps in the current order **/
	  /** and returns the oid of the next one in the file. **/
	  while ((returnoid = HAM_slurp_next_order(fp, returnoid, FALSE))) {
	       hzdebug("returnoid = %s;", returnoid);
	       if (!returnoid)
		    break;  /** end of file **/
	       else if (whichoid && strisame(returnoid, whichoid))
		    foundit = my_strdup(oid);  /** mark found, continue **/
	       else if (whichoid)
		    break;  /** the next record isn't what we want **/
	       else
		    ; /** we're interested in the next order, so continue **/
	  }

	  my_free(oid);
     }
     
     fp_lock_debug(fp, FLOCK_UNLOCK, fn);
     fclose(fp);

     return foundit;
}

char *HAM_fill_orders_from_orders_folder(const char *whichoid, bool_t trash)
{
     char        *oid = NULL;
     char        *foundit = NULL;
     char        *fn = NULL, *order_dir = NULL, *ext = NULL;
     Var         *order = NULL;
     Text        *allfiles = NULL;
     TextString  *ts = NULL;
     FILE        *fp = NULL;

     if (trash)
	  order_dir = Hazel_get_trash_orders_path(NULL);
     else
	  order_dir = Hazel_get_orders_path(NULL);

     allfiles = fn_ls(order_dir);
     if (!allfiles) {
	  my_free(order_dir);
	  return FALSE;
     }

     for (ts = allfiles->first; ts && !foundit; ts = ts->next) {
	  ext = striend(ts->v, ".txt");
	  if (!ext)
	       continue;

	  oid = strdupuntil(ts->v, ext);

	  if (whichoid && strisame(oid, whichoid)) {
	       foundit = my_strdup(oid);
	  } else if (whichoid) {
	       my_free(oid);
	       continue;
	  }

	  fn = dupsprintf("%s/%s", order_dir, ts->v);
	  if ((fp = fopen(fn, "rt"))) {
	       fp_lock_debug(fp, FLOCK_READ, fn);

	       HAM_slurp_next_order(fp, oid, TRUE);

	       fp_lock_debug(fp, FLOCK_UNLOCK, fn);
	       fclose(fp);

	       if (trash && (order = get_var_as_var(DICT_ORDERS, oid)))
		    set_var(order, "HAM_DELETED", TYPE_STR,
			    my_strdup(my_strdatetime(NULL)));
	  } else {
	       hzdebug("failed to open order file %s", fn);
	  }

	  my_free(fn);
	  my_free(oid);
     }

     my_free(order_dir);

     return foundit;
}

void HAM_fill_orders(const char *oid)
{
     char  *foundit = NULL;

     if ((foundit = HAM_fill_orders_from_orders_file(oid)))
	  my_free(foundit); /** true return means all were found **/
     else if (HAM_fill_orders_from_orders_folder(oid, FALSE))
	  my_free(foundit); /** true return means all were found **/
     else if (HAM_fill_orders_from_orders_folder(oid, TRUE))
	  my_free(foundit); /** true return means all were found **/

     HAM_annotate_orders();
}

char *HAM_orders_export(const char *fn_new, const char *format)
{
     FILE       *fp_new = NULL;
     char       *err = NULL;
     char       *outline = NULL;
     List       *fieldnames = NULL;
     Var        *order = NULL;
     char       *(*HAM_orders_export_line)(List *fieldnames, Var *order);

     if (strisame(format, "CSV"))
	  HAM_orders_export_line = HAM_export_line_csv;
     else if (strisame(format, "TAB"))
	  HAM_orders_export_line = HAM_export_line_tab;
     else 
	  HAM_orders_export_line = NULL;

     if (!(fp_new = fopen(fn_new, "w")))
	  err = dupsprintf("failed to open export orders file %s", fn_new);

     if (err) {
	  if (fp_new)
	       fclose(fp_new);
	  return err;
     }

     HAM_fill_orders(NULL);

     if (HAM_orders_export_line) {
	  fieldnames = HAM_orders_find_all_fields(&err);
	  if (err) {
	       if (fieldnames) { free_list(fieldnames); }
	       fclose(fp_new);

	       return err;
	  }

	  outline = HAM_orders_export_line(fieldnames, NULL);
	  fprintf(fp_new, "%s%s", outline, MY_EOL);
	  /*hzdebug("%s", outline);*/
	  my_free(outline);

	  for (order = DICT_ORDERS->next; order; order = order->next) {
	       outline = HAM_orders_export_line(fieldnames, var_as_var(order));
	       fprintf(fp_new, "%s%s", outline, MY_EOL);
	       /*hzdebug("%s", outline);*/
	       my_free(outline);
	  }

	  free_list(fieldnames);
     } else {
	  char   *formatfile = NULL;
	  Text   *rendered = NULL;

	  formatfile = HAM_get_system_pathname(
	       "templates/export_orders_format.txt");

	  rendered = render_HZML_File(formatfile);

	  /*hzdebug("formatfile=%s; rendered=%p;", formatfile, rendered);*/

	  if (rendered) {
	       text_fprint(fp_new, rendered);
	  } else {
	       err = dupsprintf("failed to open export template %s", formatfile);
	  }

	  my_free(formatfile);
     }

     fclose(fp_new);

     if (1) {
	  List  *oidlist = NULL;
	  char  *exporthistoryfn = NULL;
	  FILE  *exporthistoryfp = NULL;

	  /* This should be filled in to write a log of order-ids
	   * keyed to the time, which can later be deleted.  Maybe
	   * also save a filesize and other export details for display
	   * to the shopkeeper when deciding which to kill. */

	  oidlist = var_list_keys(DICT_ORDERS);
	  exporthistoryfn = HAM_get_user_pathname(HAM_uid(),
						  "exportedoid.txt");
	  exporthistoryfp = fopen(exporthistoryfn, "at");
	  if (exporthistoryfp) {
	       char  *exportdatestring = NULL;
	       Value *v = NULL;
	       int    i = 0;
	  
	       exportdatestring = my_strdatetime(NULL);

	       for (i = 0; (v = list_fetch(oidlist, i)); i++)
		    fprintf(exporthistoryfp, "%s:%s\n", value_as_string(v),
			    exportdatestring);

	       fclose(exporthistoryfp);
	       my_free(exportdatestring);
	  } else {
	       hzerror("failed to write to export history file %s", exporthistoryfn);
	  }

	  free_list(oidlist);
     }

     return err;
}

List *HAM_orders_find_all_fields(char **result)
{
     char       *fn = NULL, *err = NULL;
     FILE       *fp = NULL;
     Var        *fieldhash = NULL;
     List       *fieldnames = NULL;
     char        buffer[MAX_ORDER_FILE_LINE_LEN + 1];
     ColonBlow   f;

     fn = get_template_pathname("order_format.txt");
     if (!(fp = fopen(fn, "r")))
	  err = dupsprintf("failed to open order format file %s", fn);
     my_free(fn);

     if (err) {
	  *result = err;
	  return NULL;
     }

     fieldhash = new_var(NULL);

     while (my_fgets(buffer, MAX_ORDER_FILE_LINE_LEN, fp))
          if (explode_colon(":", '#', buffer, &f))
	       continue;
	  else
	       set_var(fieldhash, f.key, TYPE_STR, my_strdup(f.val));

     fieldnames = var_list_keys(fieldhash);
     nuke_var(fieldhash);

     return fieldnames;
}
