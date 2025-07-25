#include "hzml.h"

/*******************************************************************/
/* Local Definitions ********************************************** */
/*******************************************************************/

/* Experimental handling of tags at the end of a line, to keep */
/* newlines in the case of a self-contained element, but remove them */
/* in the case of an opening or closing tag. */
/* #define DREW_STAMPS_BLANKS 1 */

/* JFS 20080909 Added R which stands for %HZR_SHOPPER_RAW */
#define HZ_CHARACTERS         "AMNERCTUIQGSHVDOamnerctuiqgshvdo"

#define my_istoken(a) (((a) == '_') || isalnum((a)))

#define MAX_HZML_DEPTH        100

#define MAX_SUM_LEN           64
#define MAX_SUM_LEN_STR       "64"

#define FILE_LOOP_MAX_CHOICES 16
#define FILE_LOOP_DELIMITER   ';'

#define GROUP_LOOP_MAXHITS    1000000

typedef struct TagStart TagStart;

struct TagStart {
     char *start;
     char *name;
};

struct HZML_State {
     char    *mode;        /* closing tag we're expecting */
     int      depth;       /* recursive container tag depth */

     TagDef  *tag;         /* scratch space for tag data */

     char    *tag_def;     /* the current container tag's definition */
     Text    *tag_body;    /* the current container tag's body */

     Text    *rendered;    /* the rendered document in progress */
};

TagDef *new_TagDef(void);
void    reset_TagDef(TagDef * td);
void    free_TagDef(TagDef * td);

int     get_tag_start(const char *line, TagStart * mark, bool_t suppress_on_hash);
char   *get_tagname_end(char *s);
int     get_tag_def(const char *line, TagDef * tag, bool_t suppress_on_hash);
char   *parse_tag(TagDef *tag, int *result);
int     process_HZML_Line(const char *line, struct HZML_State *state, bool_t suppress_on_hash);
char   *unknown_HZML_Tag(struct HZML_State *state);
char   *rebuilt_HZML_Tag(struct HZML_State *state);
void    open_HZML_Tag(struct HZML_State *state, char *endtag);
void    close_HZML_Tag(struct HZML_State *state);
int     compare_HZML_Tags(const char *subject, char *name);

char *render_HZML_Context(const char *line);
char *render_HZML_Specials(const char *line);
char *render_HZML_Tag(TagDef *tag, int funcindex);

char *render_HZML_Country_Loop(Text *body, const char *codes);
char *render_HZML_Credit_Type_Loop(Text *body, const char *codes);
char *render_HZML_Currency_Loop(Text *body);
char *render_HZML_Directory_Loop(Text *body, Var *fields);
char *render_HZML_Dump_Loop(Text *body, Var *fields);
char *render_HZML_File_Loop(Text *body, Var *fields);
char *render_HZML_Generic_Loop(Text *body, Var *fields);
char *render_HZML_Note_Loop(Text *body, Var *fields);
char *render_HZML_Optioned_Loop(Text *body, char *base, char *foptions, char *fgroup);
char *render_HZML_Options_Loop(Text *body, const char *group, const char *codes);
char *render_HZML_Options_Loop_Extended(Text *body, const char *group, const char *codes);
char *render_HZML_Options_Group_Loop(Text *body, const char *options);
char *render_HZML_Payment_Method_Loop(Text *body, const char *codes);
char *render_HZML_Product_Loop(Text *body, Var *plist, Var *fields);
char *render_HZML_Query_Loop(Text *body, Var *fields);
char *render_HZML_Shipping_Method_Loop(Text *body, const char *codes);
char *render_HZML_State_Loop(Text *body, const char *codes);
char *render_HZML_Word_Loop(Text *body, Var *fields);

char *render_HZML_Tokens(const char *line, bool_t anything_goes);
char *parse_HZML_Token_Expression(const char *token);

const char *get_HZML_Token_Value(const char *token);
char       *get_HZML_Token_Name(const char *token);

int         get_Sum_Float(Var *r, const char *enum_field, int quantity, double *result);
const char *get_HZML_Sum(const char *desc);

time_t Hazel_HZML_adjust_time(const char *spec, time_t *fromtimep, time_t *parsed_interval);
const char *get_HZML_Token_Date(const char *name);

Var  *parse_namespace_root_spec(const char *spec);
Var  *parse_vset_token_spec(const char *spec, char **vkey);

char *do_HZML_Nothing(TagDef *tag);
char *do_HZML_Getenv(TagDef *tag);
char *do_HZML_Slurp(TagDef *tag);
char *do_HZML_API(TagDef *tag);
char *do_HZML_Vset(TagDef *tag);
char *do_HZML_Current(TagDef *tag);
char *do_HZML_Comment(TagDef *tag);
char *do_HZML_Belch(TagDef *tag);
char *do_HZML_Email(TagDef * tag);
char *do_HZML_Digest(TagDef *tag);
char *do_HZML_Encode(TagDef *tag);
char *do_HZML_Decode(TagDef *tag);

char *do_HZML_Date(TagDef *tag);
char *do_HZML_Info(TagDef *tag);
char *do_HZML_Explode(TagDef *tag);
char *do_HZML_Subst(TagDef *tag);
char *do_HZML_Strip(TagDef *tag);
char *do_HZML_Length(TagDef *tag);
char *do_HZML_Math(TagDef *tag);
char *do_HZML_Dims(TagDef *tag);
char *do_HZML_Regex(TagDef *tag);

char *do_HZML_Currency(TagDef *tag);
char *do_HZML_Wrap(TagDef *tag);

char *do_HZML_Choice(TagDef * tag);
char *do_HZML_True(TagDef * tag);
char *do_HZML_False(TagDef * tag);

char *do_HZML_Loop(TagDef * tag);

char *do_HZML_ItemList(TagDef * tag);
char *do_HZML_NoteList(TagDef * tag);

char *do_HZML_Tweak(TagDef *tag);

char *do_HZML_Plugin_Handled(TagDef *tag);

char *do_HZML_Version(TagDef *tag); /* get the Hazel or HAM version number */

char *do_HZML_Redirect(TagDef *tag); /* redirect to a URL */

char *do_HZML_Notfound(TagDef *tag); /* return 404 with message */

char *do_HZML_FileModTime(TagDef *tag); /* get modification time of file */

bool_t evaluate_HZML_Choice(Var * fields);

Var *load_subst_rules(void);

void add_ranks_to_matching_products(void);

bool_t purge_cache_file_if_old(char *fullpath);
int get_file_cache_threshold(void);
bool_t cache_record_exists(const char *digest);

struct Hazel_Image_Dimensions {
     size_t  x;
     size_t  y;
     char   *error;
};

void image_size_jpg(FILE *fp, struct Hazel_Image_Dimensions *dims);
void image_size_png(FILE *fp, struct Hazel_Image_Dimensions *dims);
void image_size_gif(FILE *fp, struct Hazel_Image_Dimensions *dims);
void image_size(const char *fn, struct Hazel_Image_Dimensions *dims);

int fread_and_discard(int bytes, FILE *fp);

char      *HZML_Tag_Names[100] = {""};
TagAction  HZML_Tag_Funcs[100] = {do_HZML_Nothing};

/**************************************************************************/
/***** HZML Element Registration ******************************************/
/**************************************************************************/

void register_standard_HZML_functions(void)
{
     register_HZML_function("/HAZEL_ITEM_LIST", do_HZML_ItemList);
     register_HZML_function("/HAZEL_NOTE_LIST", do_HZML_NoteList);
     register_HZML_function("/HAZEL_LOOP",      do_HZML_Loop);
     register_HZML_function("HAZEL_SLURP",      do_HZML_Slurp);
     register_HZML_function("HAZEL_CHOICE",     do_HZML_Choice);
     register_HZML_function("/HAZEL_TRUE",      do_HZML_True);
     register_HZML_function("/HAZEL_FALSE",     do_HZML_False);
     register_HZML_function("HAZEL_CURRENT",    do_HZML_Current);
     register_HZML_function("/HAZEL_COMMENT",   do_HZML_Comment);
     register_HZML_function("HAZEL_DATE",       do_HZML_Date);
     register_HZML_function("HAZEL_INFO",       do_HZML_Info);
     register_HZML_function("HAZEL_CURRENCY",   do_HZML_Currency);
     register_HZML_function("/HAZEL_WRAP",      do_HZML_Wrap);
     register_HZML_function("HAZEL_TWEAK",      do_HZML_Tweak);
     register_HZML_function("HAZEL_EXPLODE",    do_HZML_Explode);
     register_HZML_function("HAZEL_VSET",       do_HZML_Vset);
     register_HZML_function("HAZEL_STRIP",      do_HZML_Strip);
     register_HZML_function("HAZEL_LENGTH",     do_HZML_Length);
     register_HZML_function("HAZEL_MATH",       do_HZML_Math);
     register_HZML_function("HAZEL_DIMS",       do_HZML_Dims);
     register_HZML_function("HAZEL_SUBST",      do_HZML_Subst);
     register_HZML_function("HAZEL_API",        do_HZML_API);
     register_HZML_function("HAZEL_REGEX",      do_HZML_Regex);
     register_HZML_function("HAZEL_GETENV",     do_HZML_Getenv);
     register_HZML_function("/HAZEL_BELCH",     do_HZML_Belch);
     register_HZML_function("/HAZEL_EMAIL",     do_HZML_Email);
     register_HZML_function("HAZEL_DIGEST",     do_HZML_Digest);
     register_HZML_function("HAZEL_ENCODE",     do_HZML_Encode);
     register_HZML_function("HAZEL_DECODE",     do_HZML_Decode);
     register_HZML_function("HAZEL_VERSION",    do_HZML_Version);
     register_HZML_function("HAZEL_REDIRECT",   do_HZML_Redirect);
     register_HZML_function("HAZEL_NOTFOUND",   do_HZML_Notfound);
     register_HZML_function("HAZEL_FILEMTIME",  do_HZML_FileModTime);
}

void register_plugin_HZML_functions(void)
{
     poll_plugins("plugin_define_tag", NULL);
}

void register_HZML_function(char *name, TagAction action)
{
     int i, j;

     for (i = 0; *HZML_Tag_Names[i]; i++)
	  ;

     if (i >= MAX_HZML_TAG_DEFINITIONS)
	  cgidie("Failed to register HZML element %s.", name);

     for (j = i+1; j > 0; j--) {
         HZML_Tag_Names[j] = HZML_Tag_Names[j-1];
         HZML_Tag_Funcs[j] = HZML_Tag_Funcs[j-1];
     }

     HZML_Tag_Names[0] = name;
     HZML_Tag_Funcs[0] = action;
}

/**************************************************************************/
/**** HZML File Manipulation **********************************************/
/**************************************************************************/

Text *read_HZML_File(const char *fn)
{
     FILE *fp;
     char linebuff[MY_MAX_STRING + 1];
     Text *raw;

     if (!(fp = fopen(fn, "r")))
	  return NULL;

     raw = new_text(NULL);

     while (my_fgets(linebuff, MY_MAX_STRING, fp))
	  text_addstring(raw, my_strdup(linebuff));

     fclose(fp);

     return raw;
}


Text *render_HZML_File(const char *fn)
{
     Text *raw, *rendered;

     raw = read_HZML_File(fn);
     if (!raw)
	  return NULL;

     rendered = render_HZML_Text(raw, FALSE);

     free_text(raw);

     return rendered;
}

int interpret_HZML_File(const char *fn)
{
     Text *rendered;

     /** Render the given HZML file and discard the result. **/
     /** XXX: Could possibly be optimized further, to avoid **/
     /** saving any temporary Text structures. **/

     rendered = render_HZML_File(fn);
     if (!rendered)
	  return 0;

     free_text(rendered);
     return 1;
}


int print_HZML_File(short statuscode, const char *fn)
{
     Text       *rendered = NULL;
     TextString *ws = NULL;
     char       *p = NULL, *mainframe = NULL;

     /** This should probably just pass to fprint_HZML_File to do the
	 real work of outputting.  The cgidie/fprintf calls would have
	 to be reconciled. */

     set_var(DICT_HAZEL, "TOP_DOC", TYPE_STR, my_strdup(fn));
     maybe_securify_url();

     mainframe = get_var_as_string(DICT_CONFIG, "MAINFRAME");
     if (*mainframe) {
	  char *pfn = NULL;

	  pfn = get_template_pathname(mainframe);
	  rendered = render_HZML_File(pfn);
	  if (!rendered)
	       cgidie("Failed to open mainframe template \"%s\".", pfn);
	  my_free(pfn);

	  set_var(DICT_HAZEL, "WITHIN_MAINFRAME", TYPE_INT, 1);
     } else {
          rendered = render_HZML_File(fn);
          if (!rendered)
               cgidie("Failed to open file \"%s\" for HZML rendering.", fn);
     }

     /* This prints headers using print_HTTP_header() */
     /* 2013-05-09 (meb) - mod to handle possible 404 error */
     if (statuscode == 404)
     	     xprintf404("");
     else 
     	     xprintf("");

     for (ws = rendered->first; ws != NULL; ws = ws->next)
          for (p = ws->v; *p; p++)
               putchar(*p);

     free_text(rendered);

     return 0;
}


int fprint_HZML_File(FILE *fp, const char *fn)
{
     Text       *rendered;

     rendered = render_HZML_File(fn);
     if (!rendered) {
	  fprintf(stderr, "Error: failed to open %s%s", fn, MY_EOL);
	  my_exit(1);
     }

     text_fprint(fp, rendered);
     free_text(rendered);

     return 0;
}

/**************************************************************************/
/* Misc. Tag-Rendering Functions ***************************************** */
/**************************************************************************/

char *Hazel_HZML_output_error(const char *fmt, ...)
{
     va_list  ap;
     char    *newbuff, *commented;

     /** This is a stopgap method for handling the little love notes **/
     /** Hazel leaves in HTML comments. In addition to returning the **/
     /** commented form, it writes %HZH_ERROR. */

     va_start(ap, fmt);
     newbuff = dupvsprintf(fmt, ap);
     va_end(ap);

     set_var(DICT_HAZEL, "ERROR", TYPE_STR, my_strdup(newbuff));
     commented = dupsprintf("<!-- %s -->", newbuff);
     my_free(newbuff);

     return commented;
}


char *render_HZML_Tag(TagDef *tag, int funcindex)
{
     return (*(HZML_Tag_Funcs[funcindex])) (tag);
}


char *do_HZML_API(TagDef *tag)
{
     Var   *fields;
     char  *val, *script;
     Text  *output;
     char  *argstr, *vkey;
     int    result;

     /** Hazel-API Src="filename"
	           Argstr="extra cmdline arguments"
		   Result="vkey"
	 
     Call the given filename (assumed in CGI_DIR) as a Hazel API script.
     If the script failed to be called, insert an HZML comment saying as much.
     Otherwise, nothing is inserted.
     */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     script = get_var_as_string(fields, "SRC");
     argstr = get_var_as_string(fields, "ARGSTR");

     output = new_text(NULL);
     if ((result = run_user_script(script, argstr, NULL, output))) {
	  val = Hazel_HZML_output_error("failed to run API script %s", script);
     } else {
	  (void)interpret_api_script_output(output);
	  val = my_strdup("");
     }
     free_text(output);

     vkey = get_var_as_string(fields, "RESULT");
     if (*vkey)
	  set_var(DICT_VARIABLES, UPPERCASE(vkey), TYPE_INT, result);

     nuke_var(fields);
     return val;
}


char *do_HZML_Slurp(TagDef *tag)
{
     Var  *fields;
     char *val, *src, *script, *vkey;
     char  *udir, *digest, *digestfn;
     int   result = 1;
     FILE  *fp;
     char fntmp[MY_MAX_STRING-1];
     bool_t we_set_nocache = FALSE;

     /** Hazel_Slurp Src="filename" Exec="scriptname" Template
	             Argstr="extra cmdline arguments"
		     Result="vkey"
		     Content

     Either slurp in and HZML-render file SRC in our DOC_DIR, or execute
     a script EXEC in our CGI_DIR (with a single argument of the shopper's
     client-id) and insert the results into the document.

     If the `template' attribute is given, base SRC off hazel-cat/templates.

     If `content' is given, slurp the current %HZH_TOP_DOC.  Intended for
     use only within a mainframe.  Elsewise usage will trigger the fatal
     recursion limit.
     */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     if (*(script = get_var_as_string(fields, "EXEC"))) {
	  Text        *output, *rendered;
	  char        *argstr;

	  argstr = get_var_as_string(fields, "ARGSTR");
	  output = new_text(NULL);
	  if ((result = run_user_script(script, argstr, NULL, output))) {
	       val = Hazel_HZML_output_error("Failed to execute EXEC script \"%s\". (Love, Hazel)", script);
	  } else if (get_var_as_boolean(fields, "RAW")) {
	       val = text_tostring(output);
	  } else {
	       rendered = render_HZML_Text(output, FALSE);
	       val = text_tostring(rendered);
	       free_text(rendered);
	  }

	  free_text(output);
     } else if (get_var_as_boolean(fields, "CONTENT")) {
	  char *fn;
	  Text *rendered;

	  fn = get_var_as_string(DICT_HAZEL, "TOP_DOC");
	  rendered = render_HZML_File(fn);

	  if (rendered) {
	       val = text_tostring(rendered);
	       free_text(rendered);
	       result = 0;
	  } else {
	       val = Hazel_HZML_output_error("Failed to open top document content through Hazel-Slurp.  (Love, Hazel)", fn);
	       result = 1;
	  }

	  my_free(fn);
     } else if (!*(src = get_var_as_string(fields, "SRC"))) {
	  val = Hazel_HZML_output_error("Neither slurped file SRC or an EXEC script name was given. (Love, Hazel)");
	  result = 1;
     } else if (!fn_safe(src)) {
	  val = Hazel_HZML_output_error("Slurped file source \"%s\" is an invalid or forbidden path.  Because all Hazel file accesses are relative to a fixed directory, there is no need to use '..' in your paths.  (Love, Hazel)", src);
	  result = 1;
     } else {
	  char *fn;
	  Text *rendered;
       /* TESTING */
       Var    *v = NULL;
       /* cache test
       for (v = DICT_INPUT->next; v != NULL; v = v->next)
            hzdebug("HAZEL_INPUT: [%s]:[%s]", v->name, var_as_string(v)); */

	  if (get_var_as_boolean(fields, "CONTENT"))
	       fn = get_var_as_string(DICT_HAZEL, "TOP_DOC");
	  else if (get_var_as_boolean(fields, "TEMPLATE"))
	       fn = get_template_pathname(src);
	  else
	       fn = get_servable_pathname(src);

/*	  hzdebug("src = \"%s\"; fn = \"%s\";", src, fn); */

       /* Set the cache path */
       udir = Hazel_get_cache_path();

       /* fntmp: This defines the uniqueness of the cache file */
       strcpy(fntmp, fn);

       /* DICT_INPUT represents what came in through QUERY_STRING.  So, let's spin through
        * that for some uniqueness...   */
       Var *tp; char *tmpkey, *tmpval;
       for (tp = DICT_INPUT->next; tp != NULL; tp = tp->next) {
          tmpkey = (char *)var_name(tp);
          if (strsame("ACTION", tmpkey))
               continue;
          tmpval = var_as_string(tp);
          if (*tmpval)
               strcat(fntmp, var_as_string(tp));
       }

       digest = Hazel_Digest_MD5_Hex(fntmp);
       digestfn = dupsprintf("%s/cache%s.txt", udir, digest);
       /* cache test
       hzdebug("Action before render [%s]", get_var_as_string(DICT_SHOPPER, "ACTION"));
       hzdebug("What template are we rendering (hazel_slurp) [%s]", fn); */

       /* TODO: if not expired *and* it exists ... */
       /* TODO: Need to set the cacheable ACTIONs */
       if (get_var_as_boolean(fields, "NOCACHE")) {
          set_var(DICT_HAZEL,"_NOCACHE", TYPE_INT, 1);
          we_set_nocache = TRUE;
       }

       /* Purge cache file if it's too old */
       purge_cache_file_if_old(digestfn);

       if (get_var_as_boolean(DICT_CONFIG, "CACHE_ENABLED") &&
          fn_exists(digestfn, "r") && (!get_var_as_boolean(DICT_HAZEL, "_NOCACHE")) &&
          (strsame(get_var_as_string(DICT_SHOPPER, "ACTION"), "HOME") ||
           strsame(get_var_as_string(DICT_SHOPPER, "ACTION"), "CATEGORY") ||
           strsame(get_var_as_string(DICT_SHOPPER, "ACTION"), "DETAIL")
          )) {
          fp = fopen(digestfn, "r");
          rendered = new_text(NULL);
          fp_to_text(fp, rendered);
          fclose(fp);
          /*hzdebug("Read [%s] from cache as [%s]", fn, digestfn); */
          val = text_tostring(rendered);
          free_text(rendered);
          result = 0;
       } else {
          /* if (get_var_as_boolean(DICT_HAZEL, "_NOCACHE"))
               hzdebug("NOCACHE set on template [%s] (or already inside one)", fn); */

/* INDENT THIS BLOCK! */
	     rendered = render_HZML_File(fn);

	     if (!rendered) {
	          val = Hazel_HZML_output_error("Failed to open slurped file source \"%s\" for reading.  It should be located in your DOC_DIR directory.  (Love, Hazel)", fn);
	          result = 1;
	     } else {
	          val = text_tostring(rendered);
	          free_text(rendered);
	          result = 0;

               /* Only write a cache file if val contains non-whitespace */
               if (!strwhite(val)) {
                    if (get_var_as_boolean(DICT_CONFIG, "CACHE_ENABLED") &&
                         (!fn_exists(digestfn, "r")) && (!get_var_as_boolean(DICT_HAZEL, "_NOCACHE")) &&
                         (strsame(get_var_as_string(DICT_SHOPPER, "ACTION"), "HOME") ||
                         strsame(get_var_as_string(DICT_SHOPPER, "ACTION"), "CATEGORY") ||
                         strsame(get_var_as_string(DICT_SHOPPER, "ACTION"), "DETAIL")
                         )) {
                         fp = fopen(digestfn, "w");
                         fputs(val, fp);
                         fclose(fp);
                    }
               }
          }

	  }
       /* If we set _NOCACHE during this call, we can unset it here */
       if (we_set_nocache)
          set_var(DICT_HAZEL,"_NOCACHE",  TYPE_INT, 0);

	  /*my_free(fn); */
       my_free(digestfn);
       my_free(digest);
       my_free(udir);
     }

     vkey = get_var_as_string(fields, "RESULT");
     if (*vkey)
	  set_var(DICT_VARIABLES, UPPERCASE(vkey), TYPE_INT, result);

     nuke_var(fields);

     return val;
}

bool_t purge_cache_file_if_old(char *fullpath)
{
     if (!fn_exists(fullpath, "w")) {
          return FALSE;
     }

     time_t mdate, age, last_mod;
     bool_t purged = FALSE;

     age = get_file_cache_threshold();
     mdate = time(NULL) - age;

     last_mod = fn_lastmod(fullpath);
     if ((last_mod > 0) && (last_mod < mdate)) {
          fn_delete(fullpath);
          purged = TRUE;
     }
     return purged;
}

int get_file_cache_threshold(void)
{
     int age;
     age = get_var_as_integer(DICT_CONFIG, "CACHE_EXPIRES", -1);
     if (age < 1)
          age = 86400;
     else if (age < 1800)
          age *= 86400;
     else
          ; /* age is in seconds */

     if (age > (86400 * 365)) {
          age = 86400 * 365;
     }
     return age;
}

/* Check if a cache record exists, first by the plugin_cache_record_exists() hook and
 * then by looking for a corresponding digest file.
 */
bool_t cache_record_exists(const char *digest)
{
        int exists = 0;
        char *udir = NULL, *digestfn = NULL;
        Var *parms;

        parms = create_var(NULL, "DIGEST", create_value(TYPE_STR, digest),
                "EXISTS", create_value(TYPE_INT, exists), NULL);
        if (poll_plugins("plugin_cache_record_exists", parms) == PLUGIN_HANDLED) {
                exists = get_var_as_integer(parms, "EXISTS", 0);
        } else {
                udir = Hazel_get_cache_path();
                digestfn = dupsprintf("%s/cache%s.txt", udir, digest);
                if (fn_exists(digestfn, "r"))
                        exists = 1;
        }
        /* We never free (nuke_var) *parms.  products.c::do_custom_products()
         * claims doing this makes Hazel crash.  Figure out why!            */
        return exists ? TRUE : FALSE;
}

char *Hazel_get_cache_path(void)
{
     char *fn = NULL;

     /* If we have CACHE_DIR defined, use that, otherwise just users dir */
     fn = get_var_as_string(DICT_CONFIG, "CACHE_DIR");
     if (*fn)
          if (fn_exists(fn, "r"))
               return my_strdup(fn);

     return Hazel_get_users_path(NULL);     
}


char *do_HZML_Current(TagDef *tag)
{
     char *skuid;
     Var  *fields, *single;

     /** Hazel_Current
	 Value="skuid"  (HZML; UPPERCASE)
	 LastAdded
	 FirstAdded
     */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     single = new_var(NULL);

     if (get_var_as_boolean(fields, "LASTADDED")) {
	  Var  *p;

	  for (p = DICT_SELECTED; p->next != NULL; p = p->next)
	       ;

	  skuid = (p == DICT_SELECTED) ? "" : var_name(p);

     } else if (get_var_as_boolean(fields, "FIRSTADDED")) {
	  skuid = (DICT_SELECTED && DICT_SELECTED->next) ? var_name(DICT_SELECTED->next) : "";
     } else
	  skuid = UPPERCASE(get_var_as_string(fields, "VALUE"));

     if (*skuid) {
	  set_var(single, skuid, TYPE_NULL);
	  fill_products(single);
	  current_product(get_product_root(skuid));
     }

     nuke_var(single);
     nuke_var(fields);

     return my_strdup("");
}


char *do_HZML_Nothing(TagDef *tag) /** Should never occur in nature. */
{
     return Hazel_HZML_output_error("This comment is an abomination.");
}


