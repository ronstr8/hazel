
/*******************************************************************/
/***** HZML Renderers for HAM **************************************/
/*******************************************************************/

#include "ham_hzml.h"

/*******************************************************************/
/***** HAM-Specific HZML Tag Renderers *****************************/
/*******************************************************************/

/*
 * <Hazel-HAM-Cando Class="permissions-class" [Result=HZVKEY]>
 * Set result true if the current user "can do" operations in the
 * given security class, or false otherwise.
 * 
 * A security class is something such as "products:rwad" where
 * products can be any generic HAM action type, and rwad represent
 * read, write, add, and delete operations.
 */
char *do_HZML_HAM_cando(TagDef *tag)
{
     Var   *fields = NULL;
     char  *perms = NULL, *errmsg = NULL, *vkey = NULL;
     int    result = 1;

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     perms = get_var_as_string(fields, "CLASS");

     errmsg = HAM_challenge_user(perms, FALSE);
     if (errmsg) {
	  my_free(errmsg);
	  result = 0;
     }

     vkey = get_var_as_string(fields, "RESULT");
     if (!*vkey)
	  vkey = "RESULT";

     set_var(DICT_VARIABLES, vkey, TYPE_INT, result);

     return my_strdup("");
}

/* 
 * Hazel-HAM-Header
 * Title="title"     (HZML)
 * Include="<hazel-cat/HAM/templates/filename>" (HZML)
 * 
 * If templates/header.html exists, send that as rendered HZML instead.
 */
char *do_HZML_HAM_header(TagDef *tag)
{
     Var   *fields = NULL;
     char  *title = NULL, *fn = NULL;

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     title = get_var_as_string(fields, "TITLE");
     if (!*title)
	  title = "HAM";
     set_var(DICT_HAZEL, "HAM_HEADER_TITLE", TYPE_STR, my_strdup(title));

     fn = HAM_get_system_pathname("templates/header.html");
     if (fn_exists(fn, "r")) {
	  Text  *rendered = NULL;
	  char  *stringified = NULL;

	  rendered = render_HZML_File(fn);
	  stringified = text_tostring(rendered);
	  free_text(rendered);

	  return stringified;
     }

     return HAM_HTML_head(title, get_var_as_string(fields, "INCLUDE"));
}

/*
  * If templates/footer.html exists, send that as rendered HZML instead.
 */
char *do_HZML_HAM_footer(TagDef *tag)
{
     char *fn = NULL;

     fn = HAM_get_system_pathname("templates/footer.html");
     if (fn_exists(fn, "r")) {
	  Text *rendered;
	  char *stringified;

	  rendered = render_HZML_File(fn);
	  stringified = text_tostring(rendered);
	  free_text(rendered);

	  return stringified;
     }

     return HAM_HTML_foot();
}


char *do_HZML_HAM_style(TagDef *tag)
{
     return HAM_build_default_style();
}

char *do_HZML_HAM_Orders_Loop(Text *body, Var *fields)
{
     char       *done = NULL;
     Var        *root = NULL, *v = NULL;
     Text       *item = NULL, *rendered = NULL;
     int         loopcount = 0;

     root = DICT_ORDERS;
     if (!root)
	  return my_strdup("");

     set_var(DICT_HAZEL, "HAM_ORDERS_LOOP_COUNT", TYPE_INT, 0);

     rendered = new_text(NULL);

     for (v = root->next; v; v = v->next) {
	  set_var(DICT_HAZEL, "HAM_ORDERS_LOOP_COUNT", TYPE_INT, ++loopcount);

	  DICT_CURRENT_ORDER = var_as_var(v);

	  item = render_HZML_Text(body, FALSE);
	  text_addstring(rendered, text_tostring(item));
	  free_text(item);

	  DICT_CURRENT_ORDER = NULL;
     }

     set_var(DICT_HAZEL, "HAM_ORDERS_LOOP_TOTAL", TYPE_INT, loopcount);

     done = text_tostring(rendered);
     free_text(rendered);

     return done;
}

