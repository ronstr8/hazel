
/*******************************************************************/
/***** General Functions for HAM ***********************************/
/*******************************************************************/

#include "ham_sys.h"

/*******************************************************************/
/***** Local Definitions *******************************************/
/*******************************************************************/

void HAM_scrub_user_prefs(Var *namespace);

/*******************************************************************/
/***** HAM Utilities ***********************************************/
/*******************************************************************/

#define HAM_TEST_FILENAME   "./ham.deleteme"

/*
 * If Hazel cannot read her current directory or append to her config
 * file in the current directory, return an error saying as much.
 * 
 * If all seems OK, return NULL.
 */
char *HAM_is_improperly_permed(void)
{
     Text  *files = NULL;
     FILE  *fp = NULL;

     files = fn_ls(".");
     if (!files)
	  return "failed test read of current directory";
     free_text(files);

     fp = fopen(HAM_TEST_FILENAME, "w");
     if (!fp)
	  return "failed test write of " HAM_TEST_FILENAME;
     fclose(fp);
     fn_delete(HAM_TEST_FILENAME);

     return NULL;
}

/*
 * If directory `path' does not exist, create it.
 * If it exists but isn't a directory, fail.
 * 
 * Return char* description of error on failure, NULL on success.
 */
char *HAM_ensure_dir_exists(const char *path, bool_t openrx)
{
     Text  *files = NULL;
     int    result = 0;

     hzdebug("HAM_ensure_dir_exists(%s, %d);", path, openrx);
     files = fn_ls(path);
     if (files) {
	  /* it exists, so just make sure it's openrx or not */
	  if (!openrx)
	       fn_protect_dir(path);

	  free_text(files);
	  return NULL;
     }

     result = fn_mkdir(path, openrx);
     if (!result)
	  return NULL;

     return dupsprintf("failed to create directory %s", path);
}

/*
 * Attempts backup filenames ${FN}.[0-9]. If all filenames already
 * exist, return the oldest existing backup filename.
 */
char *HAM_generate_backup_filename(const char *fn)
{
     char   *fn_new = NULL, *fn_oldest = NULL;
     int     i = 0;
     time_t  oldest = time(NULL), lastmod = time(NULL);

     for (i = 0; i < 10; i++) {
	  fn_new = dupsprintf("%s.%d", fn, i);

	  if (!fn_exists(fn_new, "r"))
	       break;


	  if ((lastmod = fn_lastmod(fn_new)) < oldest) {
	       fn_oldest = fn_new;
	       oldest = lastmod;
	  } else {
	       my_free(fn_new);
	  }

	  fn_new = NULL;
     }

     if (fn_new && fn_oldest)
	  my_free(fn_oldest);

     return fn_new ? fn_new : fn_oldest;
}

/*******************************************************************/
/***** HAM System Paths Etc. ***************************************/
/*******************************************************************/

char *HAM_get_system_pathname(const char *fn)
{
     return dupsprintf("%s/HAM/%s", get_var_as_string(DICT_CONFIG, "CAT_DIR"), fn);
}

char *HAM_get_user_pathname(int uid, const char *fn)
{
     return dupsprintf("%s/HAM/users/%04d/%s",
	  get_var_as_string(DICT_CONFIG, "CAT_DIR"), uid, fn);
}

/* 
 * Load prefs for the current userid into the DICT_SHOPPER namespace. 
 */
void HAM_load_user_prefs(void)
{
     int    uid = 0;
     char  *fn = NULL;
     FILE  *fp = NULL;

     uid = HAM_uid();
     if (uid < 0)
	  return;

     fn = HAM_get_user_pathname(uid, "prefs.txt");

     fp = fopen(fn, "rt");
     if (fp) {
	  fp_parse_prefs(fp, DICT_SHOPPER, FALSE);
	  fclose(fp);
     }

     my_free(fn);

     return;
}

/*
 * Save prefs for the current userid. 
 */
void HAM_save_user_prefs(void)
{
     int    uid = 0;
     char  *fn = NULL;
     FILE  *fp = NULL;

     uid = HAM_uid();
     if (uid < 0)
	  return;

     fn = HAM_get_user_pathname(uid, "prefs.txt");

     fp = fopen(fn, "wt");
     if (fp) {
	  HAM_scrub_user_prefs(DICT_SHOPPER);
	  fp_write_prefs(fp, DICT_SHOPPER);
	  fclose(fp);
     }

     my_free(fn);

     return;
}

/*
 * Remove any input fields we don't really need to save into the
 * prefs file.  This consists mainly of those intended for one-shot
 * data entry, such as with CONFIG and PRODUCTS editing. 
 */
void HAM_scrub_user_prefs(Var *namespace)
{
     Var   *v = NULL, *prev = NULL, *next = NULL;

     for (v = namespace; v; v = next) {
	  prev = v->prev;
	  next = v->next;

	  if (!stribeg(var_name(v), "CONFIG_")
	      && !stribeg(var_name(v), "PRODUCT_")
	      && !stribeg(var_name(v), "ACTION_")
	      && !strisame(var_name(v), "HAM_PASSWORD")
	       ) continue;

	  if (prev)
	       prev->next = next;
	  if (next)
	       next->prev = prev;
	  
	  free_var(v);
     }

     return;
}

/*******************************************************************/
/***** Config File Updating ****************************************/
/*******************************************************************/

/*
 * Return a list of updated fields and their new values on success or
 * return NULL and fill result on error.
 */