char *do_HZML_Comment(TagDef *tag)
{
     Var  *fields;
     char *rendered;

     /** Hazel_Comment
	 Delete

	 Don't HZML-render the body of this tag.
	 If DELETE attribute is given, remove the contained text altogether.
      */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);

     if (!tag->body || get_var_as_boolean(fields, "DELETE"))
	  rendered = my_strdup("");
     else
	  rendered = text_tostring(tag->body);

     nuke_var(fields);

     return rendered;
}


char *do_HZML_Tweak(TagDef *tag)
{
     Var *fields, *v;

     /** Hazel_Tweak
	 PadChar="string" (HZML)
     */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     for (v = fields->next; v != NULL; v = v->next)
	  set_var(DICT_TWEAKS, var_name(v), TYPE_STR, my_strdup(var_as_string(v)));

     nuke_var(fields);

     return my_strdup("");
}


char *do_HZML_Belch(TagDef * tag)
{
     Var     *fields;
     Text    *rendered;
     char    *val = NULL, *filemode = "wt";
     char    *fn = NULL, *basefile = NULL, *basedir = NULL;
     FILE    *fp;
     bool_t   clobber = FALSE, append = FALSE;
     int      result = 1;
     char    *vkey;

     /** Hazel-Belch
	 File="filename"
	 Basedir="prependtofilename" (defaults to theme root (or CAT_DIR))
	 Append
	 Clobber
	 Protect
     */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     basefile = get_var_as_string(fields, "FILE");

     basedir = get_var_as_string(fields, "BASEDIR");
     if (!*basedir)
	  basedir = get_theme_root();

     fn = dupsprintf("%s/%s", basedir, basefile);

     append = get_var_as_boolean(fields, "APPEND");
     if (append)
	  filemode = "at";

     clobber = get_var_as_boolean(fields, "CLOBBER");

     if (!fn_safe(basefile) || !fn_safe(fn)) {
	  val = Hazel_HZML_output_error("filename %s is unsafe", fn);
     } else if (!strbeg(fn, get_var_as_string(DICT_CONFIG, "CAT_DIR")) &&
	      !strbeg(fn, get_var_as_string(DICT_CONFIG, "DOC_DIR"))) {
	  val = Hazel_HZML_output_error("filename %s not under CAT|DOC_DIR",
					fn);
     } else if (!append && !clobber && fn_exists(fn, "r")) {
	  val = Hazel_HZML_output_error("%s exists, but !append and !clobber",
					fn);
     } else if ((fp = fopen(fn, filemode))) {
	  int  bytes_output;

	  fp_lock_debug(fp, FLOCK_WRITE, fn);

	  rendered = render_HZML_Text(tag->body, FALSE);
	  bytes_output = text_fprint(fp, rendered);
	  free_text(rendered);

	  /** XXX: report an error if bytes_output <= 0? **/

	  fp_lock_debug(fp, FLOCK_UNLOCK, fn);
	  fclose(fp);

	  if (get_var_as_boolean(fields, "PROTECT"))
	       fn_protect(fn);

	  result = 0;

	  val = my_strdup("");
     }

     vkey = get_var_as_string(fields, "RESULT");
     if (*vkey)
	  set_var(DICT_VARIABLES, UPPERCASE(vkey), TYPE_INT, result);

     my_free(fn);
     nuke_var(fields);

     return val;
}


char *do_HZML_Email(TagDef * tag)
{
     char    *val, *vkey;
     Var     *fields, *headers;
     Text    *body;
     int      result = 1;

     /** Hazel-Email
	 To="toaddress"
	 From="fromaddress"
	 Subject="subject"
     */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     body = render_HZML_Text(tag->body, FALSE);

     headers = new_var(NULL);
     set_var(headers, "To", TYPE_STR,
	     my_strdup(get_var_as_string(fields, "TO")));
     set_var(headers, "From", TYPE_STR,
	     my_strdup(get_var_as_string(fields, "FROM")));
     set_var(headers, "Return-Path", TYPE_STR,
	     my_strdup(get_var_as_string(fields, "FROM")));
     set_var(headers, "Subject", TYPE_STR, 
	     my_strdup(get_var_as_string(fields, "SUBJECT")));

     process_email_template(body, headers, TRUE);

     if (!*get_var_as_string(headers, "To")) {
	  val = Hazel_HZML_output_error("failed email: no recipient");
     } else {
	  if (!*get_var_as_string(headers, "From")) {
	       set_var(headers, "From", TYPE_STR, my_strdup(
			    get_var_as_string(DICT_CONFIG, "STORE_EMAIL")));
	       set_var(headers, "Return-Path", TYPE_STR, my_strdup(
			    get_var_as_string(DICT_CONFIG, "STORE_EMAIL")));
	  }

	  if ((result = my_send_mail(headers, body))) {
	       val = Hazel_HZML_output_error(
		    "failed email: from \"%s\" to \"%s\" with subject \"%s\"",
		    get_var_as_string(fields, "FROM"),
		    get_var_as_string(fields, "TO"),
		    get_var_as_string(fields, "SUBJECT"));
	  } else {
	       val = my_strdup("");
          }
     }

     vkey = get_var_as_string(fields, "RESULT");
     if (*vkey)
	  set_var(DICT_VARIABLES, UPPERCASE(vkey), TYPE_INT, result);

     free_text(body);
     nuke_var(headers);
     nuke_var(fields);

     return val;
}


char *do_HZML_Wrap(TagDef * tag)
{
     Var   *fields = NULL, *v = NULL;
     Text  *rendered = NULL;
     char  *unwrapped = NULL, *wrapped = NULL;
     char  *prefix = NULL, *postfix = NULL;
     char  *padchar = " ";

     /** Hazel_Wrap
	 Prefix="string"  (HZML)
	 Postfix="string" (HZML)
	 PadChar="string" (HZML;Tweakable)
	 Postfix="string" (HZML)
	 WrapCol=INT      (HZML)
	 SpaceCol=INT     (HZML)
	 FixWidth=BOOL    (HZML)
     */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     rendered = render_HZML_Text(tag->body, FALSE);
     unwrapped = text_tostring(rendered);
     free_text(rendered);

     v = get_var(fields, "PREFIX");
     prefix = (v != NULL) ? var_as_string(v) : NULL;

     v = get_var(fields, "POSTFIX");
     postfix = (v != NULL) ? var_as_string(v) : NULL;

     v = get_var(fields, "PADCHAR");
     if (v != NULL)
	  padchar = var_as_string(v);
     else
	  padchar = get_var_as_string(DICT_TWEAKS, "PADCHAR");

     if (!*padchar)
	  padchar = " ";

     wrapped = strwrap(unwrapped, 
	get_var_as_integer(fields, "WRAPCOL", 80), 
	get_var_as_integer(fields, "SPACECOL", -1), 
	get_var_as_integer(fields, "FIXWIDTH", 0), 
	*padchar, prefix, postfix, MY_EOL);

     my_free(unwrapped);
     nuke_var(fields);

     return wrapped;
}

char *do_HZML_Decode(TagDef *tag)
{
     Var   *fields = NULL;
     char  *value = NULL, *finalval = NULL, *vkey = NULL;
     char  *enctype = NULL, *encoded = NULL, *decvalue = NULL;

     /** Hazel-Decode
	 Value="string"  (HZML)
	 Result="%HZV_key"
     */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     value = get_var_as_string(fields, "VALUE");

     vkey = get_var_as_string(fields, "RESULT");
     if (!*vkey)
	  vkey = "RESULT";

     decvalue = Hazel_possibly_decode_value(value);
     if (decvalue)
	  set_var(DICT_VARIABLES, vkey, TYPE_STR, decvalue);
     else
	  set_var(DICT_VARIABLES, vkey, TYPE_NULL);

     nuke_var(fields);
     return my_strdup("");
}


char *do_HZML_Encode(TagDef *tag)
{
     Var   *fields;
     char  *value, *finalval, *vkey, *enctype, *encoded, *decoded;
     char  *saltseed, *prefix = "$HzEn00$";

     /** Hazel-Encode
	 Value="string"  (HZML)
	 Type="HzEn02"
	 Result="%HZV_key"
	 Salt="crypt-salt" (HZML)
     */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     value = get_var_as_string(fields, "VALUE");
     enctype = get_var_as_string(fields, "TYPE");

     vkey = get_var_as_string(fields, "RESULT");
     if (!*vkey)
	  vkey = "RESULT";

     if (strisame(enctype, "HzEn02")) {
	  saltseed = get_var_as_string(DICT_CONFIG, "HZEN02_SEED");
	  prefix  = "$HzEn02$";
	  encoded = my_encrypt_string_2(value, saltseed, 52);
	  if (!encoded)
	       encoded = my_strdup("");
     } else {
	  encoded = my_strdup("");
     }

     set_var(DICT_VARIABLES, vkey, TYPE_STR,
	     finalval = dupsprintf("%s%s", prefix, encoded));

/*      decoded = Hazel_possibly_decode_value(finalval); */
/*      set_var(DICT_VARIABLES, "DECODED", TYPE_STR, decoded); */

     my_free(encoded);
     nuke_var(fields);

     return my_strdup("");
}


char *do_HZML_Digest(TagDef *tag)
{
     Var   *fields;
     char  *value, *vkey, *digtype, *digest;

     /** Hazel-Digest
	 Value="string"  (HZML)
	 Type="HMAC|MD5|Crypt" (HZML; default MD5)
	 Result="%HZV_key"
	 Key="hmac-key" (HZML)
	 Salt="crypt-salt" (HZML)
     */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     value = get_var_as_string(fields, "VALUE");
     digtype = get_var_as_string(fields, "TYPE");

     vkey = get_var_as_string(fields, "RESULT");
     if (!*vkey)
	  vkey = "RESULT";

     if (strisame(digtype, "HMAC"))
	  digest = Hazel_Digest_HMAC_Hex(value, get_var_as_string(fields, "KEY"));
     else if (strisame(digtype, "CRYPT"))
	  digest = Hazel_Digest_Crypt(value, get_var_as_string(fields, "SALT"));
     else
	  digest = Hazel_Digest_MD5_Hex(value);

     set_var(DICT_VARIABLES, vkey, TYPE_STR, digest);
    
     nuke_var(fields);

     return my_strdup("");
}


char *do_HZML_Date(TagDef *tag)
{
     Var   *fields;
     char  *format, *fn, *cdate, *vkey, *refdate, *adjustment;
     int    gzone;
     time_t seconds, gmtseconds, gmtdiff;
     bool_t MINUSGMT = FALSE;

     /** Hazel_Date
	 Refdate="YYYYMMDD|YYYYMMDDHHMMSS|seconds"
	 Seconds
	 Format="string"  (HZML)
	 GMT
	 LastMod
	 Result="%HZV_key"
	 Adjust="[FP]x[HDMY]" (cf. %HZD format)
     */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     if (get_var_as_boolean(fields, "LASTMOD")) {
	  fn = get_var_as_string(DICT_HAZEL, "TOP_DOC");
	  if (*fn)
	       seconds = fn_lastmod(fn);
	  else
	       seconds = 0;
     } else if (*(refdate = get_var_as_string(fields, "REFSECONDS"))) {
	  seconds = strtoul(refdate, NULL, 10);
     } else if (*(refdate = get_var_as_string(fields, "REFDATE"))) {
	  seconds = Hazel_datetoseconds(refdate);
     } else {
	  seconds = time(NULL);
     }

     if (get_var_as_boolean(fields, "GMT"))
	  gzone = TIMESUB_GMT;
     else
	  gzone = TIMESUB_LOCAL;

     if (*(adjustment = get_var_as_string(fields, "ADJUST"))) {

		/* 20070322 meb: Convert seconds to GMT first if GMT flag not used.
		                 Keep track of the difference to convert back.  This
		                 is all important in case we cross daylight saving time
		                 while doing the adjustment                               */
		if (gzone != TIMESUB_GMT) {
			gmtseconds = mktime(gmtime(&seconds));
			if (gmtseconds >= seconds) {
				gmtdiff = gmtseconds - seconds;
				MINUSGMT = FALSE;
			} else {
				gmtdiff = seconds - gmtseconds;
				MINUSGMT = TRUE;
			}
		}

		gmtseconds = Hazel_HZML_adjust_time(adjustment, &gmtseconds, NULL);

		/* 20070322 meb: Convert back to local time again if GMT flag not used.
		                 Use our gmtdiff value to do this                       */
		if (gzone != TIMESUB_GMT)
			seconds = (MINUSGMT) ? gmtseconds + gmtdiff : gmtseconds - gmtdiff;
	}

     if (get_var_as_boolean(fields, "SECONDS"))
	  cdate = dupsprintf("%lu", seconds);
     else if (get_var_as_boolean(fields, "FORACOOKIE"))
	  cdate = cookie_time(seconds);
     else if (get_var_as_boolean(fields, "HAZELDATE"))
	  cdate = my_timesub("%Y%m%d%H%M%S", &seconds, gzone);
     else if (*(format = get_var_as_string(fields, "FORMAT")))
	  cdate = my_timesub(format, &seconds, gzone);
     else
	  cdate = new_ctime(&seconds, gzone);

     vkey = get_var_as_string(fields, "RESULT");
     if (*vkey) {
	  vkey = UPPERCASE(vkey);
	  set_var(DICT_VARIABLES, vkey, TYPE_STR, cdate);
	  cdate = my_strdup("");
     }

     nuke_var(fields);
     return cdate;
}


char *do_HZML_Info(TagDef * tag)
{
     Var *fields, *single;
     char *skuid, *field, *val;

     /** Hazel_Info
	 Skuid="SKUID"     (HZML; UPPERCASE)
	 Field="fieldname" (HZML; UPPERCASE)
     */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     skuid = UPPERCASE(get_var_as_string(fields, "SKUID"));
     field = UPPERCASE(get_var_as_string(fields, "FIELD"));

     single = new_var(NULL);

     set_var(single, skuid, TYPE_NUM, get_selected_quantity(skuid));
     fill_products(single);

     val = (char *) get_HZML_DBREF_Info(skuid, field);

     nuke_var(single);
     nuke_var(fields);

     return my_strdup(val);
}


char *do_HZML_Currency(TagDef * tag)
{
     Var    *fields;
     char   *tmp_str, *type, *amount_str, *val, *vkey;
     double  amount, converted;

     /** Hazel_Currency
	 Type="currency_code"     (HZML;Default=%HZE_CURRENCY)
	 Amount=MONEY             (HZML)

	 Converts amount from the catalog's assumed base currency to
	 the given type.  Return "n/a" if exchange rates are unavailable.
     */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     tmp_str = get_var_as_string(fields, "TYPE");
     if (!*tmp_str)
	  tmp_str = get_var_as_string(DICT_SHOPPER, "CURRENCY");
     type = tmp_str;

     amount_str = get_var_as_string(fields, "AMOUNT");
     amount = (double)atof(amount_str);

     converted = convert_currency(amount, type);
     if (converted < 0)
	  val = my_strdup("n/a");
     else
	  val = dupsprintf("%.2f", converted);

     vkey = get_var_as_string(fields, "RESULT");
     if (*vkey) {
	  vkey = UPPERCASE(vkey);
	  set_var(DICT_VARIABLES, vkey, TYPE_STR, val);
	  val = my_strdup("");
     }

     nuke_var(fields);
     return val;
}


char *do_HZML_Explode(TagDef *tag)
{
     Var        *fields;
     char       *src, *prefix, *delimiter, *namebuff;
     int         argc, min_argc = 1, max_argc = 9999, highest_argc = 0;
     size_t      digipoint = 0;
     Text       *words;
     TextString *word;

     /** <Hazel-Explode SRC="foo;bar;baz" PREFIX="WORD" DELIMITER=";">

     %HZV_WORD1 = "foo"; %HZV_WORD2 = "bar"; %HZV_WORD3 = "baz";
     */
	
     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     src = get_var_as_string(fields, "SRC");
     if (!*src)
	  src = get_var_as_string(fields, "VALUE");

/*     hzdebug("src=\"%s\";", src); */

     prefix = get_var_as_string(fields, "PREFIX");
     if (!*prefix)
	  prefix = "WORD";
     else
	  UPPERCASE(prefix);

/*     hzdebug("prefix=\"%s\";", prefix); */

     digipoint = strlen(prefix);
     namebuff  = my_malloc(digipoint+4);
     strnzero(namebuff, digipoint+4);
     strcpy(namebuff, prefix);
/*      UPPERCASE(namebuff); */
/*     hzdebug("namebuff=\"%s\";", namebuff); */

     delimiter = get_var_as_string(fields, "DELIMITER");
     if (!*delimiter)
	  delimiter = ";";
/*     hzdebug("delimiter=\"%s\";", delimiter); */

     words = to_words(src, *delimiter);
     for (argc = min_argc, word = words->first; word; word = word->next) {
	  sprintf(namebuff, "%s%d", prefix, argc);
/* 	  hzdebug("namebuff=%s", namebuff); */

	  set_var(DICT_VARIABLES, namebuff, TYPE_STR, my_strdup(word->v));

	  if (argc == max_argc)
	       argc = min_argc;
	  else
	       argc++;

	  highest_argc = argc;
     }

     free_text(words);
     nuke_var(fields);

     my_free(namebuff);

     return my_strdup("");
}


Var  *parse_namespace_root_spec(const char *spec)
{
     Var  *root = NULL;

     if (!*spec)
	  root = NULL;
     else if (strisame(spec, "SHOPPER"))
	  root = DICT_SHOPPER;
     else if (strisame(spec, "INPUT"))
	  root = DICT_INPUT;
     else if (strisame(spec, "COOKIES"))
	  root = DICT_COOKIES;
     else if (strisame(spec, "HAZEL"))
	  root = DICT_HAZEL;
     else if (strisame(spec, "VARIABLES"))
	  root = DICT_VARIABLES;
     else if (strisame(spec, "CONFIG"))
	  root = DICT_CONFIG;
     else if (strisame(spec, "TOTALS"))
	  root = DICT_TOTALS;
     else if (stribeg(spec, "URL"))
	  root = DICT_URL;
     else if (strisame(spec, "SELECTED"))
	  root = DICT_SELECTED;
     else if (stribeg(spec, "ARG"))
	  root = DICT_ARGS;

     return root;
}


Var  *parse_vset_token_spec(const char *spec, char **vkey)
{
     Var  *dict = DICT_VARIABLES;

     if (!strbeg(spec, "%HZ") || (strlen(spec) < 6)) {
	  *vkey = (char *)spec;
     } else {
	  spec += 3;

	  switch (*spec) {
	  case 'A':
	  case 'a':
	       dict = DICT_ARGS;
	       break;
	  case 'M':
	  case 'm':
	       dict = DICT_CONFIG;
	       break;
	  case 'T':
	  case 't':
	       dict = DICT_TOTALS;
	       break;
	  case 'E':
	  case 'e':
	       dict = DICT_SHOPPER;
	       break;
	  case 'R':
      case 'r':
           dict = DICT_SHOPPER_RAW;
           break;
	  case 'H':
	  case 'h':
	       dict = DICT_HAZEL;
	       break;
	  case 'Q':
	  case 'q':
	       dict = DICT_SELECTED;
	       break;
	  case 'U':
	  case 'u':
	       dict = DICT_URL;
	       break;
	  case 'O':
	  case 'o':
	       dict = DICT_CURRENT_ORDER;
	       break;
	  default:
	       dict = DICT_VARIABLES;
	  }

	  spec += 2;
	  *vkey = (char *)spec;
     }

     return dict;
}


char *do_HZML_Vset(TagDef *tag)
{
     Var        *fields, *dict = DICT_VARIABLES;
     char       *vkey, *token, *root;

     /** <Hazel-Vset NAME="variable-name" [ROOT="namespace"]
	             TOKEN="hzmltokenspec"
	             VALUE="variable-value"|RANDOM=wordsize />

	 If only NAME, set a Hazel %HZV variable.  If NAME and ROOT,
	 set NAME in the ROOT namespace.  If TOKEN, set name and root
	 as specified by that token (eg. %HZM_FOO sets FOO in the
	 CONFIG root.)

	 If VALUE, use that value.  If RANDOM, generate a random
	 english-sounding word for the value, with wordsize length
	 (min 1, maximum MAX_STRING.)
	 
     */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);

     /** Grab an pre-HZMLified version of TOKEN to parse destination. **/
     token = my_strdup(get_var_as_string(fields, "TOKEN"));
     HZMLify_fields(fields);

     root = get_var_as_string(fields, "ROOT");
     if (*root)
	  dict = parse_namespace_root_spec(root);

     if (*token)
	  dict = parse_vset_token_spec(token, &vkey);
     else
	  vkey = get_var_as_string(fields, "NAME");

     if (dict != DICT_SELECTED) {
	  char *vval;
	  int   wordsize = 0;
	  
	  if ((wordsize = get_var_as_integer(fields, "RANDOM", 0))) {
	       wordsize = max(1, min(wordsize, MY_MAX_STRING));
	       vval = Hazel_random_word(wordsize);
	  } else {
	       vval = my_strdup(get_var_as_string(fields, "VALUE"));
	  }

	  if (dict && *vkey) {
	       if (dict == DICT_SHOPPER || dict == DICT_SHOPPER_RAW)
		    set_dict_shopper_safe(UPPERCASE(vkey), TYPE_STR, vval);
	       else
	       	    set_var(dict, UPPERCASE(vkey), TYPE_STR, vval);
	  } else {
	       my_free(vval);
	  }
     } else {
	  int q = 0;

	  q = get_var_as_integer(fields, "VALUE", 0);
	  set_selected_quantity(vkey, q);

          /* Experimental fix for handling the processing of cart items via custom cookies.
           * We need to tally the order up after running set_selected_quantity() in order
           * to have access to TOTALS (DICT_TOTALS) like HZT_QUANTITY.  This will allow for
           * the display of items in the cart even if we don't have a user file yet. 
           *
           * If EXPERIMENTAL_TALLY_ORDER:1 is set in hazel.config, we force tally_order() */
          if (get_var_as_boolean(DICT_CONFIG, "EXPERIMENTAL_TALLY_ORDER")) {
               fill_products(DICT_SELECTED);
               tally_order(TRUE);
               hzdebug("experimental_tally_order: forced tally_order() from hzml.c::do_HZML_Vset()");
          }
     }

     nuke_var(fields);
     my_free(token);

     return my_strdup("");
}

char *do_HZML_Getenv(TagDef *tag)
{
     Var        *fields;
     char       *key, *val, *result;

     /** <Hazel-Getenv NAME="environment-variable-name" Result="HZV_KEY">

     Get an environment variable from the operating system.
     Put fetched value into the given HZV_KEY (default "RESULT".)
     */
	
     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     result = get_var_as_string(fields, "RESULT");
     if (*result)
	  UPPERCASE(result);
     else
	  result = "RESULT";

     key = get_var_as_string(fields, "NAME");
     if (*key) {
	  val = getenv(key);

	  if (val)
	       set_var(DICT_VARIABLES, result, TYPE_STR, my_strdup(val));
	  else
	       set_var(DICT_VARIABLES, result, TYPE_NULL);
     }

     nuke_var(fields);
     return my_strdup("");
}


char *do_HZML_Math(TagDef *tag)
{
     Var        *fields, *each;
     int         rtype, frombase;
     double      working, w2;
     char       *vtype, *vkey, *val;
     float       tobasef;

     /** <Hazel-Math VALUE="HZML-value" RESULT="variable-name" OP*="..."
	 Type=FLOAT|INT
	 Base=BaseAlphabet
	 FromBase=BaseAlphabet
	 />

     Perform mathematical manipulations on the given VALUE as specified
     by each attribute with a name prefixed by "OP".  Operations should
     be of the form "+XXX" where `+' can also be `-', `/', `*' or `%'.

     The result is stored in the %HZV_* dictionary under the key specified
     by RESULT.  (By default, %HZV_RESULT.)

     BASE is the base alphabet in which the result is expressed.

     If FROMBASE is given (and between 2 and 62 inclusive), VALUE is
     first converted from that base alphabet.
     */
	
     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     vtype = get_var_as_string(fields, "TYPE");

     vkey = get_var_as_string(fields, "RESULT");
     if (*vkey)
	  vkey = UPPERCASE(vkey);
     else
          vkey = "RESULT";

     if ((frombase = get_var_as_integer(fields, "FROMBASE", 0)))
	  working = (double)Hazel_frombaseXX(
	       get_var_as_string(fields, "VALUE"), frombase);
     else
	  working = get_var_as_float(fields, "VALUE", 0.00);

     for (each = fields->next; each; each = each->next) {
	  if (!stribeg(var_name(each), "OP"))
	       continue;

	  val = var_as_string(each);
	  switch (*val) {
	  case '+':
	       working += atof(val+1);
	       break;
	  case '-':
	       working -= atof(val+1);
	       break;
	  case '*':
	  case 'x':
	  case 'X':
	       working *= atof(val+1);
	       break;
	  case '/':
	       w2 = atof(val+1);
	       if (w2)
		    working /= w2;
	       break;
	  case '%':
	       w2 = atof(val+1);
	       if (w2)
		    working = (int)working % (int)w2;
	       break;
	  }
     }

     if ((tobasef = get_var_as_float(fields, "BASE", 0))) {
	  char *based, *useme;
	  int   space;

	  based = Hazel_tobaseXX(working, (int)tobasef);
	  space = (int)(((tobasef - (int)(tobasef)) * 100) + .5);

/* 	  hzdebug("space=%d;", space); */

	  if (!based) {
	       useme = my_strdup("");
	  } else if (space) {
	       useme = dupsprintf("%*s", space, based);
	       chrsub(useme, ' ', '0');
	       my_free(based);
	  } else {
	       useme = based;
          }

	  set_var(DICT_VARIABLES, vkey, TYPE_STR, useme);
     } else if (stribeg(vtype, "FLOAT")) {
	  if (strlen(vtype) >= 6) {
		  int precision;

		  precision = vtype[5] - '0';
		  set_var(DICT_VARIABLES, vkey, TYPE_STR,
				  dupsprintf("%.*f", precision, working));
		  
	  } else {
		  set_var(DICT_VARIABLES, vkey, TYPE_FLOAT, working);
          }
     } else {
	  set_var(DICT_VARIABLES, vkey, TYPE_INT, (int)working);
     }

     nuke_var(fields);
     return my_strdup("");
}