char *do_HZML_HAM_Users_Loop(Text *body, Var *fields)
{
     char        *done = NULL;
     char        *r = NULL, *r2 = NULL;
     Text        *pwfile = NULL, *item = NULL, *rendered = NULL;
     TextString  *ts = NULL;
     int          loopcount = 0;

     set_var(DICT_HAZEL, "HAM_USERS_LOOP_COUNT", TYPE_INT, 0);

     pwfile = HAM_get_passwd_lines();
     if (!pwfile)
	  return my_strdup("");

     rendered = new_text(NULL);

     for (ts = pwfile->first; ts; ts = ts->next) {
	  trimr_ws(ts->v);

	  r = strchr(ts->v, ':');
	  if (!r)
	       continue;
	  *r = '\0';

	  r2 = strchr(r+1, ':');
	  if (!r2)
	       continue;
	  r2++;

	  trimr_ws(r2);

	  set_var(DICT_HAZEL, "WORD1", TYPE_INT, atoi(ts->v));
	  set_var(DICT_HAZEL, "WORD2", TYPE_STR, strdupuntil(r+1, r2-1));
	  set_var(DICT_HAZEL, "WORD3", TYPE_STR, my_strdup(r2));

	  if (strbeg(r2, HAM_USER_DELETED_PREFIX))
	       set_var(DICT_HAZEL, "WORD4", TYPE_INT, 1);
	  else
	       set_var(DICT_HAZEL, "WORD4", TYPE_NULL);

	  set_var(DICT_HAZEL, "HAM_USERS_LOOP_COUNT", TYPE_INT, ++loopcount);

	  item = render_HZML_Text(body, FALSE);
	  text_addstring(rendered, text_tostring(item));
	  free_text(item);
     }

     set_var(DICT_HAZEL, "HAM_USERS_LOOP_TOTAL", TYPE_INT, loopcount);

     done = text_tostring(rendered);
     free_text(rendered);
     free_text(pwfile);

     return done;
}

char *do_HZML_HAM_Loop(TagDef *tag)
{
     Var   *fields = NULL;
     char  *type = NULL, *rendered = NULL;

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     type = get_var_as_string(fields, "TYPE");
     if (!*type)
	  rendered = my_strdup("");
     else if (strisame(type, "ORDERS"))
	  rendered = do_HZML_HAM_Orders_Loop(tag->body, fields);
     else if (strisame(type, "USERS"))
	  rendered = do_HZML_HAM_Users_Loop(tag->body, fields);
     else
	  rendered = my_strdup("");

     nuke_var(fields);

     return rendered;
}

/*******************************************************************/
/***** Printing, Initialization ************************************/
/*******************************************************************/

/*
 * Return true if the template printed, false otherwise. 
 */
int HAM_print_template(const char *fn)
{
     Text       *rendered = NULL, *broken = NULL;
     TextString *ts = NULL;

     rendered = render_HZML_File(fn);
     if (!rendered) {
	  HAM_die("Failed to open HAM template %s.", fn);
          return 0;
     }

     broken = break_text(rendered);

     for (ts = broken->first; ts; ts = ts->next)
	  HAM_printf("%s\n", ts->v);

     free_text(broken);
     free_text(rendered);

     return 1;
}

void  HAM_HZML_initialize(void)
{
     register_HZML_function("HAZEL_HAM_HEADER", do_HZML_HAM_header);
     register_HZML_function("HAZEL_HAM_FOOTER", do_HZML_HAM_footer);
     register_HZML_function("HAZEL_HAM_STYLE",  do_HZML_HAM_style);
     register_HZML_function("HAZEL_HAM_CANDO",  do_HZML_HAM_cando);
     register_HZML_function("/HAZEL_HAM_LOOP",   do_HZML_HAM_Loop);
}