List *HAM_update_config(Var *newpairs, char **result)
{
     FILE       *fp = NULL;
     Text       *newconfig = NULL;
     char        buffer[MAX_CONFIG_FILE_LINE_LEN+1];
     char       *excuse = NULL, *untouched = NULL;
     Var        *newval = NULL, *setpairs = NULL, *v = NULL;
     List       *updated = NULL;
     ColonBlow   f;

     if (!(fp = fopen(CONFIG_FILENAME, "r")))
          excuse = find_config(&fp);

     if (excuse) {
	  if (!(fp = fopen(CONFIG_FILENAME, "w"))) {
	       *result = my_strdup("failed to write a fresh new baby config file");
	       hzdebug("failed to write fresh new baby config file");
	       return NULL;
	  }
	  fputs(HAZEL_CONFIG_STRING, fp);
	  fclose(fp);

	  if (!(fp = fopen(CONFIG_FILENAME, "r"))) {
	       *result = my_strdup("failed to open config file for reading");
	       hzdebug("failed to open config file for reading");
	       return NULL;
	  }
     }

     updated = new_list(1);
     newconfig = new_text(NULL);
     setpairs = new_var(NULL);

     while (my_fgets(buffer, MAX_CONFIG_FILE_LINE_LEN, fp)) {
	  untouched = my_strdup(buffer);

          if (explode_colon(":", '#', buffer, &f)) {
	       text_puts(newconfig, my_strdup(untouched));
	  } else if ((newval = get_var(newpairs, f.key))) {
	       hzdebug("replacing %s", f.key);
	       if (f.comment)
		    text_puts(newconfig, dupsprintf("%s:%s #%s%s", 
		        f.key, var_as_string(newval), f.comment, MY_EOL));
	       else
		    text_puts(newconfig, dupsprintf("%s:%s%s", f.key, 
		        var_as_string(newval), MY_EOL));
	       set_var(setpairs, f.key, TYPE_NULL);

	       if (!strsame(f.val, var_as_string(newval))) {
		    /** Set the internal dictionary for immediate update. **/
		    set_var(DICT_CONFIG, f.key, TYPE_STR, 
		            my_strdup(var_as_string(newval)));
		    list_append(updated, create_value(TYPE_STR, 
		            dupsprintf("%s changed from \"%s\" to \"%s\"", 
		            f.key, f.val, var_as_string(newval))));
	       }
	  } else {
	       text_puts(newconfig, my_strdup(untouched));
	  }

	  my_free(untouched);
     }

     fclose(fp);

     excuse = NULL;

     if (!(fp = fopen(CONFIG_FILENAME, "w")))
          excuse = find_config(&fp);

     if (!excuse) {
	  char  *sdate = NULL, *cannot_add = NULL;

	  cannot_add = HAM_challenge_user("config:a", FALSE);
	  text_fprint(fp, newconfig);
	  sdate = my_strdatetime(NULL);
	       
	  for (v = newpairs->next; v; v = v->next) {
	       if (var_exists(setpairs, var_name(v))) {
	       /*hzdebug("skipping setpair %s", var_name(v));*/
		    continue;
	       }

	       if (cannot_add) {
		    list_append(updated, 
		     create_value(TYPE_STR, 
		     dupsprintf("%s: no permission to add field with value \"%s\"", 
		     var_name(v), var_as_string(v))));
	       } else {
		    fprintf(fp, "%s:%s%s",
			    var_name(v), squeeze_nl(var_as_string(v)), MY_EOL);
		    /** Set the internal dictionary for immediate update. **/
		    set_var(DICT_CONFIG, var_name(v), TYPE_STR, 
		            my_strdup(var_as_string(v)));
		    list_append(updated, create_value(TYPE_STR, 
		            dupsprintf("%s added with value \"%s\"", 
		            var_name(v), var_as_string(v))));
	       }
	  }

	  if (cannot_add)
	       my_free(cannot_add);

	  fclose(fp);
     } else {
	  excuse = my_strdup(excuse);
     }

     free_text(newconfig);
     nuke_var(setpairs);

     if (excuse) {
	  *result = excuse;
	  free_list(updated);
	  updated = NULL;
     }

     return updated;
}

Var *HAM_load_config_field_help(const char *fieldname)
{
     char       *fn = NULL;
     Text       *helpfile = NULL;
     TextString *ts = NULL;
     Var        *help = NULL;
     ColonBlow   f;
     bool_t      got_field = FALSE;

     fn = HAM_get_system_pathname("config.tmpl");
     helpfile = read_HZML_File(fn);
     my_free(fn);

     if (!helpfile) {
	  hzdebug("HAM_load_config_field_help: failed to open config.tmpl");
	  return NULL;
     }

     help = new_var(NULL);

     for (ts = helpfile->first; ts; ts = ts->next) {
	  if (explode_colon(":", '#', ts->v, &f))
	       ;
	  else if (!got_field) {
	       if (strsame(f.key, "FIELD") && strisame(f.val, fieldname)) {
		    got_field = 1;
		    set_var(help, "FIELD", TYPE_STR,
			    UPPERCASE(my_strdup(f.val)));
	       }
	  } else if (strsame(f.key, "FIELD")) {
	       break;
	  } else {
	       set_var(help, f.key, TYPE_STR, my_strdup(f.val));
	  }
     }

     free_text(helpfile);

     if (!got_field) {
	  nuke_var(help);
	  help = NULL;
     }

     return help;
}