char *do_HZML_Dims(TagDef *tag)
{
     Var        *fields;
     char       *fn, *vkey, *val,  *tkey;
     struct Hazel_Image_Dimensions dims;

     /** <Hazel-Dims Src="image-path" RESULT="variable-name">

     Read in the given image (path in SRC is assumed to be relative to
     DOC_DIR) and attempt to determine its dimensions.

     Supported formats are GIF, JPEG/JFIF, and PNG.

     The results are stored in the %HZV_* dictionary under the key prefix
     specified by RESULT.  (Default "DIM", %HZV_DIMX for width, %HZV_DIMY
     for height.)
     */
	
     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     fn = get_servable_pathname(get_var_as_string(fields, "SRC"));
     image_size(fn, &dims);

     if (dims.error) {
	  val = Hazel_HZML_output_error("Hazel-Dim: %s: %s", fn, dims.error);
     } else if (*(vkey = get_var_as_string(fields, "RESULT"))) {
	  tkey = dupsprintf("%sX", vkey);
	  set_var(DICT_VARIABLES, tkey, TYPE_INT, dims.x);
	  my_free(tkey);

	  tkey = dupsprintf("%sY", vkey);
	  set_var(DICT_VARIABLES, tkey, TYPE_INT, dims.y);
	  my_free(tkey);

	  val = my_strdup("");
     } else {
	  set_var(DICT_VARIABLES, "DIMX", TYPE_INT, dims.x);
	  set_var(DICT_VARIABLES, "DIMY", TYPE_INT, dims.y);

	  val = my_strdup("");
     }

     my_free(fn);
     nuke_var(fields);

     return val;
}


char *do_HZML_Strip(TagDef *tag)
{
     Var        *fields;
     char       *string, *goners, *vkey, *result;

     /** <Hazel-Strip SRC="string" CHARS="characters-to-strip" [Result=HZVKEY]>

     Strip all characters in string CHARS from string SRC.

     Currently, by default, for backwards compatibility, replace tag with
     the result.

     If COMPLEMENT is given and true, strip characters NOT in chars.
     (4/2/2008 meb -- made COMPLIMENT a synonym for COMPLEMENT -- suck it, grammar nazis)

     If RESULT is given, put the result in that %HZV key and replace tag
     with empty string.  This is the recommended behaviour.
     */
	
     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     string = get_var_as_string(fields, "SRC");
     if (!*string)
	  string = get_var_as_string(fields, "VALUE");

     goners = get_var_as_string(fields, "CHARS");
     result = (get_var_as_boolean(fields, "COMPLEMENT") || get_var_as_boolean(fields, "COMPLIMENT")) ?
	  strstripc(string, goners) : strstrip(string, goners); /* account for possible misspelling of 'complement' */

     /* If RESULT is given, put the result in that %HZV key and */
     /* replace tag with empty string. */
     vkey = get_var_as_string(fields, "RESULT");
     if (*vkey) {
	  set_var(DICT_VARIABLES, UPPERCASE(vkey), TYPE_STR, result);
	  result = my_strdup("");
     }

     nuke_var(fields);
     return result;
}


char *do_HZML_Length(TagDef *tag)
{
     Var        *fields;
     char       *string, *vkey, *result;

     /** <Hazel-Length SRC="string" [Result=HZVKEY]>

     Determine the length of "string" defined in SRC (or VALUE).

     Currently, by default, for backwards compatibility, replace tag with
     the result.

     If RESULT is given, put the result in that %HZV key and replace tag
     with empty string.  This is the recommended behaviour.
     */
	
     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     string = get_var_as_string(fields, "SRC");
     if (!*string)
	  string = get_var_as_string(fields, "VALUE");

     result = dupsprintf("%d",strlen(string));

     /* If RESULT is given, put the result in that %HZV key and */
     /* replace tag with empty string. */
     vkey = get_var_as_string(fields, "RESULT");
     if (*vkey) {
	  set_var(DICT_VARIABLES, UPPERCASE(vkey), TYPE_STR, result);
	  result = my_strdup("");
     }

     nuke_var(fields);
     return result;
}


char *do_HZML_Subst(TagDef *tag)
{
     Var        *fields;
     char       *vkey, *result, *capmode;
     char       *string, *search, *replace;

     /** <Hazel-Subst Value="string" Search="string" RE="pattern"
	 Replace="string" [Result=HZVKEY]
	 Uppercase Lowercase Capitalize=Word|Sentence >

     Replace all instances of SEARCH in VALUE with REPLACE, putting
     value in RESULT (default RESULT, ie. %HZV_RESULT.)

     Eg. for:

     <Hazel-Subst Value="DUCK" Search="UCK" Replace="ORK">

     %HZV_RESULT would have the value "DORK".
     */
	
     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);

     if (*(get_var_as_string(fields, "RE"))) {

	  /** These are individually HZMLsubbed because Quinn can't decide **/
	  /** when REPLACE should be rendered HZML: now, or allow each **/
	  /** iteration of the regsub loop to do it, to allow use of %HZV_RE? **/

	  string = hzmlsub(get_var_as_string(fields, "VALUE"));
	  search = hzmlsub(get_var_as_string(fields, "RE"));
	  replace = hzmlsub(get_var_as_string(fields, "REPLACE"));

	  result = Hazel_regsub(string, search, replace);
	  
	  my_free(string);
	  my_free(search);
     } else {
	  HZMLify_fields(fields);

	  string = get_var_as_string(fields, "VALUE");
	  search = get_var_as_string(fields, "SEARCH");
	  replace = get_var_as_string(fields, "REPLACE");

	  if (!*search)
	       result = my_strdup(string);
	  else
	       result = strsub(string, search, replace);
     }

     /* If RESULT is given, put the result in that %HZV key and */
     /* replace tag with empty string. */
     vkey = get_var_as_string(fields, "RESULT");
     if (!*vkey)
	  vkey = "RESULT";

     if (get_var_as_boolean(fields, "UPPERCASE"))
	  UPPERCASE(result);
     else if (get_var_as_boolean(fields, "LOWERCASE"))
	  lowercase(result);

     capmode = get_var_as_string(fields, "CAPITALIZE");
     if (stribeg(capmode, "word")) {
	  Hazel_Capitalize_words(result);
     } else if (stribeg(capmode, "sentence")) {
	  Hazel_Capitalize_sentences(result);
     } else if (is_true(capmode)) {
	  *result = toupper(*result);
     }

     set_var(DICT_VARIABLES, vkey, TYPE_STR, result);

     nuke_var(fields);
     return my_strdup("");
}

#define hz_regcomp hs_regcomp
#define hz_regerror hs_regerror
#define hz_regfree hs_regfree
#define hz_regexec hs_regexec

char *Hazel_regex_comp(const char *string, const char *pattern)
{
     char        iterchar = '0';
     char       *val, vkey[4] = "RE0";
     char       *match_failed;
     regex_t     re;
     int         result, re_cflags = 0, re_eflags = 0, matchlen, i;
     char        re_errbuf[HAZEL_RE_ERR_MAX+1];
     regmatch_t  re_subs[HAZEL_RE_NS];

     /** regex_comp(string, RE_pattern)
	 Sets %HZV_RE* variables and returns NULL if the match succeeded.
	 Returns a (freeable) string "No match." if there was no match.
	 Returns a (freeable) string describing the error if there was one.

	 In all cases, resets/discards any previous %HZV_RE* values.

	 Uses Henry Spencer's regular expression library.
     */
	
     /** Reset the %HZV_RE* fields. **/
     for (iterchar = '0', i = 0; i < HAZEL_RE_NS; iterchar++, i++) {
	  vkey[2] = iterchar;
	  set_var(DICT_VARIABLES, vkey, TYPE_NULL);
     }
     vkey[2] = '0';

     /** Check for a blank pattern. **/
     if (!pattern || !*pattern)
	  return my_strdup("no pattern");

     /** Compile the regular expression. **/
     result = hz_regcomp(&re, pattern, re_cflags|REG_EXTENDED|REG_ICASE);
     if (result) {
	  char *errmsg;

	  hz_regerror(result, &re, re_errbuf, HAZEL_RE_ERR_MAX);
	  errmsg = my_strdup(re_errbuf);
	  hz_regfree(&re);

	  return errmsg;
     }

     /** Execute the regular expression. **/
     result = hz_regexec(&re, string, (size_t)HAZEL_RE_NS, re_subs, re_eflags);
     if (result) {
	  char *errmsg;

	  hz_regerror(result, &re, re_errbuf, HAZEL_RE_ERR_MAX);
	  errmsg = my_strdup(re_errbuf);
	  hz_regfree(&re);

	  return errmsg;
     }

/*      hzdebug("result=%d;", result); */

     /** Fill %HZV_RE0 with the entire matching string. **/
     matchlen = (int)(re_subs[0].rm_eo - re_subs[0].rm_so);
     if (re_subs[0].rm_so != -1) {
	  if (matchlen)
	       val = dupsprintf("%.*s", matchlen, string + re_subs[0].rm_so);
	  else
	       val = dupsprintf("%.1s", string + re_subs[0].rm_so);

/* 	  hzdebug("%s=%s;", vkey, val); */
	  set_var(DICT_VARIABLES, vkey, TYPE_STR, val);
	  match_failed = NULL;
     } else {
	  match_failed = my_strdup("No match.");
     }

     /** Fill %HZV_RE1 through %HZV_RE9 with the submatches. **/
     if (!match_failed) {
	  for (iterchar = '0', i = 0; i < HAZEL_RE_NS; iterchar++, i++) {
	       vkey[2] = iterchar;

	       if (re_subs[i].rm_so == -1)
		    continue;

	       val = dupsprintf("%.*s", (int)(re_subs[i].rm_eo - re_subs[i].rm_so),
				string + re_subs[i].rm_so);

/* 	  hzdebug("%s=%s;", vkey, val); */
	       set_var(DICT_VARIABLES, vkey, TYPE_STR, val);
	  }
     }
     
     /** Free the compiled pattern and return. **/
     hz_regfree(&re);

     return match_failed;
}


int Hazel_regmatch(const char *string, const char *pattern)
{
     int         match_failed;
     regex_t     re;
     int         result, re_cflags = 0, re_eflags = 0, matchlen;
     regmatch_t  re_subs[HAZEL_RE_NS];

     /** Hazel_regmatch(string, RE_pattern)
	 Returns 0 if the string matches the pattern, -1 if there was an
	 error, and 1 if no match.
	 Does not dset parenthetical match results in %HZV_RE*.
     */
	
     /** Check for a blank pattern. **/
     if (!pattern || !*pattern) {
	  return -1;
     }

     /** Compile the regular expression. **/
     result = hz_regcomp(&re, pattern, re_cflags|REG_EXTENDED|REG_ICASE);
     if (result) {
	  hz_regfree(&re);
	  return -1;
     }

     /** Execute the regular expression. **/
     result = hz_regexec(&re, string, (size_t)HAZEL_RE_NS, re_subs, re_eflags);
     if (result) {
	  hz_regfree(&re);
	  return -1;
     }

     matchlen = (int)(re_subs[0].rm_eo - re_subs[0].rm_so);
     if (re_subs[0].rm_so != -1)
	  match_failed = 0;
     else
	  match_failed = 1;

     hz_regfree(&re);
     return match_failed;
}


char *Hazel_regsub(const char *string, const char *pattern, const char *replace)
{
     char        iterchar = '0';
     char       *searchable, *tmpsearchable;
     Stream     *replacement = NULL;
     char       *val, vkey[4] = "RE0";
     regex_t     re;
     int         result, re_cflags = 0, re_eflags = 0, i, keepgoing=1;
     char        re_errbuf[HAZEL_RE_ERR_MAX+1];
     regmatch_t  re_subs[HAZEL_RE_NS];

     /** regsub(string, RE_pattern, HZML_replacement)
	 Replaces the regular expression pattern with the replacement text.
	 Returns the new string.

	 Uses Henry Spencer's regular expression library.
     */

     /** Check for a blank pattern. **/
     if (!pattern || !*pattern) {
	  return my_strdup(string);
     }

     /** Reset the %HZV_RE* fields. **/
     for (iterchar = '0', i = 0; i < HAZEL_RE_NS; iterchar++, i++) {
	  vkey[2] = iterchar;
	  set_var(DICT_VARIABLES, vkey, TYPE_NULL);
     }

     /** Compile the regular expression. **/
     result = hz_regcomp(&re, pattern, re_cflags|REG_EXTENDED|REG_ICASE);
     if (result) {
	  hz_regerror(result, &re, re_errbuf, HAZEL_RE_ERR_MAX);
	  hz_regfree(&re);

	  return my_strdup(string);
     }

     searchable = my_strdup(string);
     replacement = NULL;

/*      hzdebug("QQQ: searchable='%s'; pattern='%s'; replace='%s';", searchable, pattern, replace); */

     /** Execute the regular expression. **/
     while (keepgoing && !hz_regexec(&re, searchable, (size_t)HAZEL_RE_NS, re_subs, re_eflags)) {
	  if (re_subs[0].rm_so == -1)
	       break;

	  if (!replacement)
	       replacement = new_stream(strlen(string) * 2);

	  stream_printf(replacement, "%.*s", re_subs[0].rm_so, searchable);

	  for (iterchar = '0', i = 0; i < HAZEL_RE_NS; iterchar++, i++) {
	       vkey[2] = iterchar;
	       
	       if (re_subs[i].rm_so == -1)
		    continue;

	       val = dupsprintf("%.*s", (int)(re_subs[i].rm_eo - re_subs[i].rm_so),
				string + re_subs[i].rm_so);
	       
	       set_var(DICT_VARIABLES, vkey, TYPE_STR, val);
	  }

/* 	  tmpreplacement = hzmlsub(replace); */
/* 	  stream_puts(replacement, tmpreplacement); */
	  stream_puts(replacement, replace);

/* 	  hzdebug("searchable='%s'; replace='%s'; tmpreplacement='%s';", searchable, replace, tmpreplacement); */
/* 	  my_free(tmpreplacement); */

	  tmpsearchable = my_strdup(searchable + re_subs[0].rm_eo);
	  my_free(searchable);
	  searchable = tmpsearchable;

	  keepgoing = 0;
     }
     
     /** Free the compiled pattern and searchable string and return. **/
     hz_regfree(&re);

     if (replacement)
	  stream_puts(replacement, searchable);
     my_free(searchable);

     return replacement ? empty_stream(replacement) : my_strdup(string);
}


char *do_HZML_Regex(TagDef *tag)
{
     Var        *fields;
     char       *pattern, *string, *val, *errmsg;

     /* <Hazel-Regex Value="string" Pattern="re-pattern>

     Perform regular expression pattern matching on the given Value.
     Uses Henry Spencer's regular expression library.
     */
	
     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     pattern = get_var_as_string(fields, "PATTERN");
     if (!*pattern)
	  pattern = get_var_as_string(fields, "RE");

     string  = get_var_as_string(fields, "VALUE");

     if ((errmsg = Hazel_regex_comp(string, pattern))) {
	  val = Hazel_HZML_output_error("Hazel-Regex error: %s", errmsg);
	  my_free(errmsg);
     } else
	  val = my_strdup("");

     nuke_var(fields);
     return val;
}

/**************************************************************************/
/* HZML HAZEL_CHOICE Rendering Functions ********************************* */
/**************************************************************************/

bool_t evaluate_HZML_Choice(Var *fields)
{
     char  *parsed, *rhv;
     Var   *tmp_var;
     int    loop_result, result, and_logic;

     /* welcome to some fucked up syntax */
     /* must learn lex/yacc and write hazel scripting language... */

     parsed = get_var_as_string(fields, "VALUE");
     if (!*parsed)
	  parsed = get_var_as_string(fields, "TOKEN");

     and_logic = get_var_as_boolean(fields, "AND");
     result    = -1;

     for (tmp_var = fields->next; tmp_var != NULL; tmp_var = tmp_var->next) {
	  loop_result = -1;
	  rhv         = var_as_string(tmp_var);

	  if (strbeg(tmp_var->name, "EXPR")) {
	       /* parsed token matches the given search expression */
	       /* multiple EXPR attributes can be given by using */
	       /* different suffix (eg. EXPR1, EXPR2, EXPR3). */
	       loop_result = search_comp(parsed, rhv) ? 1 : 0;
	  } else if (strbeg(tmp_var->name, "FEXISTS")) {
	       /* rhv (filename w/full path) exists */
	       loop_result = fn_exists(rhv, "r") ? 1 : 0;
	  } else if (strbeg(tmp_var->name, "RE")) {
	       char  *re_error;

	       re_error = Hazel_regex_comp(parsed, rhv);

	       if (re_error) {
		    loop_result = 0;
		    my_free(re_error);
	       } else {
		    loop_result = 1;
	       }
	  } else if (strbeg(tmp_var->name, "SEQ")) {
	       /* parsed token equals rhv */
	       loop_result = strisame(parsed, rhv) ? 1 : 0;
	  } else if (strbeg(tmp_var->name, "SNE")) {
	       /* parsed token does not equal rhv */
	       loop_result = strisame(parsed, rhv) ? 0 : 1;
	  } else if (strbeg(tmp_var->name, "SIN")) {
	       /* parsed token contains rhv */
	       loop_result = my_stristr(parsed, rhv) ? 1 : 0;
	  } else if (strbeg(tmp_var->name, "SNI")) {
	       /* parsed token does not contain rhv */
	       loop_result = my_stristr(parsed, rhv) ? 0 : 1;
	  } else if (strbeg(tmp_var->name, "GT")) {
	       /* integer value of parsed token is greater than rhv */
	       loop_result = (atof(parsed) > atof(rhv)) ? 1 : 0;
	  } else if (strbeg(tmp_var->name, "GE")) {
	       /* integer value of parsed token is greater than or equal to rhv */
	       loop_result = (atof(parsed) >= atof(rhv)) ? 1 : 0;
	  } else if (strbeg(tmp_var->name, "LT")) {
	       /* integer value of parsed token is less than rhv */
	       loop_result = (atof(parsed) < atof(rhv)) ? 1 : 0;
	  } else if (strbeg(tmp_var->name, "LE")) {
	       /* integer value of parsed token is less than or equal to rhv */
	       loop_result = (atof(parsed) <= atof(rhv)) ? 1 : 0;
	  } else if (strbeg(tmp_var->name, "EQ")) {
	       /* integer value of parsed token is equal to rhv */
	       loop_result = (atof(parsed) == atof(rhv)) ? 1 : 0;
	  } else if (strbeg(tmp_var->name, "NE")) {
	       /* integer value of parsed token is not equal to rhv */
	       loop_result = (atof(parsed) != atof(rhv)) ? 1 : 0;
	  } else if (strbeg(tmp_var->name, "MOD")) {
	       /* integer value of parsed token is not equal to rhv */
	       if (atoi(rhv))
		    loop_result = (atoi(parsed) % atoi(rhv)) ? 1 : 0;
	       else
		    loop_result = 0;
	  } else if (strbeg(tmp_var->name, "BEFORE")) {
	       /* parsed token is before the given date */
	       loop_result = (Hazel_datecmp(parsed, rhv) < 0) ? 1 : 0;
	  } else if (strbeg(tmp_var->name, "AFTER")) {
	       /* parsed token is after the given date */
	       loop_result = (Hazel_datecmp(parsed, rhv) > 0) ? 1 : 0;
	  } else if (strbeg(tmp_var->name, "PAST")) {
	       /* parsed token is in the past */
	       loop_result = (Hazel_datecmp(parsed, NULL) < 0) ? 1 : 0;
	  } else if (strbeg(tmp_var->name, "PRESENT")) {
	       /* parsed token is in the past */
	       loop_result = (Hazel_datecmp(parsed, NULL) == 0) ? 1 : 0;
	  } else if (strbeg(tmp_var->name, "FUTURE")) {
	       /* parsed token is in the future */
	       loop_result = (Hazel_datecmp(parsed, NULL) > 0) ? 1 : 0;
	  }

/* 	if (and_logic) */
/* 	    hzdebug("loop_result = %d; parsed = \"%s\"; %s; rhv = \"%s\";", loop_result, parsed, tmp_var->name, rhv); */

	  if (loop_result < 0)
	       ;
	  else if (loop_result)
	       result = loop_result;
	  else if (and_logic) {
	       result = 0;
	       break;
	  }
	  else if (result < 0)	/* only set false if no result yet */
	       result = 0;
     }

     if (result < 0)
	  result = is_true(parsed);

/*     if (and_logic) */
/* 	hzdebug("result = %s;", result ? "TRUE" : "FALSE"); */

     return result ? TRUE : FALSE;
}


char *do_HZML_Choice(TagDef *tag)
{
     Var *fields;
     char *val;

     /** Hazel_Choice
	 True="string"  (HZML)
	 False="string" (HZML)
	 ...
     */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     if (evaluate_HZML_Choice(fields))
	  val = my_strdup(get_var_as_string(fields, "TRUE"));
     else
	  val = my_strdup(get_var_as_string(fields, "FALSE"));

     nuke_var(fields);

     return val;
}

char *do_HZML_True(TagDef * tag)
{
     Var *fields;
     char *val;

     /** Hazel_True
	 ...
     */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     if (evaluate_HZML_Choice(fields)) {
	  Text *rendered;

	  rendered = render_HZML_Text(tag->body, FALSE);
	  val = text_tostring(rendered);

	  free_text(rendered);
     } else {
	  val = my_strdup("");
     }

     nuke_var(fields);
     return val;
}

char *do_HZML_False(TagDef * tag)
{
     Var *fields;
     char *val;

     /** Hazel_False
	 ...
     */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     if (evaluate_HZML_Choice(fields)) {
	  val = my_strdup("");
     } else {
	  Text *rendered;

	  rendered = render_HZML_Text(tag->body, FALSE);

	  val = text_tostring(rendered);

	  free_text(rendered);
     }

     nuke_var(fields);
     return val;
}

/**************************************************************************/
/* HZML Special Plugin-Handled Function
/*       Pass in relevant TagDef elements as Var to plugin
/**************************************************************************/
char *do_HZML_Plugin_Handled(TagDef *tag)
{
     Var *fields, *parms;
     Text *body;
     TextString *ts;
     Stream *bodystrm;
     char *val;

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     /* Must initialize tag->body for single tags (tags that aren't loops) before
        handing it over to our plugin.                                          */
     if (!tag->body)
	  tag->body = new_text(NULL);

     parms = create_var(NULL, "NAME", create_value(TYPE_STR, tag->name),
			"DEF_DONE", create_value(TYPE_VAR, fields),
			"BODY", create_value(TYPE_TEXT, tag->body), NULL);

     /* The result comes back as the body */
     if (poll_plugins("plugin_do_hzml_tag", parms) == PLUGIN_HANDLED) {
	  hzdebug("HZML Tag [%s] was plugin handled.", tag->name);

	  /* Grab the body, and loop its contents into a regular string */
	  body = get_var_as_text(parms, "BODY");
	  /* Not using text_tostring() in case body is huge */
	  bodystrm = new_stream(MY_MAX_STRING);
	  for (ts = body->first; ts != NULL; ts = ts->next)
               stream_puts(bodystrm, ts->v);
	  val = empty_stream(bodystrm);
     } else {
	  val = my_strdup("");
     }

     nuke_var(fields);

     return val;
}

/* print out the Hazel or HAM version number*/
char *do_HZML_Version(TagDef *tag)
{
     Var *fields;
     char *val = NULL, *src = NULL;

     /** <Hazel-Version SRC="HAM;Hazel"/>

     Print out the current Hazel or HAM version number
     */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     src = get_var_as_string(fields, "SRC");

     if (strisame(src, "ham"))
         val = get_var_as_string(DICT_HAZEL, "HAM_VERSION");
     else
         val = get_var_as_string(DICT_HAZEL, "HAZEL_VERSION");

     nuke_var(fields);

     return val;
}

/* A tag to immediately redirect to given URL */
char *do_HZML_Redirect(TagDef *tag)
{
     Var *fields;
     char *val = NULL, *url = NULL;

     /* <Hazel-Redirect URL="http://www.example.com/"/> */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     url = get_var_as_string(fields, "URL");

     print_redirection(url);
     
     nuke_var(fields);
     
     return 0;
}

/* A tag to immediately issue a 404 code to the browser with possible message */
char *do_HZML_Notfound(TagDef *tag)
{
     Var *fields;
     char *val = NULL, *message = NULL;

     /* <Hazel-Notfound MESSAGE="This item was not found."/> */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     message = my_strdup(get_var_as_string(fields, "MESSAGE"));

     nuke_var(fields);

     /* TODO: clean message with hzml_special_chars_encode() */
     croak_custom_message("404", "error", message, TRUE, NULL);
     
     return 0;
}

/* get the last modification time of the given file in SRC */
char *do_HZML_FileModTime(TagDef *tag)
{
     Var *fields;
     char *val = NULL, *src = NULL, *basedir = NULL, *fn = NULL;
     time_t lastmod = 0;

     /** <Hazel-FileMTime SRC="graphics/image.jpg"/>

     Print out the last modification time of the given file (must be inside DOC_DIR)
     */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     src = get_var_as_string(fields, "SRC");
     basedir = get_var_as_string(DICT_CONFIG, "DOC_DIR");
     if (*src && *basedir) {
         fn = dupsprintf("%s/%s", basedir, src);
         lastmod = fn_lastmod(fn);
         my_free(fn);
         if (lastmod > 0)
             val = dupsprintf("%lu", lastmod);
     }
     nuke_var(fields);
     if (val == NULL)
         val = my_strdup("0");
     return val;
}

/**************************************************************************/
/* HZML Loop-Rendering Functions ***************************************** */
/**************************************************************************/
char *do_HZML_Loop(TagDef *tag)
{
     Var *fields;
     char *type = NULL, *val = NULL;

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     type = UPPERCASE(get_var_as_string(fields, "TYPE"));

     if (!(*type)) {
	  val = render_HZML_Generic_Loop(tag->body, fields);
     } else if (stribeg(type, "AISLE")) {
	  fill_products(DICT_AISLE);
	  val = render_HZML_Product_Loop(tag->body, DICT_AISLE, fields);
     } else if (stribeg(type, "COUNTRY")) {
     	  val = render_HZML_Country_Loop(tag->body, 
     		get_var_as_string(fields, "SRC"));
     } else if (stribeg(type, "CREDIT")) {
	  val = render_HZML_Credit_Type_Loop(tag->body, 
		get_var_as_string(fields, "SRC"));
     } else if (stribeg(type, "CURRENCY")) {
	  val = render_HZML_Currency_Loop(tag->body);
     } else if (stribeg(type, "DIR")) {
	  val = render_HZML_Directory_Loop(tag->body, fields);
     } else if (stribeg(type, "DUMP")) {
	  val = render_HZML_Dump_Loop(tag->body, fields);
     } else if (stribeg(type, "FILE")) {
	  val = render_HZML_File_Loop(tag->body, fields);
     } else if (stribeg(type, "MATCH")) {
	  int first = 0, last = 0;

	  if (get_var_as_boolean(fields, "ALL"))
	       reload_historical_query(0, -1);
	  else if ((first = get_var_as_integer(fields, "FIRSTRESULT", -1)) > 0)
	       reload_historical_query(first, get_var_as_integer(fields, "LASTRESULT", -1));
	  else if ((last = get_var_as_integer(fields, "LASTRESULT", -1)) > 0)
	       reload_historical_query(0, last);

	  fill_products(DICT_MATCHES);
	  add_ranks_to_matching_products();
	  val = render_HZML_Product_Loop(tag->body, DICT_MATCHES, fields);
     } else if (stribeg(type, "NOTE")) {
	  val = render_HZML_Note_Loop(tag->body, fields);
     } else if (strisame(type, "OPTGROUP")) {
	  val = render_HZML_Options_Group_Loop(tag->body, 
		UPPERCASE(get_var_as_string(fields, "OPTIONS")));
     } else if (stribeg(type, "OPTIONED")) {
	  val = render_HZML_Optioned_Loop(tag->body, 
		UPPERCASE(get_var_as_string(fields, "BASE")), 
		UPPERCASE(get_var_as_string(fields, "OPTIONS")), 
		UPPERCASE(get_var_as_string(fields, "GROUP")));
     } else if (strisame(type, "OPTIONS")) {
	  val = render_HZML_Options_Loop(tag->body, 
		UPPERCASE(get_var_as_string(fields, "GROUP")), 
		UPPERCASE(get_var_as_string(fields, "SRC")));
     } else if (strisame(type, "OPTIONS_EXT")) {
	  val = render_HZML_Options_Loop_Extended(tag->body, 
		UPPERCASE(get_var_as_string(fields, "GROUP")), 
		UPPERCASE(get_var_as_string(fields, "SRC")));
     } else if (stribeg(type, "PAYMENT")) {
	  val = render_HZML_Payment_Method_Loop(tag->body, 
		get_var_as_string(fields, "SRC"));
     } else if (stribeg(type, "PICKUP")) {
	  val = render_HZML_Product_Loop(tag->body, DICT_PICKUPS, fields);
     } else if (stribeg(type, "PRODUCT")) {
	  Var   *products = NULL;
	  char  *src = NULL, *group = NULL;

	  if (get_var_as_boolean(fields, "ALL")) {
	       SearchQuery *query = NULL;

	       products = new_var(NULL);
	       src = dupsprintf("+SKUID[");

	       query = new_SearchQuery(src, GROUP_LOOP_MAXHITS, FALSE, TRUE);
	       if (query) {
		    doSearch(query, FALSE);
		    if (query->skuids)
			 list_into_var(query->skuids, products);
		    free_SearchQuery(query);
	       }
	  } else if (*(group = get_var_as_string(fields, "GROUP"))) {
	       SearchQuery *query = NULL;

	       products = new_var(NULL);
	       src = dupsprintf("+GROUP=%s", group);

	       query = new_SearchQuery(src, GROUP_LOOP_MAXHITS,
		    get_var_as_boolean(fields, "SpellCheck"), TRUE);
	       if (query) {
		    doSearch(query, FALSE);
		    if (query->skuids)
			 list_into_var(query->skuids, products);
		    free_SearchQuery(query);
	       }
	  } else {
	       Text       *words = NULL;
	       TextString *ts = NULL;

	       products = new_var(NULL);
	       src = UPPERCASE(get_var_as_string(fields, "SRC"));
	       words = to_words(src, ';');

	       for (ts = words->first; ts; ts = ts->next)
		    set_var(products, ts->v, TYPE_NUM,
			    get_selected_quantity(ts->v));

	       free_text(words);
	  }

	  fill_products(products);
	  val = render_HZML_Product_Loop(tag->body, products, fields);

	  nuke_var(products);
     } else if (stribeg(type, "SELECTED")) {
	  val = render_HZML_Product_Loop(tag->body, DICT_SELECTED, fields);
     } else if (stribeg(type, "SHIPPING")) {
	  val = render_HZML_Shipping_Method_Loop(tag->body, 
		get_var_as_string(fields, "SRC"));
     } else if (stribeg(type, "STATE")) {
	  val = render_HZML_State_Loop(tag->body, 
		get_var_as_string(fields, "SRC"));
     } else if (stribeg(type, "QUERY")) {
	  val = render_HZML_Query_Loop(tag->body, fields);
     } else if (stribeg(type, "WORD")) {
	  val = render_HZML_Word_Loop(tag->body, fields);
     } else {
	  val = Hazel_HZML_output_error("Unknown loop type \"%s\"", type);
     }

     nuke_var(fields);

     return val;
}

/*
 * Loop over Countries (US, CA). If the code variable is set it will loop over 
 * codes separated by semi-colon, else it will return an html list of all 
 * countries. 
 *
 * Return html list of countries or an error message if something 
 * goes wrong as an html comment.
 */
char *render_HZML_Country_Loop(Text *body, const char *codes)
{
    FILE          *fp = NULL;
    char          *fn = NULL, *tmp_str = NULL;
    char	  *code = NULL, *desc = NULL;
    char           buffer[MY_MAX_STRING+1];
    Text          *words = NULL, *t_codes = NULL, *item = NULL, *full = NULL;
    TextString    *ts = NULL, *word = NULL, *code_ts = NULL;
    bool_t         gotsome = FALSE;
    int            loopcount = 0, old_loopcount = 0;

    fn = get_countries_file_pathname();
    fp = fopen(fn, "r");
    my_free(fn);

    if (fp == NULL)
	return Hazel_HZML_output_error("error reading your countries file");

    old_loopcount = get_var_as_integer(DICT_HAZEL, "COUNTRY_LOOP_COUNT", 0);
    set_var(DICT_HAZEL, "COUNTRY_LOOP_COUNT", TYPE_INT, 0);

    full = new_text(NULL);

    if (*codes) {
	t_codes = to_words(codes, ';');

	while (my_fgets(buffer, MY_MAX_STRING, fp)) {
	    char *r = NULL;
	    r = strchr(buffer, '#');
	    if (r) /* get string up to comment */
		tmp_str = trim_ws(strdupuntil(buffer, r));
	    else
		tmp_str = trim_ws(my_strdup(buffer));
	    if (tmp_str && strchr(tmp_str, ';')) { /* if line contains a semicolon */
		words = to_words(tmp_str, ';');
		if (!words || !isalpha(*words->first->v)) { continue; }
		word = words->first;
		code = word->v;
		word = word->next;
		desc = word->v;
		for (code_ts = t_codes->first; code_ts; code_ts = code_ts->next) {
		    if (strsame(code_ts->v, code)) { /* matching code */
			set_var(DICT_HAZEL, "COUNTRY_LOOP_COUNT", TYPE_INT, ++loopcount);
			set_var(DICT_HAZEL, "CODE", TYPE_STR, my_strdup(code));
			set_var(DICT_HAZEL, "DESC", TYPE_STR, my_strdup(desc));
			item = render_HZML_Text(body, FALSE);
			text_addstring(full, text_tostring(item));
			free_text(item);
			gotsome = TRUE;
		    }
		}
	    }
	    if (tmp_str) { my_free(tmp_str); }
	}
    } else {
	while (my_fgets(buffer, MY_MAX_STRING, fp)) {
	    char *r = NULL;
	    r = strchr(buffer, '#');
	    if (r) /* get string up to comment */
		tmp_str = trim_ws(strdupuntil(buffer, r));
	    else
		tmp_str = trim_ws(my_strdup(buffer));
	    if (tmp_str && strchr(tmp_str, ';')) { /* if line contains a semicolon */
		words = to_words(tmp_str, ';');
		if (!words || !isalpha(*words->first->v)) { continue; }
		word = words->first;
		code = word->v;
		word = word->next;
		desc = word->v;
		set_var(DICT_HAZEL, "COUNTRY_LOOP_COUNT", TYPE_INT, ++loopcount);
		set_var(DICT_HAZEL, "CODE", TYPE_STR, my_strdup(code));
		set_var(DICT_HAZEL, "DESC", TYPE_STR, my_strdup(desc));
		item = render_HZML_Text(body, FALSE);
		text_addstring(full, text_tostring(item));
		free_text(item);
		gotsome = TRUE;
	    }
	    if (tmp_str) { my_free(tmp_str); }
	}
    }

    fclose(fp);
    if (gotsome) {
	tmp_str = text_tostring(full);
	set_var(DICT_HAZEL, "COUNTRY_LIST", TYPE_STR, tmp_str);
	set_var(DICT_HAZEL, "COUNTRY_LOOP_COUNT", TYPE_INT, old_loopcount);
	set_var(DICT_HAZEL, "COUNTRY_LOOP_TOTAL", TYPE_INT, loopcount);
    } else {
	tmp_str = Hazel_HZML_output_error("No countries found.");
	unset_var(DICT_HAZEL, "COUNTRY_LIST");
	set_var(DICT_HAZEL, "COUNTRY_LOOP_COUNT", TYPE_INT, 0);
	set_var(DICT_HAZEL, "COUNTRY_LOOP_TOTAL", TYPE_INT, 0);
    }

    if (t_codes)
	free_text(t_codes);
    if (words)
	free_text(words);
    if (full)
	free_text(full);

    return tmp_str;
}

/*
 * Loop over Credit Types (credit_card, payflowpro). If the code variable
 * is set it will loop over codes separated by semi-colon, else it will
 * return an html list of all credit types. 
 *
 * Return html list of credit types or an error message if something 
 * goes wrong as an html comment.
 */
char *render_HZML_Credit_Type_Loop(Text *body, const char *codes)
{
    FILE          *fp = NULL;
    char          *fn = NULL, *tmp_str = NULL;
    char          *code = NULL, *desc = NULL;
    char           buffer[MY_MAX_STRING+1];
    Text          *words = NULL, *t_codes = NULL, *item = NULL, *full = NULL;
    TextString    *ts = NULL, *word = NULL, *code_ts = NULL;
    bool_t         gotsome = FALSE;
    int            loopcount = 0, old_loopcount = 0;

    fn = get_credit_types_file_pathname();
    fp = fopen(fn, "r");
    my_free(fn);

    if (fp == NULL)
	return Hazel_HZML_output_error("error reading your credit types file");

    old_loopcount = get_var_as_integer(DICT_HAZEL, "CREDIT_LOOP_COUNT", 0);
    set_var(DICT_HAZEL, "CREDIT_LOOP_COUNT", TYPE_INT, 0);

    full = new_text(NULL);

    if (*codes) {
	t_codes = to_words(codes, ';');

	while (my_fgets(buffer, MY_MAX_STRING, fp)) {
	    char *r = NULL;
	    r = strchr(buffer, '#');
	    if (r) /* get string up to comment */
		tmp_str = trim_ws(strdupuntil(buffer, r));
	    else
		tmp_str = trim_ws(my_strdup(buffer));
	    if (tmp_str && strchr(tmp_str, ';')) { /* if line contains a semicolon */
		words = to_words(tmp_str, ';');
		if (!words || !isalpha(*words->first->v)) { continue; }
		word = words->first;
		code = word->v;
		word = word->next;
		desc = word->v;
		for (code_ts = t_codes->first; code_ts; code_ts = code_ts->next) {
		    if (strsame(code_ts->v, code)) { /* matching code */
			set_var(DICT_HAZEL, "CREDIT_LOOP_COUNT", TYPE_INT, ++loopcount);
			set_var(DICT_HAZEL, "CODE", TYPE_STR, my_strdup(code));
			set_var(DICT_HAZEL, "DESC", TYPE_STR, my_strdup(desc));
			item = render_HZML_Text(body, FALSE);
			text_addstring(full, text_tostring(item));
			free_text(item);
			gotsome = TRUE;
		    }
		}
	    }
	    if (tmp_str) { my_free(tmp_str); }
	}
    } else {
	while (my_fgets(buffer, MY_MAX_STRING, fp)) {
	    char *r = NULL;
	    r = strchr(buffer, '#');
	    if (r) /* get string up to comment */
		tmp_str = trim_ws(strdupuntil(buffer, r));
	    else
		tmp_str = trim_ws(my_strdup(buffer));
	    if (tmp_str && strchr(tmp_str, ';')) { /* if line contains a semicolon */
		words = to_words(tmp_str, ';');
		if (!words || !isalpha(*words->first->v)) { continue; }
		word = words->first;
		code = word->v;
		word = word->next;
		desc = word->v;
		set_var(DICT_HAZEL, "CREDIT_LOOP_COUNT", TYPE_INT, ++loopcount);
		set_var(DICT_HAZEL, "CODE", TYPE_STR, my_strdup(code));
		set_var(DICT_HAZEL, "DESC", TYPE_STR, my_strdup(desc));
		item = render_HZML_Text(body, FALSE);
		text_addstring(full, text_tostring(item));
		free_text(item);
		gotsome = TRUE;
	    }
	    if (tmp_str) { my_free(tmp_str); }
	}
    }

    fclose(fp);

    if (gotsome) {
	tmp_str = text_tostring(full);
	set_var(DICT_HAZEL, "CREDIT_TYPE_LIST", TYPE_STR, tmp_str);
	set_var(DICT_HAZEL, "CREDIT_LOOP_COUNT", TYPE_INT, old_loopcount);
	set_var(DICT_HAZEL, "CREDIT_LOOP_TOTAL", TYPE_INT, loopcount);
    } else {
	tmp_str = Hazel_HZML_output_error("No credit types found.");
	unset_var(DICT_HAZEL, "CREDIT_TYPE_LIST");
	set_var(DICT_HAZEL, "CREDIT_LOOP_COUNT", TYPE_INT, 0);
	set_var(DICT_HAZEL, "CREDIT_LOOP_TOTAL", TYPE_INT, 0);
    }

    if (t_codes)
	free_text(t_codes);
    if (words)
	free_text(words);
    if (full)
	free_text(full);

    return tmp_str;
}

char *render_HZML_Currency_Loop(Text *body)
{
     char *data, *val;
     Var  *tmp_var;
     Text *item, *full;

     maybe_get_currency_rules();

     full = new_text(NULL);

     for (tmp_var = DICT_CURRENCY->next; tmp_var != NULL; tmp_var = tmp_var->next) {
	  set_var(DICT_HAZEL, "WORD1", TYPE_STR, my_strdup(tmp_var->name));
	  data = var_as_string(tmp_var);
	  set_var(DICT_HAZEL, "WORD2", TYPE_STR, dupsprintf("%.2f", get_rule_float(data)));
	  set_var(DICT_HAZEL, "WORD3", TYPE_STR, dupsprintf(get_rule_note(data)));

	  item = render_HZML_Text(body, FALSE);
	  text_addstring(full, text_tostring(item));
	  free_text(item);
     }

     val = text_tostring(full);
     free_text(full);

     return val;
}

/*
 * The Directory Loop loops over a given directory and
 * creates a list of files that are in this directory 
 * excluding navigational directory names such as . and ..
 * %HZH_WORD1 displays the filename. 
 * %HZH_WORD2 displays the file type: DIR or FILE.
 *
 * Return some HZML to display.
 */
char *render_HZML_Directory_Loop(Text *body, Var *fields)
{
     char       *tmp = NULL, *tmp_str = NULL;
     Text       *lines, *item, *full;
     TextString *ts;
     bool_t      HZMLify = FALSE, HZMLfull = FALSE, freeable = FALSE;
     int        *choices = NULL, i = 1;
     int         loopcount = 0, old_loopcount = 0;
     int         c = 0, total_choices = 0;
     char      **strings;
     char	*src = NULL;
     char       *basedir = NULL;
     char 	*fn = NULL;

     src = get_var_as_string(fields, "SRC");
     basedir = get_var_as_string(fields, "BASEDIR");

     HZMLify = get_var_as_boolean(fields, "HZML");
     if (strisame(get_var_as_string(fields, "HZML"), "Full")) {
	  HZMLfull = TRUE;
	  HZMLify = FALSE;
     }

     /* basedir is set to the documents directory by default. */
     if (!*basedir) {
          basedir = get_var_as_string(DICT_CONFIG, "DOC_DIR");
     }

     if (*src) {
	  fn = dupsprintf("%s/%s", basedir, src);

	  if (!fn_safe(src) || !fn_safe(fn)) {
	       my_free(fn);
	       tmp = Hazel_HZML_output_error("don't include navigation directories . and ..");
               return tmp;
	  } else {
	       lines = fn_ls(fn);
	  }
     } else {
   	  fn = my_strdup(basedir);
	  lines = fn_ls(fn);
     }

     if (!lines) {
          tmp = Hazel_HZML_output_error("Cannot open directory.");
          return tmp;
     }

     if (HZMLfull) {
	  Text  *newlined, *tmplines;

	  newlined = new_text(NULL);
	  for (ts = lines->first; ts; ts = ts->next)
	       text_puts(newlined, dupsprintf("%s%s", ts->v, MY_EOL));

	  if (freeable)
	       free_text(lines);

	  tmplines = render_HZML_Text(newlined, FALSE);
	  free_text(newlined);

 	  lines = break_text(tmplines);
 	  free_text(tmplines);

	  freeable = TRUE;
     }

     total_choices = text_length(lines);

     if (fields) {
	  if (*(tmp_str = get_var_as_string(fields, "SIZE")))
	       choices = choose_choices(total_choices, -1, tmp_str);
	  else if (get_var_as_boolean(fields, "SCRAMBLE"))
	       choices = scrambled_choices(total_choices, total_choices);
	  else
	       choices = choose_all(total_choices);
     }

     full = new_text(NULL);

     old_loopcount = get_var_as_integer(DICT_HAZEL, "DIR_LOOP_COUNT", 0);
     set_var(DICT_HAZEL, "DIR_LOOP_COUNT", TYPE_INT, 0);

     if (choices) {
	  strings = my_malloc(sizeof(char *) * total_choices);
	  for (ts = lines->first, i = 0; ts; ts = ts->next, i++)
	       strings[i] = ts->v;

	  for (i = 0; (c = choices[i]); i++) {
	       set_var(DICT_HAZEL, "DIR_LOOP_COUNT", TYPE_INT, ++loopcount);

	       set_var(DICT_HAZEL, "WORD1", TYPE_STR, (HZMLify) ?
		    hzmlsub(strings[c-1]) : my_strdup(strings[c-1]));
	       set_var(DICT_HAZEL, "WORD2", TYPE_STR, 
		    (fn_dir(dupsprintf("%s/%s", fn, strings[c-1]))) ? 
		    "DIR" : "FILE");

	       item = render_HZML_Text(body, FALSE);
	       text_addstring(full, text_tostring(item));
	       free_text(item);
	  }

	  my_free(strings);
     }

     set_var(DICT_HAZEL, "DIR_LOOP_COUNT", TYPE_INT, old_loopcount);
     set_var(DICT_HAZEL, "DIR_LOOP_TOTAL", TYPE_INT, loopcount);

     if (choices)
	  free_choices(choices);

     tmp = text_tostring(full);
     free_text(full);
     my_free(fn);

     return tmp;
}

char *render_HZML_Dump_Loop(Text *body, Var *fields)
{
     char       *dump_key, *dump_val, *done = NULL, *tmp;
     Var        *root, *v;
     Text       *item, *rendered;

     root = parse_namespace_root_spec(get_var_as_string(fields, "ROOT"));
     if (!root)
	  return my_strdup("");

     dump_key = my_strdup(get_var_as_string(DICT_HAZEL, "DUMP_KEY"));
     dump_val = my_strdup(get_var_as_string(DICT_HAZEL, "DUMP_VAL"));

     rendered = new_text(NULL);

     for (v = root->next; v; v = v->next) {
	  set_var(DICT_HAZEL, "DUMP_KEY", TYPE_STR, my_strdup(var_name(v)));
	  set_var(DICT_HAZEL, "DUMP_VAL", TYPE_STR,
		  tmp = my_strdup(var_as_string(v)));

	  item = render_HZML_Text(body, FALSE);
	  text_addstring(rendered, text_tostring(item));
	  free_text(item);
     }

     done = text_tostring(rendered);
     free_text(rendered);

     set_var(DICT_HAZEL, "DUMP_KEY", TYPE_STR, dump_key);
     set_var(DICT_HAZEL, "DUMP_VAL", TYPE_STR, dump_val);

     return done;
}

/*
 * The file loop reads in a file (which must be located in your 
 * hazel-cat/loops directory unless base_dir is specified *H4 only)
 * and for each line in that file renders the body of the Hazel-Loop. 
 * Within the body, tokens %HZH_WORD1 through %HZH_WORDx may be used 
 * to access each semicolon-delimited word 1-x on each line.
 * 
 * Returns some HZML to display.
 */
char *render_HZML_File_Loop(Text *body, Var *fields)
{
     char       *tmp = NULL, *src = NULL, *tmp_str;
     char       *prefix = "WORD";
     char        namebuff[16];
     int         argc = 0, min_argc = 1, max_argc = 9999, highest_argc = 0;
     Text       *lines, *item, *full, *words;
     TextString *word, *ts;
     bool_t      HZMLify = FALSE, HZMLfull = FALSE, freeable = FALSE;
     int        *choices = NULL, i = 1;
     int         loopcount = 0, old_loopcount;
     int         c, total_choices;
     char      **strings;
     char       *basedir;

     src = get_var_as_string(fields, "SRC");
     basedir = get_var_as_string(fields, "BASEDIR");

     HZMLify = get_var_as_boolean(fields, "HZML");
     if (strisame(get_var_as_string(fields, "HZML"), "Full")) {
	  HZMLfull = TRUE;
	  HZMLify = FALSE;
     }

     if (*basedir) {
	  char  *fn = NULL;

	  fn = dupsprintf("%s/%s", basedir, src);

	  if (!fn_safe(src) || !fn_safe(fn)) {
	       tmp = Hazel_HZML_output_error("filename %s is unsafe", fn);
	       my_free(fn);

	       return tmp;
	  } else {
	       FILE  *fp = NULL;

	       if ((fp = fopen(fn, "r"))) {
		    lines = new_text(NULL);
		    fp_slurp_file(fp, lines, 0);
		    fclose(fp);

		    my_free(fn);
		    freeable = TRUE;
	       } else {
		    tmp = Hazel_HZML_output_error("failed to read %s", fn);
		    my_free(fn);

		    return tmp;
	       }
	  }
     } else {
	  lines = get_loop_text(src);
	  if (!lines) {
	       tmp = Hazel_HZML_output_error("failed to load loop source %s",
		     src);
	       return tmp;
	  }
     }

     if (HZMLfull) {
	  Text  *newlined = NULL, *tmplines = NULL;

	  newlined = new_text(NULL);
	  for (ts = lines->first; ts; ts = ts->next)
	       text_puts(newlined, dupsprintf("%s%s", ts->v, MY_EOL));

	  if (freeable)
	       free_text(lines);

	  tmplines = render_HZML_Text(newlined, FALSE);
	  free_text(newlined);

 	  lines = break_text(tmplines);
 	  free_text(tmplines);

	  freeable = TRUE;
     }

     total_choices = text_length(lines);

     if (fields) {
	  if (*(tmp_str = get_var_as_string(fields, "SIZE"))) {
	       choices = choose_choices(total_choices, -1, tmp_str);
/* 	       hzdebug("%s choices scrambled", tmp_str); */
	  } else if (get_var_as_boolean(fields, "SCRAMBLE")) {
	       choices = scrambled_choices(total_choices, total_choices);
/* 	       hzdebug("all choices scrambled"); */
	  } else {
	       choices = choose_all(total_choices);
	  }
     }

     namebuff[4] = argc = min_argc;
     namebuff[5] = 0;

     full = new_text(NULL);

     old_loopcount = get_var_as_integer(DICT_HAZEL, "FILE_LOOP_COUNT", 0);
     set_var(DICT_HAZEL, "FILE_LOOP_COUNT", TYPE_INT, 0);

     if (choices) {
	  strings = my_malloc(sizeof(char *) * total_choices);
	  for (ts = lines->first, i = 0; ts; ts = ts->next, i++)
	       strings[i] = ts->v;

	  for (i = 0; (c = choices[i]); i++) {
	       set_var(DICT_HAZEL, "FILE_LOOP_COUNT", TYPE_INT, ++loopcount);

	       set_var(DICT_HAZEL, "LINE", TYPE_STR, HZMLify ?
		       hzmlsub(strings[c-1]) : my_strdup(strings[c-1]));

	       words = to_words(strings[c-1], FILE_LOOP_DELIMITER);

	       for (word = words->first; word; word = word->next) {
		    sprintf(namebuff, "%s%d", prefix, argc);

		    set_var(DICT_HAZEL, namebuff, TYPE_STR,
			    HZMLify ? hzmlsub(word->v) : my_strdup(word->v));

		    if (argc == max_argc)
			 argc = min_argc;
		    else
			 argc++;

		    highest_argc = argc;
	       }

	       free_text(words);

	       item = render_HZML_Text(body, FALSE);
	       text_addstring(full, text_tostring(item));
	       free_text(item);

	       for (argc = min_argc; argc <= highest_argc; argc++) {
		    sprintf(namebuff, "%s%d", prefix, argc);
		    set_var(DICT_HAZEL, namebuff, TYPE_NULL);
	       }

	       argc = min_argc;
	  }

	  my_free(strings);
     }

     set_var(DICT_HAZEL, "FILE_LOOP_COUNT", TYPE_INT, old_loopcount);
     set_var(DICT_HAZEL, "FILE_LOOP_TOTAL", TYPE_INT, loopcount);

     if (choices)
	  free_choices(choices);

     tmp = text_tostring(full);
     free_text(full);

     return tmp;
}

char *render_HZML_Generic_Loop(Text *body, Var *fields)
{
     int         first = 1, last = 1, old_loopcount, loopcount = 0;
     Text       *full, *item;
     char       *tmp_str;

     first = get_var_as_integer(fields, "FIRST", 1);

     last = get_var_as_integer(fields, "LAST", first);
     if (last < first)
	  last = first;

     old_loopcount = get_var_as_integer(DICT_HAZEL, "LOOP_COUNT", 0);
     set_var(DICT_HAZEL, "LOOP_COUNT", TYPE_INT, 0);

     full = new_text(NULL);

     for (loopcount = first; loopcount <= last; loopcount++) {
	  set_var(DICT_HAZEL, "LOOP_COUNT", TYPE_INT, loopcount);

	  item = render_HZML_Text(body, FALSE);
	  text_addstring(full, text_tostring(item));
	  free_text(item);
     }

     set_var(DICT_HAZEL, "LOOP_COUNT", TYPE_INT, old_loopcount);
     set_var(DICT_HAZEL, "LOOP_TOTAL", TYPE_INT, loopcount);

     tmp_str = text_tostring(full);
     free_text(full);

     return tmp_str;
}

char *render_HZML_Note_Loop(Text *body, Var *fields)
{
     Var    *p;
     char   *val;
     Text   *item, *full;
     int     loopcount = 0, old_loopcount = 0;

     full = new_text(NULL);

     old_loopcount = get_var_as_integer(DICT_HAZEL, "NOTE_LOOP_COUNT", 0);
     set_var(DICT_HAZEL, "NOTE_LOOP_COUNT", TYPE_INT, 0);

     for (p = DICT_NOTES->next; p != NULL; p = p->next) {
	  set_var(DICT_HAZEL, "NOTE_LOOP_COUNT", TYPE_INT, ++loopcount);

	  set_var(DICT_HAZEL, "NOTE", TYPE_STR, my_strdup(var_as_string(p)));

	  item = render_HZML_Text(body, FALSE);
	  text_addstring(full, text_tostring(item));
	  free_text(item);
     }

     set_var(DICT_HAZEL, "NOTE_LOOP_COUNT", TYPE_INT, old_loopcount);
     set_var(DICT_HAZEL, "NOTE_LOOP_TOTAL", TYPE_INT, loopcount);

     val = text_tostring(full);

     free_text(full);

     return val;
}

char *render_HZML_Optioned_Loop(Text *body, char *base, char *foptions, char *fgroup)
{
     char       *base_skuid, *option_group, *tmp_str, *val;
     Var        *options, *products, *tmp_var;
     Text       *words;
     TextString *ts;

     /** BASE and GROUP should both be passed UPPERCASE.
	 OPTIONS takes precedence over GROUP for now, but is deprecated.
     */

     base_skuid = base;

     tmp_str = foptions;
     if (!*tmp_str)
	  tmp_str = fgroup;

     if (*tmp_str)
	  option_group = tmp_str;
     else
	  option_group = ALL_OPTIONS_FIELD;

     fill_options();

     if (!*base_skuid)
	  return Hazel_HZML_output_error("Invalid BASE or options GROUP.");

     products = new_var(NULL);
     words = to_words(option_group, ';');

/*     hzdebug("group=\"%s\";", option_group); */

     for (ts = words->first; ts != NULL; ts = ts->next) {
/* 	hzdebug("semigroup=\"%s\";", ts->v); */
	  options = get_var(DICT_OPTIONS, ts->v);
/* 	hzdebug("semigroupVar=\"%s\";", var_as_string(options)); */

	  if ((options != NULL) && (var_type(options) == TYPE_VAR)) {
	       options = var_as_var(options);
	       for (tmp_var = options->next; tmp_var != NULL; tmp_var = tmp_var->next) {
		    tmp_str = dupsprintf("%s%c%s", base_skuid, get_option_code_delimiter(), tmp_var->name);
		    set_var(products, tmp_str, TYPE_NUM, get_selected_quantity(tmp_str));
		    my_free(tmp_str);
	       }
	  }

     }

     fill_products(products);
     val = render_HZML_Product_Loop(body, products, NULL);

     nuke_var(products);
     free_text(words);

     return val;
}

/*
 * Loop over Option Groups
 *
 * Return Current OPTGROUP or an error message if something 
 * goes wrong as an html comment.
 */
char *render_HZML_Options_Group_Loop(Text *body, const char *groups)
{
     FILE          *fp = NULL;
     char          *grps = NULL;
     char           buffer[MY_MAX_STRING+1];
     char          *fn = NULL, *tmp_str = NULL, *r = NULL;
     Text          *words = NULL, *item = NULL, *full = NULL;
     TextString    *ts = NULL, *word = NULL;
     int            gotsome = 0;
     
     /* Make sure the options file has been loaded. */
     fill_options();

     fn = get_options_file_pathname();
     fp = fopen(fn, "r");
     
     my_free(fn);
     
     if (fp == NULL)
         return Hazel_HZML_output_error("error reading your options file");

     if (*groups)
          grps = UPPERCASE((char *)groups);
	 else
		  grps = ALL_OPTIONS_FIELD;

     words = to_words(grps, ';');
     full = new_text(NULL);

     while (my_fgets(buffer, MY_MAX_STRING, fp)) {
          if ((buffer[0] == '[') && (r = strrchr(buffer, ']')) && 
			   buffer[1] != '/') {
               tmp_str = UPPERCASE(strdupuntil(buffer+1, r));
	       if (*groups) {
	            for (word = words->first; word; word = word->next) {
	                if (strsame(strstrip(word->v, " "), tmp_str)) {
	                    set_var(DICT_HAZEL, "OPTGROUP", TYPE_STR, tmp_str);
	                    item = render_HZML_Text(body, FALSE);
	                    /*hzdebug("[%s]", text_tostring(item));*/
	                    text_addstring(full, text_tostring(item));
	                    free_text(item);
	                    gotsome = 1;
	                }
	            }
               } else {
	            set_var(DICT_HAZEL, "OPTGROUP", TYPE_STR, tmp_str);
	            item = render_HZML_Text(body, FALSE);
	            text_addstring(full, text_tostring(item));
	            free_text(item);
	            gotsome = 1;
               }
          }
     }

     fclose(fp);
     if (gotsome) {
	  set_var(DICT_HAZEL, "OPTGROUP", TYPE_NULL);

	  tmp_str = text_tostring(full);
     } else {
	  tmp_str = Hazel_HZML_output_error("No option groups found.");
     }

     if (words)
	  free_text(words);
     if (full)
	  free_text(full);

     return tmp_str;
}

char *render_HZML_Options_Loop(Text *body, const char *group, const char *codes)
{
     char       *option_group, *option_codes, *tmp_str;
     Var        *tmp_var, *options;
     Text       *words = NULL, *item = NULL, *full = NULL;
     TextString *ts;
     int         gotsome = 0;

     /* Make sure the options have been loaded. */
     fill_options();

     if (*codes) {
	  options = get_var(DICT_OPTIONS, ALL_OPTIONS_FIELD);

	  if ((options != NULL) && (var_type(options) == TYPE_VAR)) {
	       options = var_as_var(options);

	       option_codes = hzmlsub(UPPERCASE((char *)codes));
	       words = to_words(option_codes, ';');
	       full = new_text(NULL);

	       for (ts = words->first; ts != NULL; ts = ts->next) {
		    tmp_str = get_var_as_string(options, ts->v);
		    if (!*tmp_str)
			 continue;

		    set_var(DICT_HAZEL, "WORD1", TYPE_STR, my_strdup(ts->v));
		    set_var(DICT_HAZEL, "WORD2", TYPE_STR, my_strdup(get_rule_note(tmp_str)));

		    item = render_HZML_Text(body, FALSE);
		    text_addstring(full, text_tostring(item));
		    free_text(item);

		    gotsome = 1;
	       }

	       my_free(option_codes);
	  }
     } else {
	  if (*group)
	       option_group = UPPERCASE((char *)group);
	  else
	       option_group = ALL_OPTIONS_FIELD;

	  words = to_words(option_group, ';');
	  full = new_text(NULL);

	  for (ts = words->first; ts != NULL; ts = ts->next) {
	       options = get_var(DICT_OPTIONS, ts->v);

	       if ((options == NULL) || (var_type(options) != TYPE_VAR))
		    continue;

	       options = var_as_var(options);

	       for (tmp_var = options->next; tmp_var != NULL; tmp_var = tmp_var->next) {
		    set_var(DICT_HAZEL, "WORD1", TYPE_STR, my_strdup(tmp_var->name));
		    set_var(DICT_HAZEL, "WORD2", TYPE_STR, my_strdup(get_rule_note(var_as_string(tmp_var))));

		    item = render_HZML_Text(body, FALSE);
		    text_addstring(full, text_tostring(item));
		    free_text(item);
	       }

	       gotsome = 1;
	  }
     }

     if (gotsome) {
	  set_var(DICT_HAZEL, "WORD1", TYPE_NULL);
	  set_var(DICT_HAZEL, "WORD2", TYPE_NULL);

	  tmp_str = text_tostring(full);
     } else {
	  tmp_str = Hazel_HZML_output_error("No options from given groups.");
     }

     if (words)
	  free_text(words);
     if (full)
	  free_text(full);

     return tmp_str;
}

char *render_HZML_Options_Loop_Extended(Text *body, const char *group, const char *codes)
{
     char       *code=NULL, *option_group=NULL, *option_codes=NULL;
     char       *rhs=NULL, *tmp_str=NULL;
     Var        *tmp_var, *options;
     Text       *words = NULL, *item = NULL, *full = NULL;
     TextString *ts;
     int         gotsome = 0;

     /* Make sure the options file has been loaded. */
     fill_options();

     if (*codes) {
          options = get_var(DICT_OPTIONS, ALL_OPTIONS_FIELD);

          if ((options != NULL) && (var_type(options) == TYPE_VAR)) {
               options = var_as_var(options);

               option_codes = hzmlsub(UPPERCASE((char *)codes));
               words = to_words(option_codes, ';');
               full = new_text(NULL);

               for (ts = words->first; ts != NULL; ts = ts->next) {
                    code = my_strdup(ts->v);
                    rhs = get_var_as_string(options, code);
                    if (!*rhs)
                         continue;

                    set_var(DICT_HAZEL, "CODE", TYPE_STR, code);
                    parse_option_vals(rhs);
                    get_option_group(code);

                    item = render_HZML_Text(body, FALSE);
                    text_addstring(full, text_tostring(item));
                    free_text(item);

                    gotsome = 1;
               }
     
               my_free(option_codes);
          }
     } else {
          if (*group)
               option_group = UPPERCASE((char *)group);
          else
               option_group = ALL_OPTIONS_FIELD;

          words = to_words(option_group, ';');
          full = new_text(NULL);
          
          for (ts = words->first; ts != NULL; ts = ts->next) {
               options = get_var(DICT_OPTIONS, ts->v);
          
               if ((options == NULL) || (var_type(options) != TYPE_VAR))
                    continue;
          
               options = var_as_var(options);
          
               for (tmp_var = options->next; tmp_var != NULL; tmp_var = tmp_var->next) {
                    set_var(DICT_HAZEL, "CODE", TYPE_STR, my_strdup(tmp_var->name));
                    parse_option_vals(var_as_string(tmp_var));
                    item = render_HZML_Text(body, FALSE);
                    text_addstring(full, text_tostring(item));
                    free_text(item);
               }
               gotsome = 1;
          }
     }

     if (gotsome) {
          set_var(DICT_HAZEL, "OPTGROUP", TYPE_NULL);
          set_var(DICT_HAZEL, "CODE", TYPE_NULL);
          set_var(DICT_HAZEL, "PRICEMOD", TYPE_NULL);
          set_var(DICT_HAZEL, "WEIGHTMOD", TYPE_NULL);
          set_var(DICT_HAZEL, "DESC", TYPE_NULL);

          tmp_str = text_tostring(full);
     } else {
          tmp_str = Hazel_HZML_output_error("No options from given groups.");
     }

     if (words)
          free_text(words);
     if (full)
          free_text(full);

     return tmp_str;
}

/*
 * Loop over Payment Methods (credit_card, payflowpro). If the code variable
 * is set it will loop over codes separated by semi-colon, else it will
 * return an html list of all payment methods. 
 *
 * Return html list of payment methods or an error message if something 
 * goes wrong as an html comment.
 */
char *render_HZML_Payment_Method_Loop(Text *body, const char *codes)
{
    FILE          *fp = NULL;
    char          *fn = NULL, *tmp_str = NULL;
    char	      *code = NULL, *desc = NULL;
    char           buffer[MY_MAX_STRING+1];
    Text          *words = NULL, *t_codes = NULL, *item = NULL, *full = NULL;
    TextString    *ts = NULL, *word = NULL, *code_ts = NULL;
    bool_t         gotsome = FALSE;
    int            loopcount = 0, old_loopcount = 0;

    fn = get_payment_methods_file_pathname();
    fp = fopen(fn, "r");
    my_free(fn);

    if (fp == NULL)
	return Hazel_HZML_output_error("error reading your payment methods file");

    old_loopcount = get_var_as_integer(DICT_HAZEL, "PAY_LOOP_COUNT", 0);
    set_var(DICT_HAZEL, "PAY_LOOP_COUNT", TYPE_INT, 0);

    full = new_text(NULL);

    if (*codes) {
	t_codes = to_words(codes, ';');

	while (my_fgets(buffer, MY_MAX_STRING, fp)) {
	    char *r = NULL;
	    r = strchr(buffer, '#');
	    if (r) /* get string up to comment */
		tmp_str = trim_ws(strdupuntil(buffer, r));
	    else
		tmp_str = trim_ws(my_strdup(buffer));
	    if (tmp_str && strchr(tmp_str, ';')) { /* if line contains a semicolon */
		words = to_words(tmp_str, ';');
		if (!words || !isalpha(*words->first->v)) { continue; }
		word = words->first;
		code = word->v;
		word = word->next;
		desc = word->v;
		for (code_ts = t_codes->first; code_ts; code_ts = code_ts->next) {
		    if (strsame(code_ts->v, code)) { /* matching code */
			set_var(DICT_HAZEL, "PAY_LOOP_COUNT", TYPE_INT, ++loopcount);
			set_var(DICT_HAZEL, "CODE", TYPE_STR, my_strdup(code));
			set_var(DICT_HAZEL, "DESC", TYPE_STR, my_strdup(desc));
			item = render_HZML_Text(body, FALSE);
			text_addstring(full, text_tostring(item));
			free_text(item);
			gotsome = TRUE;
		    }
		}
	    }
	    if (tmp_str) { my_free(tmp_str); }
	}
    } else {
	while (my_fgets(buffer, MY_MAX_STRING, fp)) {
	    char *r = NULL;
	    r = strchr(buffer, '#');
	    if (r) /* get string up to comment */
		tmp_str = trim_ws(strdupuntil(buffer, r));
	    else
		tmp_str = trim_ws(my_strdup(buffer));
	    if (tmp_str && strchr(tmp_str, ';')) { /* if line contains a semicolon */
		words = to_words(tmp_str, ';');
		if (!words || !isalpha(*words->first->v)) { continue; }
		word = words->first;
		code = word->v;
		word = word->next;
		desc = word->v;
		set_var(DICT_HAZEL, "PAY_LOOP_COUNT", TYPE_INT, ++loopcount);
		set_var(DICT_HAZEL, "CODE", TYPE_STR, my_strdup(code));
		set_var(DICT_HAZEL, "DESC", TYPE_STR, my_strdup(desc));
		item = render_HZML_Text(body, FALSE);
		text_addstring(full, text_tostring(item));
		free_text(item);
		gotsome = TRUE;
	    }
	    if (tmp_str) { my_free(tmp_str); }
	}
    }

    fclose(fp);
    if (gotsome) {
	tmp_str = text_tostring(full);
	set_var(DICT_HAZEL, "PAYMENT_METHOD_LIST", TYPE_STR, tmp_str);
	set_var(DICT_HAZEL, "PAY_LOOP_COUNT", TYPE_INT, old_loopcount);
	set_var(DICT_HAZEL, "PAY_LOOP_TOTAL", TYPE_INT, loopcount);
    } else {
	tmp_str = Hazel_HZML_output_error("No payment methods found.");
	unset_var(DICT_HAZEL, "PAYMENT_METHOD_LIST");
	set_var(DICT_HAZEL, "PAY_LOOP_COUNT", TYPE_INT, 0);
	set_var(DICT_HAZEL, "PAY_LOOP_TOTAL", TYPE_INT, 0);
    }

    if (t_codes)
	free_text(t_codes);
    if (words)
	free_text(words);
    if (full)
	free_text(full);

    return tmp_str;
}

char *render_HZML_Product_Loop(Text *body, Var *plist, Var *fields)
{
     Var    *old_current = NULL, *p = NULL, *r = NULL;
     char   *val = NULL, *tmp_str = NULL;
     Text   *item = NULL, *full = NULL;
     int     loopcount = 0, old_loopcount = 0, i = 1;
     int     sloopcount = 0, old_sloopcount = 0;
     int     minloops = -1, maxloops = -1;
     int    *choices = NULL;
     int     c = 0, total_choices = 0;
     char  **strings;

     total_choices = var_length(plist);

     if (fields) {
	  char  *bodysrc = NULL;

	  if (*(tmp_str = get_var_as_string(fields, "SORT"))) {
	       int ascending = -1;

	       if (*tmp_str == '+') {
		    ascending = 1;
		    tmp_str++;
	       } else if (*tmp_str == '-') {
		    ascending = 0;
		    tmp_str++;
	       } else {
		    ascending = 1;
	       }

	       sort_products(plist, UPPERCASE(tmp_str), ascending);
	  }

	  if (*(tmp_str = get_var_as_string(fields, "SIZE"))) {
	       choices = choose_choices(total_choices, -1, tmp_str);
	  } else if (get_var_as_boolean(fields, "SCRAMBLE")
		   || get_var_as_boolean(fields, "SCRAMBLED")) {
	       choices = scrambled_choices(total_choices, total_choices);
	  } else if (get_var_as_boolean(fields, "REVERSED")) {
	       choices = reversed_choices(total_choices);
	  } else {
	       choices = choose_all(total_choices);
	  }

	  minloops = get_var_as_integer(fields, "MIN", -1);
	  maxloops = get_var_as_integer(fields, "MAX", -1);

	  if (*(bodysrc = get_var_as_string(fields, "BODY"))) {
	       if (fn_safe(bodysrc)) {
		    char *fn = NULL;

		    if (get_var_as_boolean(fields, "TEMPLATE"))
			 fn = get_template_pathname(bodysrc);
		    else
			 fn = get_servable_pathname(bodysrc);

/* 		    hzdebug("src = \"%s\"; fn = \"%s\";", bodysrc, fn); */

		    body = read_HZML_File(fn);
		    my_free(fn);
	       }
	  }
     }

     fill_products(plist);

     old_current   = current_product(NULL);
     old_loopcount = get_var_as_integer(DICT_HAZEL, "PRODUCT_LOOP_COUNT", 0);

     old_sloopcount = get_var_as_integer(DICT_HAZEL, "MATCHES_LOOP_COUNT", 0);
     sloopcount = old_sloopcount;

     set_var(DICT_HAZEL, "PRODUCT_LOOP_COUNT", TYPE_INT, 0);

     full = new_text(NULL);

     if (choices) {
	  strings = my_malloc(sizeof(char *) * total_choices);
	  for (i = 0, p = plist->next; p; p = p->next, i++)
	       strings[i] = var_name(p);

	  for (i = 0; (c = choices[i]); i++) {
	       if ((maxloops >= 0) && (loopcount >= maxloops))
		    break;

	       set_var(DICT_HAZEL, "PRODUCT_LOOP_COUNT", TYPE_INT,
		       ++loopcount);
	       set_var(DICT_HAZEL, "MATCHES_LOOP_COUNT", TYPE_INT,
		       sloopcount++);

	       r = get_product_root(strings[c-1]);
	       if (!r)
		    continue;

	       set_current_product(r);

	       item = render_HZML_Text(body, FALSE);
	       text_addstring(full, text_tostring(item));
	       free_text(item);
	  }

	  my_free(strings);
     }

     if ((maxloops >= 0) && (loopcount >= maxloops))
	  /* don't do any more, regardless of what MIN says */
	  ;
     else if (loopcount < minloops) {
	  /* We don't have any more products, so set it NULL. */
	  set_current_product(NULL);

	  /* Pick up where we left off, fulfilling our iteration quota. */
	  while (loopcount < minloops) {
	       set_var(DICT_HAZEL,"PRODUCT_LOOP_COUNT", TYPE_INT,
		       ++loopcount);

	       item = render_HZML_Text(body, FALSE);
	       text_addstring(full, text_tostring(item));
	       free_text(item);
	  }
     }

     if (choices)
	  free_choices(choices);

     set_var(DICT_HAZEL, "PRODUCT_LOOP_COUNT", TYPE_INT, old_loopcount);
     set_var(DICT_HAZEL, "PRODUCT_LOOP_TOTAL", TYPE_INT, loopcount);

     set_var(DICT_HAZEL, "MATCHES_LOOP_COUNT", TYPE_INT, old_sloopcount);

     current_product(old_current);

     val = text_tostring(full);
     free_text(full);

     return val;
}

char *render_HZML_Query_Loop(Text *body, Var *fields)
{
     Var          *matches;
     char         *val, *fspec;
     int           maxhits;
     bool_t        seq;
     SearchQuery  *query;

     fspec = UPPERCASE(get_var_as_string(fields, "SPEC"));
     maxhits = get_var_as_integer(fields, "MAXHITS", GROUP_LOOP_MAXHITS);
     seq = get_var_as_boolean(fields, "SEQUENTIAL");

     if (!(*fspec))
	  return Hazel_HZML_output_error("Missing SPEC field for QUERY loop.");
     else if (!verify_search_key(NULL))
	  return Hazel_HZML_output_error("QUERY loop requires a search key.");

#ifdef UNDEFINED
/** XXX: Need to publicize default_search_* functions. **/
/** XXX: Then need to free the fspec after finished.   **/
     fspec = get_spec_string(default_search_fields(), default_search_logic(), default_search_comp()); 
#endif

     matches = new_var(NULL);

     query = new_SearchQuery(fspec, maxhits,
          get_var_as_boolean(fields, "SpellCheck"), TRUE);
     if (query) {
	  doSearch(query, TRUE);
	  if (query->skuids) {
	       list_into_var(query->skuids, matches);
	  }
	  fill_products(matches);
	  free_SearchQuery(query);
     }

     val = render_HZML_Product_Loop(body, matches, fields);
     nuke_var(matches);

     return val;
}

/*
 * Loop over Shipping Methods (credit_card, payflowpro). If the code variable
 * is set it will loop over codes separated by semi-colon, else it will
 * return an html list of all shipping methods. 
 *
 * Return html list of shipping methods or an error message if something 
 * goes wrong as an html comment.
 */
char *render_HZML_Shipping_Method_Loop(Text *body, const char *codes)
{
    FILE          *fp = NULL;
    char          *fn = NULL, *tmp_str = NULL;
    char	      *code = NULL, *desc = NULL;
    char           buffer[MY_MAX_STRING+1];
    Text          *words = NULL, *t_codes = NULL, *item = NULL, *full = NULL;
    TextString    *ts = NULL, *word = NULL, *code_ts = NULL;
    bool_t         gotsome = FALSE;
    int            loopcount = 0, old_loopcount = 0;

    fn = get_shipping_methods_file_pathname();
    fp = fopen(fn, "r");
    my_free(fn);

    if (fp == NULL)
	return Hazel_HZML_output_error("error reading your shipping methods file");

    old_loopcount = get_var_as_integer(DICT_HAZEL, "SHIP_LOOP_COUNT", 0);
    set_var(DICT_HAZEL, "SHIP_LOOP_COUNT", TYPE_INT, 0);

    full = new_text(NULL);

    if (*codes) {
	t_codes = to_words(codes, ';');

	while (my_fgets(buffer, MY_MAX_STRING, fp)) {
	    char *r = NULL;
	    r = strchr(buffer, '#');
	    if (r) /* get string up to comment */
		tmp_str = trim_ws(strdupuntil(buffer, r));
	    else
		tmp_str = trim_ws(my_strdup(buffer));
	    if (tmp_str && strchr(tmp_str, ';')) { /* if line contains a semicolon */
		words = to_words(tmp_str, ';');
		if (!words || !isalpha(*words->first->v)) { continue; }
		word = words->first;
		code = word->v;
		word = word->next;
		desc = word->v;
		for (code_ts = t_codes->first; code_ts; code_ts = code_ts->next) {
		    if (strsame(code_ts->v, code)) { /* matching code */
			set_var(DICT_HAZEL, "SHIP_LOOP_COUNT", TYPE_INT, ++loopcount);
			set_var(DICT_HAZEL, "CODE", TYPE_STR, my_strdup(code));
			set_var(DICT_HAZEL, "DESC", TYPE_STR, my_strdup(desc));
			item = render_HZML_Text(body, FALSE);
			text_addstring(full, text_tostring(item));
			free_text(item);
			gotsome = TRUE;
		    }
		}
	    }
	    if (tmp_str) { my_free(tmp_str); }
	}
    } else {
	while (my_fgets(buffer, MY_MAX_STRING, fp)) {
	    char *r = NULL;
	    r = strchr(buffer, '#');
	    if (r) /* get string up to comment */
		tmp_str = trim_ws(strdupuntil(buffer, r));
	    else
		tmp_str = trim_ws(my_strdup(buffer));
	    if (tmp_str && strchr(tmp_str, ';')) { /* if line contains a semicolon */
		words = to_words(tmp_str, ';');
		if (!words || !isalpha(*words->first->v)) { continue; }
		word = words->first;
		code = word->v;
		word = word->next;
		desc = word->v;
		set_var(DICT_HAZEL, "SHIP_LOOP_COUNT", TYPE_INT, ++loopcount);
		set_var(DICT_HAZEL, "CODE", TYPE_STR, my_strdup(code));
		set_var(DICT_HAZEL, "DESC", TYPE_STR, my_strdup(desc));
		item = render_HZML_Text(body, FALSE);
		text_addstring(full, text_tostring(item));
		free_text(item);
		gotsome = TRUE;
	    }
	    if (tmp_str) { my_free(tmp_str); }
	}
    }

    fclose(fp);

    if (gotsome) {
	tmp_str = text_tostring(full);
	set_var(DICT_HAZEL, "SHIPPING_METHOD_LIST", TYPE_STR, tmp_str);
	set_var(DICT_HAZEL, "SHIP_LOOP_COUNT", TYPE_INT, old_loopcount);
	set_var(DICT_HAZEL, "SHIP_LOOP_TOTAL", TYPE_INT, loopcount);
    } else {
	tmp_str = Hazel_HZML_output_error("No shipping methods found.");
	unset_var(DICT_HAZEL, "SHIPPING_METHOD_LIST");
	set_var(DICT_HAZEL, "SHIP_LOOP_COUNT", TYPE_INT, 0);
	set_var(DICT_HAZEL, "SHIP_LOOP_TOTAL", TYPE_INT, 0);
    }

    if (t_codes)
	free_text(t_codes);
    if (words)
	free_text(words);
    if (full)
	free_text(full);

    return tmp_str;
}

/*
 * Loop over States (CA, NY). If the code variable is set it will loop over 
 * codes separated by semi-colon, else it will return an html list of all 
 * states. 
 *
 * Return html list of states or an error message if something 
 * goes wrong as an html comment.
 */
char *render_HZML_State_Loop(Text *body, const char *codes)
{
    FILE          *fp = NULL;
    char          *fn = NULL, *tmp_str = NULL;
    char	      *code = NULL, *desc = NULL;
    char           buffer[MY_MAX_STRING+1];
    Text          *words = NULL, *t_codes = NULL, *item = NULL, *full = NULL;
    TextString    *ts = NULL, *word = NULL, *code_ts = NULL;
    bool_t         gotsome = FALSE;
    int            loopcount = 0, old_loopcount = 0;

    fn = get_states_file_pathname();
    fp = fopen(fn, "r");
    my_free(fn);

    if (fp == NULL)
	return Hazel_HZML_output_error("error reading your states file");

    old_loopcount = get_var_as_integer(DICT_HAZEL, "STATE_LOOP_COUNT", 0);
    set_var(DICT_HAZEL, "STATE_LOOP_COUNT", TYPE_INT, 0);

    full = new_text(NULL);

    if (*codes) {
	t_codes = to_words(codes, ';');

	while (my_fgets(buffer, MY_MAX_STRING, fp)) {
	    char *r = NULL;

	    r = strchr(buffer, '#');
	    if (r) /* get string up to comment */
		tmp_str = trim_ws(strdupuntil(buffer, r));
	    else
		tmp_str = trim_ws(my_strdup(buffer));
	    if (tmp_str && strchr(tmp_str, ';')) { /* if line contains a semicolon */
		words = to_words(tmp_str, ';');
		if (!words || !isalpha(*words->first->v)) { continue; }
		word = words->first;
		code = word->v;
		word = word->next;
		desc = word->v;
		for (code_ts = t_codes->first; code_ts; code_ts = code_ts->next) {
		    if (strsame(code_ts->v, code)) { /* matching code */
			set_var(DICT_HAZEL, "STATE_LOOP_COUNT", TYPE_INT, ++loopcount);
			set_var(DICT_HAZEL, "CODE", TYPE_STR, my_strdup(code));
			set_var(DICT_HAZEL, "DESC", TYPE_STR, my_strdup(desc));
			item = render_HZML_Text(body, FALSE);
			text_addstring(full, text_tostring(item));
			free_text(item);
			gotsome = TRUE;
		    }
		}
	    }
	    if (tmp_str) { my_free(tmp_str); }
	}
    } else {
	while (my_fgets(buffer, MY_MAX_STRING, fp)) {
	    char *r = NULL;

	    r = strchr(buffer, '#');
	    if (r) /* get string up to comment */
		tmp_str = trim_ws(strdupuntil(buffer, r));
	    else
		tmp_str = trim_ws(my_strdup(buffer));
	    if (tmp_str && strchr(tmp_str, ';')) { /* if line contains a semicolon */
		words = to_words(tmp_str, ';');
		if (!words || !isalpha(*words->first->v)) { continue; }
		word = words->first;
		code = word->v;
		word = word->next;
		desc = word->v;
		set_var(DICT_HAZEL, "STATE_LOOP_COUNT", TYPE_INT, ++loopcount);
		set_var(DICT_HAZEL, "CODE", TYPE_STR, my_strdup(code));
		set_var(DICT_HAZEL, "DESC", TYPE_STR, my_strdup(desc));
		item = render_HZML_Text(body, FALSE);
		text_addstring(full, text_tostring(item));
		free_text(item);
		gotsome = TRUE;
	    }
	    if (tmp_str) { my_free(tmp_str); }
	}
    }

    fclose(fp);
    if (gotsome) {
	tmp_str = text_tostring(full);
	set_var(DICT_HAZEL, "STATE_LIST", TYPE_STR, tmp_str);
	set_var(DICT_HAZEL, "STATE_LOOP_COUNT", TYPE_INT, old_loopcount);
	set_var(DICT_HAZEL, "STATE_LOOP_TOTAL", TYPE_INT, loopcount);
    } else {
	tmp_str = Hazel_HZML_output_error("No states found.");
	unset_var(DICT_HAZEL, "STATE_LIST");
	set_var(DICT_HAZEL, "STATE_LOOP_COUNT", TYPE_INT, 0);
	set_var(DICT_HAZEL, "STATE_LOOP_TOTAL", TYPE_INT, 0);
    }

    if (t_codes)
	free_text(t_codes);
    if (words)
	free_text(words);
    if (full)
	free_text(full);

    return tmp_str;
}

char *render_HZML_Word_Loop(Text *body, Var *fields)
{
     char       *src, *tmp_str = NULL;
     Text       *words, *item, *full;
     TextString *ts;
     int        *choices = NULL, i;
     int         old_loopcount, loopcount = 0;
     int         c, total_choices;
     char      **strings;

     src = get_var_as_string(fields, "SRC");
     if (!*src)
	  src = get_var_as_string(fields, "VALUE");

     words = to_words(src, FILE_LOOP_DELIMITER);

     total_choices = text_length(words);

     if (fields) {
	  if (*(tmp_str = get_var_as_string(fields, "SIZE"))) {
	       choices = choose_choices(total_choices, -1, tmp_str);
/* 	       hzdebug("%s choices scrambled", tmp_str); */
	  }
	  else if (get_var_as_boolean(fields, "SCRAMBLE")) {
	       choices = scrambled_choices(total_choices, total_choices);
/* 	       hzdebug("all choices scrambled"); */
	  }
	  else {
	       choices = choose_all(total_choices);
	  }
     }

     old_loopcount = get_var_as_integer(DICT_HAZEL, "WORD_LOOP_COUNT", 0);
     set_var(DICT_HAZEL, "WORD_LOOP_COUNT", TYPE_INT, 0);

     full = new_text(NULL);

     if (choices) {

	  strings = my_malloc(sizeof(char *) * total_choices);
	  for (ts = words->first, i = 0; ts; ts = ts->next, i++)
	       strings[i] = ts->v;

	  for (i = 0; (c = choices[i]); i++) {
/* 	       hzdebug("choices[%d] = %d;", i, c); */

	       set_var(DICT_HAZEL, "WORD_LOOP_COUNT", TYPE_INT, ++loopcount);
	       set_var(DICT_HAZEL, "WORD", TYPE_STR, my_strdup(strings[c-1]));

	       item = render_HZML_Text(body, FALSE);
	       text_addstring(full, text_tostring(item));
	       free_text(item);
	  }

	  my_free(strings);
     }

     set_var(DICT_HAZEL, "WORD_LOOP_COUNT", TYPE_INT, old_loopcount);
     set_var(DICT_HAZEL, "WORD_LOOP_TOTAL", TYPE_INT, loopcount);

     tmp_str = text_tostring(full);

     if (choices != NULL)
	  free_choices(choices);

     free_text(full);
     free_text(words);

     set_var(DICT_HAZEL, "WORD", TYPE_NULL);

     return tmp_str;
}

/**************************************************************************/
/* Backwards-Compatible Loop-Rendering Functions ************************* */
/**************************************************************************/
char *do_HZML_ItemList(TagDef *tag)
{
     hzdeprec("deprecated: <HAZEL_ITEM_LIST>; use <HAZEL_LOOP TYPE=SELECTED> instead.");

     return render_HZML_Product_Loop(tag->body, DICT_SELECTED, NULL);
}


char *do_HZML_NoteList(TagDef *tag)
{
     hzdeprec("deprecated: <HAZEL_NOTE_LIST>; use <HAZEL_LOOP TYPE=NOTES> instead.");

     return render_HZML_Note_Loop(tag->body, NULL);
}

/**************************************************************************/
/* Tag Definitions ******************************************************* */
/**************************************************************************/
TagDef *new_TagDef(void)
{
     TagDef *td;

     td = my_malloc(sizeof(TagDef));

     td->prev = NULL;
     td->name = NULL;
     td->def = NULL;
     td->def_done = NULL;
     td->rest = NULL;
     td->depth = 0;
     td->quote_depth = 0;
     td->quote = 0;
     td->body = NULL;

     return td;
}


void reset_TagDef(TagDef * td)
{

     if (td->prev != NULL) {
	  my_free(td->prev);
	  td->prev = NULL;
     }
     if (td->name != NULL) {
	  my_free(td->name);
	  td->name = NULL;
     }
     if (td->def != NULL) {
	  free_stream(td->def);
	  td->def = NULL;
     }
     if (td->def_done != NULL) {
	  my_free(td->def_done);
	  td->def_done = NULL;
     }
     if (td->body != NULL) {
	  free_text(td->body);
	  td->body = NULL;
     }

     td->rest = NULL;
     td->depth = 0;
     td->quote_depth = 0;
}


void free_TagDef(TagDef * td)
{
     reset_TagDef(td);
     my_free(td);
}


/**************************************************************************/
/* Tag Manipulations ***************************************************** */
/**************************************************************************/
char *parse_tag(TagDef *tag, int *result)
{
     int    i;

     /** Returns NULL (result == 0) if nothing matched, the closing tag name if
	 the passed tag is an opener (result == -1), or the rendered block if
	 the tag has no closure or is self-contained (result == 1).
     */

     *result = 0;

     for (i = 0; *HZML_Tag_Names[i]; i++) {
	  *result = compare_HZML_Tags(HZML_Tag_Names[i], tag->name);
	  if (!*result)
	       continue;

	  if (*result > 0) {
	       return render_HZML_Tag(tag, i);
	  } else {
	       if (my_strend(tag->def_done, "/")) {
		    /** An element which normally contains a body has **/
		    /** explicitly omitted that body, so render now.  **/
		    *result = 1;
		    return render_HZML_Tag(tag, i);
	       } else {
		    return HZML_Tag_Names[i];
               }
	  }
     }

     return NULL;
}


int compare_HZML_Tags(const char *subject, char *name)
{
     char  *p;

     /** => +N if `name' is equal to tag closure `subject'.
	 => -N if `name' is the opener for tag closure `subject'
	 =>  0 if neither match
     */

     /* Replace any dashes in the tag name with underscores. */
     /* This is a simple character replace, so shouldn't wreak. */
     /* havoc, even though `name' is probably a volatile member */
     /* of an unknown structure. */
     chrsub(name, '-', '_');

     p = my_stristr(subject, name);
     if (p == NULL)
	  return 0;

     if (p == subject)
	  return 1;
     else if (p == subject+1)
	  return -1;

     return 0;
}


int get_tag_start(const char *line, TagStart * mark, bool_t suppress_on_hash)
{
     char *p, *tag_name, *tag_meat;

     // 2006-03-29 meb - Don't process lines that begin with hash mark 
     // 2006-06-04 meb - ...only if suppress_on_hash TRUE
     if ((suppress_on_hash) && (line[0] == '#')) return 0;

     if (mark->name != NULL) {
	  p = my_stristr(line, mark->name);
     } else if ((p = my_stristr(line, "HAZEL")) != NULL) {
          /* Replaced old p=NULL with this to grab possible OTHER */
          /* occurences of `HaZeL' in the line!  D'oh! */
	  if ((p[5] != '_') && (p[5] != '-'))     
	       return get_tag_start(p+1, mark, suppress_on_hash);
     }

     if ((p == NULL) || (p == line))
	  return 0;

     if (*(p - 1) == '/')
	  p--;

     tag_name = p;
     tag_meat = p + 6;		/* move to the meat of the matter */

     for (p--; (p != line) && isspace(*p); p--)
	  ;

     if (*p != HZML_Tag_Open)
	  return get_tag_start(tag_meat, mark, suppress_on_hash);

     mark->start = p;
     mark->name = tag_name;

     return 1;
}


int get_tag_def(const char *line, TagDef *tag, bool_t suppress_on_hash)
{
     char      *p, *tag_start;

     /** Find a tag definition in the given line.
	 =>  0 if no tag was found.
	 => -1 and fill the given tag structure if so.
	 => +N if more of the tag remains to be read.
     */

     /* "No depth" means this is a fresh tag definition, so try to find  */
     /* the beginning of an HZML tag. */
     if (!tag->depth) {
	  TagStart   mark;

	  /* Initialize a new tag structure. */
	  mark.name = NULL;
	  mark.start = NULL;

	  /* Pass it to get_tag_start to find a new tag.  if suppress_on_hash and line beg. w/ hash, return 0 (meb) */
	  if (get_tag_start(line, &mark, suppress_on_hash) == 0)
	       return 0;

	  /* Find the pointer to the end of the tag's name. */
	  p = get_tagname_end(mark.name);
	  if (p == NULL)
	       return 0;

	  /* Free any existing tag name, then write the new one. */
	  if (tag->name != NULL)
	       my_free(tag->name);
	  tag->name = strdupuntil(mark.name, p);

	  /* Free any existing previous text, then write the new value. */
	  if (tag->prev != NULL)
	       my_free(tag->prev);

	  if (mark.start == line)
	       tag->prev = NULL;
	  else
	       tag->prev = strdupuntil(line, mark.start);

	  /* Make room for the tag definition (its attributes). */
	  tag->def = new_stream(80);

	  /* Get ready for the first pass over the tag definition below. */
	  tag->depth = 1;
	  tag_start = mark.name;
     } else {
          /* We're being passed a tag definition in progress which reached the */
          /* end of a line before closure. */
	  tag_start = (char *)line;
     }

     /* At this point we have the start of a tag (either from this line */
     /* or the continuation of a previous), so find the end of it, tweaking */
     /* the depth around quotes as necessary. */
     for (p = tag_start; (*p) && tag->depth; p++) {
	  if (tag->quote_depth) {
	       if (*p == tag->quote)
		    tag->quote_depth--;
	  } else if ((*p == '\'') || (*p == '"')) {
	       tag->quote = *p;
	       tag->quote_depth = 1;
	  } else if (*p == HZML_Tag_Close) {
	       tag->depth--;
	  } else if (*p == HZML_Tag_Open) {
	       tag->depth++;
	  }

	  if (tag->depth)
	       stream_add_char(tag->def, *p);
     }

     /* Inside an unmatched HZML Tag border character mismatch, so return */
     /* depth level as a signal to process the next line. */
     if (tag->depth)
	  return tag->depth;

     /* Inside a unmatched quote character, so return */
     /* depth level as a signal to process the next line. */
     if (tag->quote_depth)
	  return tag->quote_depth;

     /* At this point `p' is one character past the end of the completed */
     /* tag definition. */

     /* Don't store excess line text if it's only a newline. */
#ifdef DREW_STAMPS_BLANKS
     tag->rest = p;
#else
     tag->rest = is_blankline(p) ? NULL : p;
#endif

     /* Free any lingering record of finished tag text. (It probably should */
     /* not be "lingering" in this structure, but we'll let that slide.) */
     if (tag->def_done != NULL)
	  my_free(tag->def_done);

     /* Set def_done to the emptied stream we've been saving as the working */
     /* tag definition text.  Set that now-empty `def' member to NULL. */
     tag->def_done = empty_stream(tag->def);
     tag->def = NULL;

     /* We've found a fully defined HZML tag.  Return final success! */
     return -1;
}


char *get_tagname_end(char *s)
{
     register char c;

     for (; (c = *s); s++)
	  if ((c == HZML_Tag_Close) || isspace(c))
	       return s;

     return NULL;
}

/**************************************************************************/
/* HZML Manipulation ***************************************************** */
/**************************************************************************/

Text *render_HZML_Text(Text *raw, bool_t suppress_on_hash)
{
     TextString        *ws;
     char              *line;
     struct HZML_State  state;
     int                result;
     static int         r_loops = 0;

     /* Return an empty text structure if nothing was passed. */
     if (!raw)
	  return new_text(NULL);

     /* Keep track of recursive Text rendering. */
     if (++r_loops > MAX_HZML_DEPTH) {
	  /* Decrement the recursive loop count so we can show a pretty */
	  /* error template. */
	  r_loops -= 5;
	  cgidie("Hazel has rendered recursive HZML body #%d, and can safely \
handle no more. The merchant should examine their HZML, paying particular \
attention to any Hazel-Slurps which may be slurping themselves.", MAX_HZML_DEPTH);
     }

     /* Running accumulation of the rendered HZML text. */
     /* Tag definition structure to hold data for each tag encountered. */
     state.mode     = NULL;
     state.depth    = 0;
     state.tag      = new_TagDef();
     state.tag_def  = NULL;
     state.tag_body = NULL;
     state.rendered = new_text(NULL);

     /* Loop over the text structure. */
     for (ws = raw->first, line = ""; 1; ) {
	  /* Find text to process. We'll either use the value of `line', */
	  /* the next string in the Text structure, or break out of the */
	  /* loop if there is no more text to process. */
	  if (*line) {
	       ;
	  } else if (ws == NULL) {
	       break;
	  } else {
	       line = ws->v;
	       ws = ws->next;
	  }

	  /* Send the line down for processing. */
	  result = process_HZML_Line(line, &state, suppress_on_hash);

	  /* Reset line to a default empty string, as it'll be re-written */
	  /* in all cases below, anyway. */
	  line = "";

	  /* Either (0) no tag was found , or (+N) a tag was found which */
	  /* spans multiple lines and more data is required to finish it. */
	  if (result >= 0)
	       continue;

	  /* In this case (-N) a tag was found and dealt with, so we either */
	  /* just finished a self-enclosed tag, or a closing tag. */

#ifdef DREW_STAMPS_BLANKS
	  /* If we aren't inside another tag, reset the tag structure, */
	  /* after saving any `rest' of the line for further processing. */

	  /* We save the rest regardless of whether or not it contained */
	  /* non-newline characters, so newlines aren't stripped from */
	  /* lines containing only a self-contained tag. */

	  /* Unfortunately, this does leave an extra blank after a closing */
	  /* tag.  HRM. */
	  if (state.mode == NULL) {
	       if (state.tag->rest)
		    line = state.tag->rest;
	       reset_TagDef(state.tag);
	  } else if (state.tag->rest && !is_blankline(state.tag->rest)) {
	       /* If there is text following the found tag which consists of */
	       /* something other than newlines, set line to it so that it may */
	       /* be parsed for new tags, closure, etc.  Why?  We don't want an */
	       /* extra newline within a loop. */
	       line = state.tag->rest;
	  }
#else
	  /* If there is text following the found tag, set line to it so */
	  /* that it may be parsed for new tags, closure, etc. */
	  if (state.tag->rest)
	       line = state.tag->rest;

	  /* If we have no container, reset the tag structure. */
	  if (state.mode == NULL)
	       reset_TagDef(state.tag);
#endif
     }

     free_TagDef(state.tag);

     r_loops--;
     return state.rendered;
}

char *render_HZML_String(char *raw)
{
     char              *line, *rendered;
     struct HZML_State  state;
     int                result;

     if (!raw || !*raw)
          return my_strdup("");
         
     /* Running accumulation of the rendered HZML text. */
     /* Tag definition structure to hold data for each tag encountered. */
     state.mode     = NULL;
     state.depth    = 0;
     state.tag      = new_TagDef();
     state.tag_def  = NULL;
     state.tag_body = NULL;
     state.rendered = new_text(NULL);

     /* A condensed version of render_HZML_Text main loop, modified to */
     /* use only the single `raw' string as its seed. */
     for (line = raw; *line; ) {
          result = process_HZML_Line(line, &state, FALSE);
          line = "";

          if (result >= 0)
               continue;
          else if (!state.mode) {
               if (state.tag->rest)
                    line = state.tag->rest;
               reset_TagDef(state.tag);
          }
          else if (state.tag->rest && !is_blankline(state.tag->rest))
               line = state.tag->rest;
     }

     free_TagDef(state.tag);
     rendered = text_tostring(state.rendered);
     free_text(state.rendered);

     return rendered;
}

int process_HZML_Line(const char *line, struct HZML_State *state, bool_t suppress_on_hash)
{
     int    result;
     char  *parsed;

     /* Search for an HZML tag definition on the line. */
     result = get_tag_def(line, state->tag, suppress_on_hash);

     /* No new tag?  Add the line to either the working body of a container */
     /* tag, or to the top-level document body. */
     if (result == 0) {
	  if (state->mode != NULL)
	       text_addstring(state->tag_body, my_strdup(line));
	  else
	       text_addstring(state->rendered, render_HZML_Line(line));

	  return 0;
     }

     /* More of the tag remains to be read, signal OK for next line. */
     if (result > 0)
	  return result;

     /* At this point we have found a complete HZML tag definition. */

     /* Add any preceding text to either the body of a container tag, or to */
     /* the top-level document body.  This previous text is not saved to the */
     /* state machine, since we're dealing with it right here. */
     if (state->tag->prev == NULL)
	  ; /* no previous text */
     else if (state->mode != NULL)
	  text_addstring(state->tag_body, my_strdup(state->tag->prev));
     else
	  text_addstring(state->rendered, render_HZML_Line(state->tag->prev));

     /* We're not in a container tag, so either parse the found tag or */
     /* set it up as the current container. */
     if (state->mode == NULL) {
	  parsed = parse_tag(state->tag, &result);

	  if (result < 0)
	       open_HZML_Tag(state, parsed);
	  else if (result > 0)
	       text_addstring(state->rendered, parsed);
	  else
	       text_addstring(state->rendered, unknown_HZML_Tag(state));
     }
     /* Found closure for the current container. */
     else if ((result = compare_HZML_Tags(state->mode, state->tag->name)) > 0) {
	  state->depth--;

	  if (state->depth)
	       text_addstring(state->tag_body, rebuilt_HZML_Tag(state));
	  else
	       close_HZML_Tag(state);
     }
     /* Found a recursive instance of the containing tag. */
     else if (result < 0) {
	  text_addstring(state->tag_body, rebuilt_HZML_Tag(state));
	  state->depth++;
     }
     /* Found some other tag; leave rendering to the container. */
     else {
	  text_addstring(state->tag_body, rebuilt_HZML_Tag(state));
     }

     return -1;
}

char *unknown_HZML_Tag(struct HZML_State *state)
{
     return Hazel_HZML_output_error("Unrecognized Hazel Tag \"%s\"", state->tag->name);
}

char *rebuilt_HZML_Tag(struct HZML_State *state)
{
     return dupsprintf("%c%s%c", HZML_Tag_Open, state->tag->def_done, HZML_Tag_Close);
}

void open_HZML_Tag(struct HZML_State *state, char *endtag)
{
     /* Record the closing tag and reset the contained depth.  We'll */
     /* save text for this tag until a matching 'mode' closure is reached. */
     state->mode  = endtag;
     state->depth = 1;

     /* Create a new text structure to hold the tag body accumulated up */
     /* until this tag's closure. */
     state->tag_body = new_text(NULL);

     /* Transfer the current finished tag definition to the state machine, */
     /* then reset the tag definition for filling by contained tags. */
     if (state->tag->def_done != NULL) {
	  state->tag_def = state->tag->def_done;
	  state->tag->def_done = NULL;
     }
}

void close_HZML_Tag(struct HZML_State *state)
{
     int   result;
     char *parsed;

     /* If we've recorded the tag definition from this top-level tag, */
     /* write it to the tag structure, after freeing an extant value. */
     if (state->tag_def != NULL) {
	  if (state->tag->def_done != NULL) {
	       my_free(state->tag->def_done);
	       state->tag->def_done = NULL;
	  }

	  state->tag->def_done = state->tag_def;
	  state->tag_def = NULL;
     }

     /* If there is a tag body, write it to the tag structure. */
     if (state->tag_body != NULL) {
	  state->tag->body = state->tag_body;
	  state->tag_body = NULL;
     }

     /* Parse the tag and add it to the rendered document in progress. */
     parsed = parse_tag(state->tag, &result);
     text_addstring(state->rendered, parsed);

     /* Reset the mode and depth so we can search for another tag. */
     state->mode = NULL;
     state->depth = 0;
}

char *render_HZML_Line(const char *line)
{
     char *one, *two;

     one = render_HZML_Context(line);
     if (!one)
	  one = my_strdup(line);

     two = render_HZML_Tokens(one, FALSE);
     if (!two)
	  two = one;
     else
	  my_free(one);

     one = render_HZML_Specials(two);
     if (!one)
	  one = two;
     else
	  my_free(two);

     return one;
}

char *render_HZML_Context(const char *line)
{
     char *tmp, *dup, *base = NULL, *r;
     static bool_t checked_context = FALSE;
     static bool_t do_fphzu = FALSE, do_fppct = FALSE;
     static bool_t do_hzcmt = TRUE, do_base = TRUE, do_basehard = FALSE;
     static bool_t do_basehigh = FALSE;
     static char *base_replace;
     static Var *subs = NULL;

     if (!checked_context) {
	  Var *tmp_var;

	  checked_context = TRUE;

	  /* By default, insert a BASE tag if there is a DOC_BASE URL. */
	  base = get_var_as_string(DICT_URL, "DOC_BASE");
	  if (*base)
	       do_base = TRUE;

	  tmp_var = get_var(DICT_CONFIG, "CONTEXT_SUBS");
	  if (tmp_var) {
	       char *tmp_str;

	       tmp_str = var_as_string(tmp_var);

	       do_fphzu = strstr(tmp_str, "FP_HZU") ? TRUE : do_fphzu;
	       do_fppct = strstr(tmp_str, "FP_PCT") ? TRUE : do_fppct;
	       do_hzcmt = strstr(tmp_str, "HZ_CMT") ? TRUE : do_hzcmt;

	       if (*base) {
		    if (strstr(tmp_str, "HARD_BASE"))
			 do_basehard = TRUE;
		    else if (strstr(tmp_str, "BASE"))
			 do_base = TRUE;
	       }
	  }

	  tmp_var = get_var(DICT_CONFIG, "DISABLED_CONTEXT_SUBS");
	  if (tmp_var) {
	       char *tmp_str;

	       tmp_str = var_as_string(tmp_var);

	       do_fphzu = strstr(tmp_str, "FP_HZU") ? FALSE : do_fphzu;
	       do_fppct = strstr(tmp_str, "FP_PCT") ? FALSE : do_fppct;
	       do_hzcmt = strstr(tmp_str, "HZ_CMT") ? FALSE : do_hzcmt;

	       if (do_basehard && strword(tmp_str, "HARD_BASE"))
		    do_basehard = FALSE;

	       if (do_base && strword(tmp_str, "BASE"))
		    do_base = FALSE;
	  }

	  /* Now poll the new-style "proper" SUBST_* config fields for */
	  /* final say in the matter, overriding all above. */

	  if ((tmp_var = get_var(DICT_CONFIG, "SUBST_HZ_CMT")) != NULL)
	       do_hzcmt = var_as_boolean(tmp_var);

	  if ((tmp_var = get_var(DICT_CONFIG, "SUBST_FP_PCT")) != NULL)
	       do_fppct = var_as_boolean(tmp_var);

	  if ((tmp_var = get_var(DICT_CONFIG, "SUBST_FP_HZU")) != NULL)
	       do_fphzu = var_as_boolean(tmp_var);

	  if (*base) {
	       /* The precedence here is a bit confusing.  If either of */
	       /* these two fields exists, the BASE check is an all or */
	       /* nothing deal. Thus, you probably want to use one or */
	       /* the other, but not both. */

	       /* Do BASE before HARD_BASE. */
	       if ((tmp_var = get_var(DICT_CONFIG, "SUBST_BASE")) != NULL)
		    do_base = var_as_boolean(tmp_var);

	       /* Allow HARD_BASE to override BASE. */
	       if ((tmp_var = get_var(DICT_CONFIG, "SUBST_HARD_BASE")) != NULL)
		    do_basehard = var_as_boolean(tmp_var);

	       /* Insert after opening head instead of before closing. */
	       if ((tmp_var = get_var(DICT_CONFIG, "SUBST_HIGH_BASE")) != NULL)
		    do_basehigh = var_as_boolean(tmp_var);
	  }
	  /* On with the show... */

	  if (do_base || do_basehard) {
	       if (do_basehigh)
		    base_replace = dupsprintf("<head><base href=%s>", base);
	       else
		    base_replace = dupsprintf("<base href=%s></head>", base);
	  }

	  subs = load_subst_rules();
/* 	  hzdebug("got subst rules? %s", subs ? "yes" : "no"); */
     }

     if (!(do_fphzu || do_base || do_basehard || do_hzcmt))
	  return NULL;

     dup = my_strdup(line);

     if (do_fphzu) {
	  tmp = strsub(dup, "HTTP://HZU.", "%HZU_");
	  my_free(dup);
	  dup = tmp;
     }
     if (do_fppct) {
	  tmp = strsub(dup, "%25HZ", "%HZ");
	  my_free(dup);
	  dup = tmp;
     }
     if (subs != NULL) {
	  Var *tmp_var;
	  char *sr_replace;

	  for (tmp_var = subs->next; tmp_var != NULL; tmp_var = tmp_var->next) {
/*       hzerror(">>> checking for \"%s\" in \"%s\" ...", tmp_var->name, dup); */
	       if (my_stristr(dup, tmp_var->name)) {
		    sr_replace = hzmlsub(var_as_string(tmp_var));
		    tmp = strisub(dup, tmp_var->name, sr_replace);
		    my_free(dup);
		    dup = tmp;
		    my_free(sr_replace);
	       }
	  }

     }
     if (do_hzcmt) {
	  tmp = strsub(dup, "<!--HZML", "");
	  my_free(dup);
	  dup = tmp;

	  tmp = strsub(dup, "HZML-->", "");
	  my_free(dup);
	  dup = tmp;
     }
     if ((do_base || do_basehard) && (r = my_stristr(dup, "<BASE"))) {
	  /* We found a line proclaiming a BASE href. The "soft" BASE */
	  /* requirement is satisfied. */
	  do_base = FALSE;

	  /* If HARD_BASE, we'll insert Hazel's own idea of a BASE href */
	  /* unless %HZU_DOC_BASE is already being used. */
	  if (do_basehard && (my_stristr(r, "%HZU_DOC_BASE")))
	       do_basehard = FALSE;
     }

     if (do_base || do_basehard) {
	  if (do_basehigh && my_stristr(dup, "<HEAD>")) {
	       tmp = strisub(dup, "<HEAD>", base_replace);
	       my_free(dup);
	       dup = tmp;

	       do_base = do_basehard = FALSE;
	  }
	  else if (my_stristr(dup, "</HEAD>")) {
	       tmp = strisub(dup, "</HEAD>", base_replace);
	       my_free(dup);
	       dup = tmp;

	       do_base = do_basehard = FALSE;
	  }
     }
     return dup;
}

Var *load_subst_rules(void)
{
     FILE *fp;
     char *fn, buffer[MY_MAX_STRING + 1];
     ColonBlow f;
     Var *rules = NULL;

     fn = get_rules_pathname("subst.rules");
     fp = fopen(fn, "r");
     my_free(fn);

     if (!fp)
	  return NULL;

     rules = new_var("[Substitution Rules]");

     while (my_fgets(buffer, MY_MAX_STRING, fp)) {
	  if (explode_colon(":", '#', buffer, &f))
	       continue;

	  set_var(rules, UPPERCASE(f.key), TYPE_STR, my_strdup(f.val));
     }

     fclose(fp);

     if (!rules->next) {
	  /** If no actual subs, ABORT and save time. **/
	  nuke_var(rules);
	  rules = NULL;
     }

     return rules;
}



char *render_HZML_Specials(const char *line)
{
     char *b, *initial, *skustart, *e, *skuid, *rest, *new;
     char *tmp = NULL;
     bool_t gotquote = FALSE;

     /* this is really bad, ugly, hack code; fix it */

     if ((b = my_stristr(line, "HAZEL_PRODUCT=")) == NULL)
	  return NULL;

     initial = strdupuntil(line, b);

     skustart = b + 14;
     if (*skustart == '\"') {
	  skustart++;
	  gotquote = TRUE;
     }
     for (e = skustart; (*e) && (*e != '>') && (!gotquote || (*e != '\"')) && !isspace(*e); e++);

     if (*e) {
	  skuid = UPPERCASE(strdupuntil(skustart, e));

	  if (gotquote && (*e == '\"'))
	       rest = my_strdup(e + 1);
	  else
	       rest = my_strdup(e);

	  /* THANK YOU SIR MAY I HAVE ANOTHER */

	  new = render_HZML_Specials(rest);
	  if (new != NULL) {
	       my_free(rest);

	       rest = new;
	  }
     } else {
	  skuid = UPPERCASE(my_strdup(skustart));
	  rest = my_strdup("");
     }

     tmp = dupsprintf("%sNAME=\"PRODUCT_%s\" VALUE=\"%s\"%s", initial, skuid, get_HZML_DBREF_Info(skuid, "QUANTITY"), rest);

     my_free(initial);
     my_free(skuid);
     my_free(rest);

     return tmp;
}

/**************************************************************************/
/* HZML Token Routines *************************************************** */
/**************************************************************************/

char *render_HZML_Tokens(const char *line, bool_t anything_goes)
{
     char *b = NULL, *initial = NULL, *e = NULL;
     char *token = NULL, *rest = NULL, *tmp = NULL, *new = NULL;
     bool_t was_braced = FALSE;
     static int should_quote_complex = -1, should_roll_complex = -1;
     char overridechar = 0, underridechar = 0;
     int quoteit;

     /* render_HZML_Tokens(string, anything_goes) */
     /*   Render any HZML tokens interspersed within the given string.  */
     /*   If `anything goes', token names may consist of any characters */
     /*   except the percentage and the pipe. */

     /* This be where the complex tokens with curly braces be parsed. */

     /* You are about to attempt to understand code pasta the likes of which */
     /* you have never seen.  Beware! */

     /* WARNING: `line' isn't really constant.  We mutate it, and try to */
     /* put it back together as it was passed. */

     if (should_quote_complex < 0) {
	  should_quote_complex =
	       get_var_as_boolean(DICT_CONFIG, "RAW_COMPLEX_TOKENS") ? 0 : 1;
     }
     quoteit = should_quote_complex;

     if (should_roll_complex < 0) {
	  should_roll_complex =
	       get_var_as_boolean(DICT_CONFIG, "ROLL_COMPLEX_TOKENS")?1:0;
     }

     if ((b = my_stristr(line, "%HZ")) == NULL)
	  return NULL;

     initial = strdupuntil(line, b);

     if (!b[3]) {
	  /*     hzerror("token ended at %%HZ"); */
	  e = b + 3;		/* definitely not a token */
     } else if (b[3] == '{') {
	  int   r = 1;
	  char *block_start, *block;

	  if (b[4] == '\'') {
	       overridechar = '\'';
	       block_start = b + 5;
	       quoteit = 0;
	  } else if (b[4] == '"') {
	       overridechar = '"';
	       block_start = b + 5;
	       quoteit = 1;
	  } else {
	       overridechar = 0;
	       block_start = b + 4;
	  }

	  for (e = block_start; (*e); e++) {
	       if (*e == '}')
		    r--;
	       else if (*e == '{')
		    r++;

	       if (r == 0)
		    break;
	  }

	  if ((e != block_start) &&  (*(e-1) == overridechar))
	       underridechar = overridechar;
	  else
	       underridechar = 0;

	  if (*e) {
	       char *tmp_token = NULL;

	       /* Pull out the braces.  b[3] is the beginning, e[0] the end. */
	       b[3] = 0;
	       if (overridechar)
		    b[4] = 0;
	       e[0] = 0;
	       if (underridechar)
		    *(e-1) = 0;

	       block = render_HZML_Tokens(block_start, TRUE);
	       if (block != NULL) {
		    tmp_token = dupsprintf("%s%s", b, block);
		    my_free(block);
	       } else {
		    tmp_token = dupsprintf("%s%s", b, block_start);
	       }

	       token = strsub(tmp_token, " ", "");
	       my_free(tmp_token);

	       /* Re-insert the braces. */
	       b[3] = '{';
	       if (overridechar)
		    b[4] = overridechar;
	       e[0] = '}';
	       if (underridechar)
		    *(e-1) = underridechar;

	       /* Skip over the block we've just processed. */
	       e++;

	       was_braced = TRUE;
	  } else {
	       e = NULL;
	  }

     } else if (strchr(HZ_CHARACTERS, b[3]) == NULL) {
	  /* hzerror("token '%c' is not within HZ_CHARACTER string %s", b[3], HZ_CHARACTERS); */
	  e = b + 3;		/* an invalid token */
     } else if (b[4] != '_') {
	  /* hzerror("fourth index character of token '%c' is not an underscore", b[4]); */
	  e = b + 4;		/* also an invalid token */
     }
     /*  hzerror("b[3] = '%c'; b[4] = '%c'; b[5] = '%c'; HZ_CHARACTERS = \"%s\";", b[3], b[4], b[5], HZ_CHARACTERS); */

     if (!e) {
	  char *start = NULL;

	  start = b+3;
	  for (e = start; (*e); e++) {
	       if (*e == '%') {
		    if (*(e - 1) != '|')
			 break;
	       } else if (anything_goes) {
		    continue; 
	       } else if ((*e != '|') && !my_istoken(*e)) {
		    break;
           }
	  }

     }

     if (*e) {
	  if (token == NULL)
	       token = strdupuntil(b, e);

	  rest = my_strdup(e);

	  /* THANK YOU SIR MAY I HAVE ANOTHER */
	  /*    hzerror("e = \"%s\"; rest = \"%s\";", e, rest); */

	  new = render_HZML_Tokens(rest, FALSE);
	  if (new) {
	       my_free(rest);

	       rest = new;
	  }
     } else {
	  if (!token)
	       token = my_strdup(b);

	  rest = my_strdup("");
     }

     /* If anything "went", then trim trailing whitespace before sending */
     /* off for HZML parsing. */
     if (anything_goes)
	  trimr_ws(token);

     /* Parse the HZML token. */
     new = parse_HZML_Token_Expression(token);

     if (was_braced) {
	  if (quoteit) {
	       char *valquoted = NULL;

	       valquoted = html_special_chars_encode(new);
	       valquoted = replace_whitespace_with_space(new);
	       my_free(new);
	       new = valquoted;
	  } else if (should_roll_complex) {
	       chrsub(new, '\n', ' ');
	       chrsub(new, '\r', ' ');
	  }
     }

     /* Build the new string. If the beginning of the rest is a plus */
     /* character (+), skip over it. I don't know why. */
     tmp = dupsprintf("%s%s%s", initial, new, (*rest == '+') ?rest + 1: rest);

     my_free(initial);
     my_free(new);
     my_free(token);
     my_free(rest);

     return tmp;
}

/* 
 * Check to see if a passed in string contains any html special chars.
 *
 * Return true if the string contains html special chars, false otherwise 
 */
bool_t contains_html_special_chars(const char *htmlstring)
{
    char      *ptr = NULL, *html_quotables = NULL;

    html_quotables = get_var_as_string(DICT_CONFIG, "HTML_QUOTABLES");
    if (!html_quotables || !*html_quotables)
	html_quotables = get_var_as_string(DICT_CONFIG, "HTML_SPECIAL_CHARS");
    if (!html_quotables || !*html_quotables)
	html_quotables = HTML_SPECIAL_CHARS; /* defined in hzml.h */

    return strpbrk(htmlstring, html_quotables) ? TRUE : FALSE;
}

/* 
 * Check to see if a passed in htmlstring contains any special html entities 
 * defined by HTML_SPECIAL_CHARS (&amp; &quot; &apos; &lt; &gt;)
 *
 * Return true if the htmlstring contains html special chars, false otherwise 
 */
bool_t contains_html_special_entities(const char *htmlstring)
{
    char      *ptr = NULL, *html_quotables = NULL;

    html_quotables = get_var_as_string(DICT_CONFIG, "HTML_QUOTABLES");
    if (!html_quotables || !*html_quotables)
	html_quotables = get_var_as_string(DICT_CONFIG, "HTML_SPECIAL_CHARS");
    if (!html_quotables || !*html_quotables)
	html_quotables = HTML_SPECIAL_CHARS; /* defined in hzml.h */

    for (ptr = (char *)html_quotables; *ptr; ptr++) {
        switch (*ptr) {
        case '&':
            if (strstr(htmlstring, "&amp;") != NULL)
                return TRUE;
    	    break;
        case '\"':
            if (strstr(htmlstring, "&quot;") != NULL)
                return TRUE;
    	    break;
        case '\'':
            if (strstr(htmlstring, "&apos;") != NULL)
                return TRUE;
    	    break;
        case '<':
            if (strstr(htmlstring, "&lt;") != NULL)
                return TRUE;
    	    break;
        case '>':
            if (strstr(htmlstring, "&gt;") != NULL)
                return TRUE;
    	    break;
        }
    }

    return FALSE;
}

/*
 * Replace any special html chars with their html entites. 
 * Based on the PHP function htmlspecialchars(). 
 *
 * Return a pointer to copy of the input htmlstring with each of the special 
 * characters replaced with its respective html entity. 
 */
char *html_special_chars_encode(const char *htmlstring)
{
    char      *ptr, *html_quotables;
    Stream    *s;
    int        qamp = 0, qquot = 0, qapos = 0, qlt = 0, qgt = 0;

    /* if the string is NULL or blank, just return the string as is */
    if (!htmlstring || !*htmlstring)
	return (char *)htmlstring;

    /* Check to see if the string contains any html special chars,
     * if not, return a copy of the passed in string. */
    if (!contains_html_special_chars(htmlstring))
	return my_strdup(htmlstring);

    /* Check to see which html special chars are enabled. */
    html_quotables = get_var_as_string(DICT_CONFIG, "HTML_QUOTABLES");
    if (!html_quotables || !*html_quotables)
	html_quotables = get_var_as_string(DICT_CONFIG, "HTML_SPECIAL_CHARS");
    if (*html_quotables) {
	for (ptr = (char *)html_quotables; *ptr; ptr++) {
	    switch (*ptr) {
	       case '&':
		    qamp = 1;
		    break;
	       case '\"':
		    qquot = 1;
		    break;
	       case '\'':
		    qapos = 1;
		    break;
	       case '<':
		    qlt = 1;
		    break;
	       case '>':
		    qgt = 1;
		    break;
	    }
	}
    } else {
	html_quotables = HTML_SPECIAL_CHARS; /* defined in hzml.h */
	qamp = qquot = qapos = qlt = qgt = 1;
    }

    s = new_stream(strlen(htmlstring) * 2);

    for (ptr = (char *)htmlstring; *ptr; ptr++) {
	  switch (*ptr) {
	  case '&':
	       if (qamp) stream_puts(s, "&amp;");
	       break;
	  case '\"':
	       if (qquot) stream_puts(s, "&quot;");
	       break;
	  case '\'':
	       if (qapos) stream_puts(s, "&apos;");
	       break;
	  case '<':
	       if (qlt) stream_puts(s, "&lt;");
	       break;
	  case '>':
	       if (qgt) stream_puts(s, "&gt;");
	       break;
	  default:
	       stream_putc(s, *ptr);
	  }
     }

     return empty_stream(s);
}

/*
 * Replace any html entites defined by HTML_SPECIAL_CHARS back to
 * original characters. Does the reverse of html_special_chars_encode().
 * Based on the PHP function htmlspecialchars_decode(). 
 *
 * Return a pointer to copy of the input htmlstring with each of the html 
 * entities replaced with its respective characters. 
 */
char *html_special_chars_decode(const char *htmlstring)
{
    char      *ptr = NULL, *html_quotables = NULL;
    Stream    *s = NULL;
    int        qamp = 0, qquot = 0, qapos = 0, qlt = 0, qgt = 0;

    /* First check to see if the string contains any html special entities,
     * if not, just return a copy of the passed in string immediately. */
    if (!contains_html_special_entities(htmlstring))
	return my_strdup(htmlstring);

    /* Check to see which html special chars are enabled. */
    html_quotables = get_var_as_string(DICT_CONFIG, "HTML_QUOTABLES");
    if (!html_quotables || !*html_quotables)
	html_quotables = get_var_as_string(DICT_CONFIG, "HTML_SPECIAL_CHARS");
    if (*html_quotables) {
	for (ptr = (char *)html_quotables; *ptr; ptr++) {
	    switch (*ptr) {
	       case '&':
		    qamp = 1;
		    break;
	       case '\"':
		    qquot = 1;
		    break;
	       case '\'':
		    qapos = 1;
		    break;
	       case '<':
		    qlt = 1;
		    break;
	       case '>':
		    qgt = 1;
		    break;
	    }
	}
    } else {
	html_quotables = HTML_SPECIAL_CHARS; /* defined in hzml.h */
	qamp = qquot = qapos = qlt = qgt = 1;
    }
    
    s = new_stream(strlen(htmlstring));

    for (ptr = (char *)htmlstring; *ptr; ptr++) {
        if (qamp && stribeg(ptr, "&amp;")) {
            stream_putc(s, '&');
            ptr += 4;
        } else if (qquot && stribeg(ptr, "&quot;")) {
            stream_putc(s, '\"');
            ptr += 5;
        } else if (qapos && stribeg(ptr, "&apos;")) {
            stream_putc(s, '\'');
            ptr += 5;
        } else if (qlt && stribeg(ptr, "&lt;")) {
            stream_putc(s, '<');
            ptr += 3;
        } else if (qgt && stribeg(ptr, "&gt;")) {
            stream_putc(s, '>');
            ptr += 3;
        } else {
            stream_putc(s, *ptr);
        }
    }

    return empty_stream(s);
}

char *hzmlsub(const char *line)
{
     char *rendered = NULL;

     if ((rendered = render_HZML_Tokens(line, FALSE)) != NULL)
	  return rendered;
     else
	  return my_strdup(line);
}

/*
 * parse_HZML_Token_Expression("%HZ?_[NN(R|L|r|l)_]NAME[|%HZ?_NAME]*")
 *
 * Interpret a single HZML token expression.
 */
char *parse_HZML_Token_Expression(const char *token)
{
     char   *guts = NULL, *real = NULL, *alt = NULL;
     char   *raw = NULL, *new = NULL, *tmp = NULL;
     char    r_or_l = '\0', pad_char = ' ';
     int     fixed_width = 0;
     size_t  sl = 0;

     if (((sl = strlen(token)) < 6) || !stribeg(token, "%HZ"))
	  return my_strdup(token); /* Return a malformed token unmodified? */

     guts = (char *)token + 3;

     alt = strchr(guts, '|');
     if (alt) {
	  real = strdupuntil(guts, alt);
	  alt = alt + 1;
	  sl = strlen(real);
     } else {
	  real = my_strdup(guts);
	  sl -= 3;
     }

     if ((sl > 5) && (real[5] == '_') &&
	 isdigit(real[2]) && isdigit(real[3]) && strchr("RLrl", real[4])) {
	  fixed_width = ((real[2] - '0') * 10) + (real[3] - '0');
	  r_or_l = toupper(real[4]);

	  if (islower(real[4]))
	       fixed_width = -fixed_width;

	  tmp = dupsprintf("%c%s", real[0], real + 5);

	  my_free(real);

	  real = tmp;
     }
     UPPERCASE(real);

     raw = (char *)get_HZML_Token_Value(real);

/*  if (alt) hzerror("token = \"%s\"; real = \"%s\"; alt = \"%s\";", token, real, alt); */

     if ((raw != NULL) && (*raw)) {
	  new = my_strdup(raw);
     } else if ((new = get_HZML_Token_Name(real)) != NULL) {
	  ;	/* translated */
     } else if (alt != NULL) {
	  if (*alt == '%')
	       new = parse_HZML_Token_Expression(alt);
	  else {
	       char *r = NULL;

	       r = strchr(alt, '|');
	       if (r != NULL)
		    new = strdupuntil(alt, r);
	       else
		    new = my_strdup(alt);
	  }
     } else {
	  new = my_strdup("");
     }

     my_free(real);

     if (!fixed_width)
	  return new;

     if (get_var_as_boolean(DICT_TWEAKS, "PADCHAR"))
          pad_char = *get_var_as_string(DICT_TWEAKS, "PADCHAR");
     else
          pad_char = ' ';

     if (r_or_l == 'R')
	  tmp = fixwidth_right(new, fixed_width, pad_char);
     else if (r_or_l == 'L')
	  tmp = fixwidth_left(new, fixed_width, pad_char);
     else
	  tmp = my_strdup(new); /* should never happen */

     my_free(new);

     return tmp;
}


char *get_HZML_Token_Name(const char *token)
{
     char *p, *dup_token, *field_name, *rule_name, *rule_value, *val;
     static int disable_auto_naming = -1;

     /** get_HZML_Token_Name("FOO_NAME")

     Return the "pretty" name for the value of %HZE_FOO.  Calling
     this function assumes we do not have an %HZE_FOO_NAME already
     defined, and thus need to find one.
     */

     if (disable_auto_naming == -1)
	  disable_auto_naming = get_var_as_boolean(DICT_CONFIG,
						   "DISABLE_FOO_NAMES");
     if (disable_auto_naming)
	  return NULL;

     if (*token != 'E')
	  return NULL;

     if ((p = my_strend(token, "_NAME")) == NULL)
	  return NULL;

     /* Here we set `dup_token', as the `E_FOO' in %HZE_FOO_NAME. */
     dup_token = strdupuntil(token, p);

     /* Here we set `field_name' as the value of %HZE_FOO. The   */
     /* rendering will not recognize complex Q, G, and S tokens. */
     field_name = (char *)get_HZML_Token_Value(dup_token);
     if (!field_name) {
	  my_free(dup_token);
	  return NULL;
     }

     /* Here we finally set rule_name to the concatenation of the */
     /* `FOO' plus the value of %HZE_FOO.  This will be the value */
     /* stored statically under the [NAMES] block in custom.rules */
     /* or field.rules, and its name in the DICT_NAMES structure. */
     rule_name = UPPERCASE(dupsprintf("%s_%s", dup_token + 2, field_name));



     /* If it's already in DICT_NAMES, we're done. */
     rule_value = get_var_as_string(DICT_NAMES, rule_name);
     if (*rule_value) {
	  val = my_strdup(rule_value);
     } else {
	  char       *src, *r1, *r2, *value, *pretty;
	  Text       *lines;
	  TextString *ts;

	  maybe_get_custom_rules();

	  val = NULL;
	  src = get_var_as_string(DICT_LOOPNAMES, dup_token+2);
	  lines = get_loop_text(src);
	  if (lines) {
	       char  *linebeg;

	       /** Make a dupe of what we're looking for at the beginning **/
	       /** of the line. **/

	       linebeg = dupsprintf("%s;", field_name);

	       for (ts = lines->first; ts != NULL; ts = ts->next) {
		    r1 = triml_ws(ts->v);
		    if (!stribeg(r1, linebeg))
			 continue;

		    value = my_strdup(triml_ws(r1));
/* 		hzdebug("scanning %s", value); */

		    r1 = strchr(value, ';');
		    if (!r1) {
			 my_free(value);
			 continue;
		    }

		    *r1 = 0;
		    trimr_ws(value);

		    r2 = strchr(r1+1, ';');
		    if (r2)
			 *r2 = 0;
		    pretty = triml_ws(r1+1);
		    trimr_ws(pretty);

/* 		hzdebug("adding %s", rule_name); */

		    set_var(DICT_NAMES, rule_name, TYPE_STR, my_strdup(pretty));

		    val = my_strdup(pretty);
		    my_free(value);

		    break;
	       }

	       my_free(linebeg);
	  }

	  if (!val)
	       val = my_strdup(field_name);
     }

     my_free(dup_token);
     my_free(rule_name);

     return val;
}

const char *get_HZML_Sum(const char *desc)
{
     Var    *p, *r;
     double  count = 0.00, enum_f = 0.00;
     char    comp_truth = '?';
     char    comp_mode = ':';
     char   *stopper, *stopper2;
     char   *dup_spec, *dup_desc;
     char    enum_field[MAX_SUM_LEN+1] = "", index_field[MAX_SUM_LEN+1] = "";
     char    comp_object[MAX_SUM_LEN+1] = "";

     /* %HZ{ S_ enum_field ~ index_field = comp_object } */
     /* %HZS_PRICE~GROUP=books */
     /* => total price of selected items with a GROUP of "books" */

/*     hzdebug("=====get_HZML_Sum(\"%s\")", desc); */

     /* Here's an ugly way of parsing the description into its constituent */
     /* parts.  A portable PD regular expression library would be cool. */

     dup_desc = my_strdup(desc);

     if ((stopper = strpbrk(dup_desc, "~!?")) == NULL) {
	  size_t sl;

	  if ((sl = strlen(dup_desc)) > MAX_SUM_LEN)
	       dup_desc[MAX_SUM_LEN] = 0;

	  strncpy(enum_field, dup_desc, MAX_SUM_LEN);
	  enum_field[MAX_SUM_LEN] = 0;

	  stopper = dup_desc + sl;
     } else {
	  comp_truth = *stopper;

	  *stopper = 0;

	  strncpy(enum_field, dup_desc, MAX_SUM_LEN);
	  enum_field[MAX_SUM_LEN] = 0;

	  stopper++;
     }

/*      hzdebug("enum_field = \"%s\"", enum_field);  */

     if ((stopper2 = strpbrk(stopper, SEARCH_COMP_CHARS)) == NULL) {
	  comp_mode = 0;

	  strncpy(index_field, stopper, MAX_SUM_LEN);
	  index_field[MAX_SUM_LEN] = 0;

	  dup_spec = my_strdup("");
     } else {
	  comp_mode = *stopper2;

	  *stopper2 = 0;
	  strncpy(index_field, stopper, MAX_SUM_LEN);
	  index_field[MAX_SUM_LEN] = 0;

	  stopper2++;
	  strncpy(comp_object, stopper2, MAX_SUM_LEN);
	  comp_object[MAX_SUM_LEN] = 0;

	  /* Now build a search specification out of the parsed comp_mode */
	  /* character and comp_object string. */

	  dup_spec = dupsprintf("?%c%s", comp_mode, comp_object);
     }

/*      hzdebug("index_field = \"%s\"", index_field); */
/*      hzdebug("comp_mode = '%c'", comp_mode); */
/*      hzdebug("comp_object = \"%s\"", comp_object); */
/*      hzdebug("dup_spec = \"%s\";", dup_spec);  */

     /* Make sure we've loaded information on the selected items. */
     fill_products(DICT_SELECTED);

     /* Now iterate over all selected items.  Increment the count double */
     /* if its index_field value compares truthfully with comp_object */
     /* using the comp_mode comparison mode. */

     for (p = DICT_SELECTED->next; p != NULL; p = p->next) {
	  r = get_product_root(p->name);
	  if (r == NULL)
	       continue;

	  if (comp_truth != '?') {
	       int  sr;

/* 	    hzdebug("%s.%s=\"%s\" vs \"%s\"", p->name, index_field, get_var_as_string(r, index_field), dup_spec); */
	       if (comp_mode)
		    sr = search_comp(get_var_as_string(r, index_field), dup_spec);
	       else
		    sr = get_var_as_boolean(r, index_field) ? 1 : 0;

/* 	    hzdebug("=%d", sr); */

	       if ((comp_truth == '!') ? sr : (!sr))
		    continue;
	  }

	  /* Get the enumerative value.  If it doesn't exist at all, */
	  /* then skip the enumeration. */
	  /* The get_selected_quantity call here is a bit of a waste as */
	  /* opposed to var_as_integer(p), but it's more modular. */
	  if (get_Sum_Float(r, enum_field,
			    get_selected_quantity(p->name), &enum_f))
	       continue;

  	/* hzdebug("%s:%s = %s; adding %s:%s as %.2f;", p->name, index_field, get_var_as_string(r, index_field), p->name, enum_field, enum_f); */

	  /* Increment by the enumerative value. */
	  count += enum_f;
     }

     /* Free the built search spec. */
     my_free(dup_spec);

     /* I'm not comfortable with this rounding right now. 19990819 */
/*     if (!(count - (int)count) && get_var_as_boolean(DICT_CONFIG, "ROUND_HZML_SUMS")) */
/* 	return dupsprintf("%d", (int)count); */
/*     else */

     /* Return a new string, LEAKING a coupla bytes. */
     if (get_var_as_boolean(DICT_TWEAKS, "ROUNDSUMS"))
	  return dupsprintf("%d", (int)count);
     else
	  return dupsprintf("%.2f", count);
}


int get_Sum_Float(Var *r, const char *enum_field, int quantity, double *result)
{
     Var     *v;
     double   enum_f = 0.00;
     char    *tmp_str;

     if (!*enum_field) /* this is a procedural error */
	  return -1;

     if (*enum_field == '*')
	  enum_f = 1.00;
     else if (strisame(enum_field, "TOTAL_*"))
	  enum_f = (double)quantity;
     else if ((v = get_var(r, enum_field)) != NULL) {

	  /* A field named exactly enum_field exists. Increment by 1 if the */
	  /* enumerative value is non-numeric, else increment by its value. */
	  tmp_str = var_as_string(v);
	  enum_f  = is_numeric(tmp_str) ? var_as_float(v, 0.00) : 1.00;
     }
     else if (stribeg(enum_field, "TOTAL_")
	      && ((v = get_var(r, enum_field+6)) != NULL)) {
	  /* Might be a total.  Check if a field with the name of the */
	  /* non-TOTAL_ part of enum_field exists and is a positive   */
	  /* number.  Return failure if not. */
	  tmp_str = var_as_string(v);
	  enum_f  = is_numeric(tmp_str) ? var_as_float(v, 0.00) : 1.00;

	  enum_f *= quantity;
     }
     else {
	  /* No field exists, so return failure. */
	  return -1;
     }

     /* Assign the value to the passed result pointer and return success. */
     *result = enum_f;
     return 0;
}


time_t Hazel_HZML_adjust_time(const char *spec, time_t *fromtimep, time_t *parsed_interval)
{
     char     direction, units;
     int      result, q;
     time_t   fromtime = 0, seconds = 0, target_time;


     fromtime = fromtimep ? *fromtimep : time(NULL);
     result = sscanf(spec, "%c%d%c",
		     &direction, &q, &units);

     if (result != 3)
	  return 0;

     switch (units) {
     case 'Y':
     case 'y':
	  seconds = 31536000;
	  break;
     case 'L':
     case 'l':
	  seconds = 2635200;
	  break;
     case 'D':
     case 'd':
	  seconds = 86400;
	  break;
     case 'H':
     case 'h':
	  seconds = 3600;
	  break;
     case 'M':
     case 'm':
	  seconds = 60;
	  break;
     case 'S':
     case 's':
	  seconds = 1;
	  break;
     default:
	  seconds = 0;
	  break;
     }

     switch (direction) {
     case 'P':
     case 'p':
	  target_time = fromtime - (seconds * q);
	  break;
     case 'F':
     case 'f':
	  target_time = fromtime + (seconds * q);
	  break;
     default:
	  target_time = fromtime;
	  break;
     }

     if (parsed_interval)
	  *parsed_interval = seconds;

     return target_time;
}


const char *get_HZML_Token_Date(const char *name)
{
     time_t  target_time, parsed_interval;

     target_time = Hazel_HZML_adjust_time(name, NULL, &parsed_interval);

     if (get_var_as_boolean(DICT_TWEAKS, "COOKIEDATES"))
	  return cookie_time(target_time);
     else if (parsed_interval < 86400)
	  return my_strdatetime(&target_time);
     else
	  return my_strdate(&target_time);
}


const char *get_HZML_Token_Value(const char *token)
{
     char token_class, *token_name;
     Var *root, *token_value;

     /* get_HZML_Token_Value("I_NAME") */
     /*  Token is assumed to be ALL CAPS! */

     token_class = *token;
     token_name = (char *) token + 2;

     if ((token_class == 'Q') || (token_class == 'q'))
	  return dupsprintf("%d", get_selected_quantity(token_name));
     else if ((token_class == 'I') || (token_class == 'i')) {
	  return get_HZML_DBREF_Info(NULL, token_name);
     }
     else if ((token_class == 'G') || (token_class == 'g'))
	  return dupsprintf("%d", get_selected_quantity_by_group(token_name));
     else if ((token_class == 'S') || (token_class == 's'))
	  return get_HZML_Sum(token_name);
     else if ((token_class == 'D') || (token_class == 'd'))
	  return get_HZML_Token_Date(token_name);

     switch (token_class) {
     case 'A':
	  root = DICT_ARGS;
	  break;
     case 'M':
	  root = DICT_CONFIG;
/** Removed, otherwise any field with _KEY in it is omitted, which caused **/
/** me incredible consternation trying to read in an AUTHNET_TRAN_KEY! **/
/** If someone wants to publish their Hazel key, OK then, I won't stop you. **/
/* 	  if (my_strend(token_name, "_KEY")) */
/* 	       return ""; */
	  break;
     case 'N':
/* 	  hzdeprec("deprecated: %%HZN token; use %%HZM_NOTE."); */
	  root = DICT_INPUT;
	  break;
     case 'O':
	  root = DICT_CURRENT_ORDER;
	  break;
     case 'E':
	  root = DICT_SHOPPER;
	  break;
     case 'R':
     	  root = DICT_SHOPPER_RAW;
     	  break;
     case 'H':
	  root = DICT_HAZEL;
	  break;
     case 'V':
	  root = DICT_VARIABLES;
	  break;
     case 'C':
	  hzdeprec("deprecated: %%HZC token; construct hidden field with %%HZE.");
	  root = DICT_SHOPPER;
	  break;
     case 'T':
	  root = DICT_TOTALS;
	  tally_order(FALSE);		/* just in case it hasn't been done */
	  break;
     case 'U':
	  root = DICT_URL;
	  break;
     default:
	  root = NULL;
	  break;
     }

     if (!root)
	  return NULL;

     token_value = get_var(root, token_name);
     if (token_value)
	  if (root == DICT_SHOPPER)
		return stripslashes(var_as_string(token_value));
	  else
	  	return var_as_string(token_value);

     if (((token_class == 'M') && strsame("SHIP_TO_BILL", token_name)) ||
	 ((token_class == 'H') && strsame("SHIP_SAME_AS_BILL", token_name))) {
	  char *answer;

	  if (token_class == 'M')
	       hzdeprec("deprecated: %%HZM_SHIP_TO_BILL token; use %%HZH_SHIP_SAME_AS_BILL instead.");
	    
	  answer = my_strdup(ship_same_as_bill()? "1" : "0");
	  set_var(DICT_HAZEL, "SHIP_SAME_AS_BILL", TYPE_STR, answer);

	  return answer;
     } else if ((token_class == 'M') && (strstr("BROWSER_ID|SHOPPER_ID|ORDER_ID|CLIENT|FRAMES|PAGE|SERVE_SECURE", token_name))) {
	  hzdeprec("deprecated: %%HZM_%s token; use %%HZE instead.", token_name);

	  token_value = get_var(DICT_SHOPPER, token_name);
	  if (token_value)
	       return var_as_string(token_value);
     } else if ((token_class == 'M') && (strbeg(token_name, "WORD"))) {
	  hzdeprec("deprecated: %%HZM_%s token; use %%HZH instead.", token_name);

	  token_value = get_var(DICT_HAZEL, token_name);
	  if (token_value)
	       return var_as_string(token_value);
     } else if ((token_class == 'M') && (strstr("PRODUCT_LOOP_COUNT|NOTE_LOOP_COUNT|NOTE|SEARCH_MORE_PAGES|SEARCH_MORE|SEARCH_PREV_PAGES|SEARCH_PREV|SOFTGOODS_REGISTERED|MESSAGE|DATE|ORDER_SEQ|RANDOM", token_name))) {
	  hzdeprec("deprecated: %%HZM_%s token; use %%HZH instead.", token_name);

	  token_value = get_var(DICT_HAZEL, token_name);
	  if (token_value)
	       return var_as_string(token_value);
     } else if ((token_class == 'M') && (strword("PAYMENT_INFO|CREDIT_INFO", token_name))) {
	  hzdeprec("deprecated: %%HZM_%s token; use %%HZH_PAYMENT_INFO instead.", token_name);

	  token_value = get_var(DICT_HAZEL, "PAYMENT_INFO");
	  if (token_value)
	       return var_as_string(token_value);
     } else if ((token_class == 'E' || token_class == 'R') && (strword("REMOTE_USER|REMOTE_HOST|REMOTE_ADDR|HTTP_USER_AGENT|HTTP_REFERER", token_name))) {
	  hzdeprec("deprecated: %%HZE_%s token; use %%HZH_%s instead.", token_name, token_name);

	  token_value = get_var(DICT_HAZEL, token_name);
	  if (token_value)
	       return var_as_string(token_value);
     } else if ((token_class == 'E' || token_class == 'R') && (strsame("REFERRER", token_name))) {
	  token_value = get_var(DICT_HAZEL, "HTTP_REFERER");
	  if (token_value)
	       return var_as_string(token_value);
     } else if ((token_class == 'T') && (strstr("ITEMS", token_name))) {
	  hzdeprec("deprecated: %%HZT_ITEMS token; use %%HZT_SKUID instead.");

	  token_value = get_var(DICT_TOTALS, "SKUID");
	  if (token_value)
	       return var_as_string(token_value);
     } else if ((token_class == 'T') && (strstr("PRICE", token_name))) {
	  hzdeprec("deprecated: %%HZT_%s token; use %%HZT_SUBTOTAL instead.", token_name);

	  token_value = get_var(DICT_TOTALS, "SUBTOTAL");
	  if (token_value)
	       return var_as_string(token_value);
     } else if ((token_class == 'U') && (strbeg(token_name, "FINISH"))) {
	  hzdeprec("deprecated: %%HZU_%s token; use %%HZU_MAIN instead.", token_name);

	  return get_var_as_string(DICT_URL, "MAIN");
     } else if ((token_class == 'U') && (strbeg(token_name, "FINISH_SECURE"))) {
	  hzdeprec("deprecated: %%HZU_%s token; use %%HZU_MAIN_SECURE instead.", token_name);

	  return get_var_as_string(DICT_URL, "MAIN_SECURE");
     }

     return NULL;
}


const char *get_HZML_DBREF_Info(const char *dbref, const char *field)
{
     Var *vr, *vv;
     int quantity = -1, boolie = 0;
     double tmp_f;
     static char *unselected = NULL;

     if (unselected == NULL) {
	  Var *tmp_var;

	  tmp_var = get_var(DICT_CONFIG, "UNSELECTED_QUANTITY");
	  if (tmp_var == NULL) {
	       unselected = my_strdup("0");
	  } else {
	       char *tmp_str;

	       tmp_str = var_as_string(tmp_var);
	       if (my_stristr("blank;empty", tmp_str))
		    unselected = my_strdup("");
	       else
		    unselected = my_strdup(tmp_str);
	  }
     }

     if (dbref == NULL) {
	  vr = current_product(NULL);
	  if (vr != NULL)
	       dbref = get_var_as_string(vr, "SKUID");
	  /* if there is no current, our dbref is still empty!  grr! */
     } else {
	  vr = get_product_root(dbref);
     }

/*      if (strstr(dbref, "0001") && strstr(field, "PRICE")) hzdebug("dbref=%s; var=%p;", dbref, vr); */

     if (strsame(field, "QUANTITY")) {
	  quantity = get_selected_quantity(dbref);

	  if (!quantity)
	       return unselected;
	  if (vr == NULL)
	       return dupsprintf("%d", quantity);
     }

     if (vr == NULL)
	  return "";

     vv = get_var(vr, field);

     if (!vv) {
	  ;			/* we'll handle it below */
     } else if ((var_type(vv) != TYPE_F) && strsame(field, "PRICE")) {
	  tmp_f = var_as_float(vv, 0.00);
	  set_var(vr, field, TYPE_F, tmp_f);
	  return get_var_as_string(vr, field);
     } else {
	  return var_as_string(vv);
     }

     /* Here we have some minor memory leaks.  Maybe 16 bytes per call
	which falls through to the TOTAL_PRICE or TOTAL_WEIGHT. */

     if (quantity == -1)
	  quantity = get_selected_quantity(dbref);

     if (strsame(field, "QUANTITY")) {
	  return dupsprintf("%d", quantity);
     } else if (strsame(field, "TOTAL_PRICE") || (boolie = strsame(field, "TOTAL"))) {
	  if (boolie)
	       hzdeprec("deprecated: %%HZI_TOTAL token; use %%HZI_TOTAL_PRICE instead.");

	  tmp_f = get_var_as_float(vr, "PRICE", 0.0);

	  return dupsprintf("%.2f", (double) (quantity * tmp_f));
     } else if (strsame(field, "TOTAL_WEIGHT")) {
	  tmp_f = get_var_as_float(vr, "WEIGHT", 0.0);

	  return dupsprintf("%.2f", (double) (quantity * tmp_f));
     } else if (strsame(field, "CHECKED")) {
	  return quantity ? "CHECKED" : "";
     } else if (strsame(field, "SELECTED")) {
	  return quantity ? "SELECTED" : "";
     } else if (strsame(field, "CODE")) {
	  hzerror("OBSOLETE: %%HZI_CODE token; use %%HZI_SKUID!");
	  return get_var_as_string(vr, "SKUID");
     } else if (strsame(field, "COST")) {
	  hzerror("OBSOLETE: %%HZI_COST token; use %%HZI_PRICE!");
	  return get_var_as_string(vr, "PRICE");
     }

     return "";
}


void HZMLify_fields(Var *fields)
{
     Var  *p;
     char *tmp_str;

     for (p = fields; p != NULL; p = p->next) {
	  if (var_type(p) != TYPE_STR)
	       continue;

	  tmp_str = hzmlsub(var_as_string(p));
	  var_value_set(p, TYPE_STR, tmp_str);
     }

     return;
}


/**************************************************************************/
/* HZML Image Information Extraction Routines *****************************/
/**************************************************************************/
void image_size(const char *fn, struct Hazel_Image_Dimensions *dims)
{
     FILE   *fp;

     /** Fill dims structure with width and height of given image.
	 Currently works for extensions: jpg, gif, png
     */

     dims->error = NULL;

     fp = fopen(fn, "rb");
     if (fp) {
	  if (striend(fn, ".gif"))
	       image_size_gif(fp, dims);
	  else if (striend(fn, ".png"))
	       image_size_png(fp, dims);
	  else if (striend(fn, ".jpg"))
	       image_size_jpg(fp, dims);
	  else
	       dims->error = "unknown file type";

	  fclose(fp);
     } else 
	  dims->error = "failed to open file";

     return;
}


void image_size_gif(FILE *fp, struct Hazel_Image_Dimensions *dims)
{
     char     SIG[4];
     char     VER[4];
     unsigned char  WIDTH[2], HEIGHT[2];
     int      r, giver;

     r = fread(SIG, 3, 1, fp);
     if (r < 1) {
	  dims->error = "short GIF signature";
	  return;
     }
     SIG[3] = 0;

     if (strcmp(SIG, "GIF")) {
	  dims->error = "bad GIF signature";
	  return;
     }

     r = fread(VER, 3, 1, fp);
     if (r < 1) {
	  dims->error = "short GIF version";
	  return;
     }
     VER[3] = 0;

     giver = atoi(VER);
     if ((giver < 87) || (giver > 89)) {
	  dims->error = "bad GIF version";
	  return;
     }

     r = fread(WIDTH, 2, 1, fp);
     if (r < 1) {
	  dims->error = "short GIF width";
	  return;
     }
     dims->x = WIDTH[1] << 8 | WIDTH[0];

     r = fread(HEIGHT, 2, 1, fp);
     if (r < 1) {
	  dims->error = "short GIF height";
	  return;
     }
     dims->y = HEIGHT[1] << 8 | HEIGHT[0];

     return;
}


void image_size_png(FILE *fp, struct Hazel_Image_Dimensions *dims)
{
     unsigned char BUFFER[64];
     int r = 0;

     r = fread(BUFFER, 8, 1, fp);
     if (r < 1) {
	  dims->error = "short PNG header (0)";
	  return;
     }
     BUFFER[8] = 0;

     if (memcmp(BUFFER, "\x89\x50\x4E\x47\x0D\x0A\x1A\x0A", 8)) {
	  dims->error = "corrupt PNG header (bad initials)";
	  return;
     }

     r = fread(BUFFER, 4, 1, fp);
     if (r < 1) {
	  dims->error = "short PNG header (1)";
	  return;
     }

     r = fread(BUFFER, 4, 1, fp);
     if (r < 1) {
	  dims->error = "short PNG header (2)";
	  return;
     }
     BUFFER[4] = 0;

     if (memcmp(BUFFER, "IHDR", 4)) {
	  dims->error = "corrupt PNG header (no IHDR)";
	  return;
     }

     r = fread(BUFFER, 8, 1, fp);
     if (r < 1) {
	  dims->error = "short PNG header (2)";
	  return;
     }
     BUFFER[8] = 0;

     dims->x = BUFFER[0] << 24 | BUFFER[1] << 16 | BUFFER[2] << 8 | BUFFER[3];
     dims->y = BUFFER[4] << 24 | BUFFER[5] << 16 | BUFFER[6] << 8 | BUFFER[7];

     return;
}


void image_size_jpg(FILE *fp, struct Hazel_Image_Dimensions *dims)
{
     unsigned char BUFFER[64];
     int           r, c;

     r = fread(BUFFER, 2, 1, fp);
     if (r < 1) {
          dims->error = "short JPG header (0)";
	  return;
     }
     BUFFER[2] = '\0';

     /* Check for SOI (Start Of Image) marker */
     if (memcmp(BUFFER, "\xFF\xD8", 2)) {
          dims->error =  "corrupt JPG header (bad initials)";
	  return;
     }

     while ((c = fgetc(fp)) && (c != 0xDA)) {
	  /* Find JPEG marker beginning with 0xFF. */
	  for (c = c; c != 0xFF; c = fgetc(fp))
	       ;

	  /* Slurp in all 0xFF. */
	  for (c = c; c == 0xFF; c = fgetc(fp))
	       ;

	  if ((c >= 0xC0) && (c <= 0xCF)) {

	       r = fread(BUFFER, 3, 1, fp);
	       if (r < 1) {
		    dims->error = "short JPG marker (1)";
		    return;
	       }

	       r = fread(BUFFER, 4, 1, fp);
	       if (r < 1) {
		    dims->error = "short JPG marker (2)";
		    return;
	       }
	       BUFFER[4] = 0;

	       dims->x = BUFFER[2] << 8 | BUFFER[3];
	       dims->y = BUFFER[0] << 8 | BUFFER[1];

	       return;
	  } else {
	       int   skiplen;

	       r = fread(BUFFER, 2, 1, fp);
	       if (r < 1) {
		    dims->error = "short JPG marker (1)";
		    return;
	       }
	       BUFFER[2] = 0;

	       skiplen = BUFFER[0] << 8 | BUFFER[1];

	       if (skiplen < 2) {
 		    dims->error = "short JPG marker skip length";
		    return;
	       }


	       for (skiplen -= 2; skiplen > 0; skiplen -= 63) {
		    r = fread(BUFFER, min(skiplen, 63), 1, fp);
		    if (r < 1) {
			 dims->error =  "end of JPG file";
			 return;
		    }
	       }
	  }
     }

     return;
}


int fread_and_discard(int bytes, FILE *fp)
{
     int  i = 0;

     if (bytes <= 0)
	  return i;

     for (i = 0; i < bytes; i++)
	  fgetc(fp);

     return i;
}


/**************************************************************************/
/* DICT_MATCHES special routines *****************************************/
/**************************************************************************/
void add_ranks_to_matching_products(void)
{
     Var  *v, *p;

     for (v = DICT_MATCHES->next; v; v = v->next) {
	  p = new_or_existing_product(var_name(v));
/* 	  hzdebug("get_product_root(\"%s\") => %p; rank = %d;", var_name(v), p, var_as_integer(v, 0)); */

	  if (p)
	       set_var(p, "SEARCH_SCORE", TYPE_INT, var_as_integer(v, 0));
     }
}
