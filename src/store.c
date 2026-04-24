
#include "store.h"

/*******************************************************************/
/***** Local Definitions *******************************************/
/*******************************************************************/

#define BAD_NAME_MSG "The name of your Hazel CGI must contain \"hazel\" (or \"HAZEL\"; case does not matter).  Rename it and/or set the HAZEL_NAME field in your hazel.config file to the new name."

#define KEY_VERSION_PREFIX  "H4_"

#define CONFIG_END_MARKER                "_END_"

#define MAX_USER_REAP_THRESHOLD (86400 * 7)


/* Days left in a registration before nagging. */
#define NAG_THRESHOLD       (86400 * 30)

/* seed-maker: ;tostr(@$list_utils:randomly_permute("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789abcdefghijklmnopqrstuvwxyz")) */

#define HARDGOODS_CRYPT_SEED "JHI4S5fqjYhlzQgWD8OGLB3AeyxirCT2kdZE7s9NvouMnFab1pUmctP0VK6RwX"
#define SOFTGOODS_CRYPT_SEED "dpR6XvcoyU02fMS1YKQlBu9smGeA48WEZFTqLaDIOzH7xgwNtnJjk3CVrih5bP"

#define H3_HARDGOODS_CRYPT_SEED "o2KCZjthYy0BzgVNTXbO5IiM83GJaWnA17wpFLPlfm9c4RSsk6DEuHQdUreqxv"
#define H3_SOFTGOODS_CRYPT_SEED "2NgYqXSE8iGQkmLrZVjsFaIBRMeWnPyhTtUz9DOo1dHlx5J473fp0vbAKwcC6u"

#define SEARCH_CRYPT_SEED    "CNXVfP0v14eayHImEDsTixth958Q6Uzo7ZWwY3dqcArjgSbRl2KOnLFpuBGJkM"
#define OPTIONS_CRYPT_SEED   "DehgxnT2Pabvo5E0q3LtBwpJfQMVCmklZFK9NzIOWAdXjuRHy6147cisUrYSG8"

#define HAZEL_PLUGIN_SEED    "ResmIr6T81lEvybXH3zqpZa29LfCJAtUPKMQiYgxnWGu74ojOwdDFN0VS5Bchk"

void initialize_url(void);
void inspect_extended_key(KeyResult *result);
void write_script_var(FILE *fp, Var *p);

/*******************************************************************/
/***** Config Accessors ********************************************/
/*******************************************************************/

int get_cookie_expire_period(void)
{
     int age = 0;

     /** Cookie expiration time.  Try COOKIE_EXPIRES first; use USER_FILE_AGE
	 if that doesn't exist.
     */

     age = get_var_as_integer(DICT_CONFIG, "COOKIE_EXPIRES", -1);
     if (age < 1)
	  age = get_user_reap_threshold();
     else if (age < 1800)
	  age *= 86400;
     else
	  ; /* age is expressed in seconds */

     if (get_var_as_boolean(DICT_CONFIG, "KEEP_USER_FILES")) {
	  /** kept in users/kept, so allow return via cookie **/
	  ;
     }
     else if (get_var_as_boolean(DICT_CONFIG, "DEMAX_COOKIE_EXPIRES")) {
	  /** otherwise allow cookies to be ageless **/
	  /** probably not a good idea-- what if someone is assigned **/
	  /** a client id someone else has stored in their cookie? **/
	  ;
     }
     else
	  age = min(age, get_user_reap_threshold());

     return age;
}

int get_cart_cookie_expire_period(void)
{
     int age = -1;

	/* Cart Cookie expiration time, use either CART_COOKIE_EXPIRES or CART_COOKIE_AGE */
     age = get_var_as_integer(DICT_CONFIG, "CART_COOKIE_EXPIRES", -1);
	if (age < 1)
		age = get_var_as_integer(DICT_CONFIG, "CART_COOKIE_AGE", -1);

	
     if (age < 1) /* if neither is set, use 86400 by default */
	  age = 86400;
     else if (age < 1800) /* else assume they put in number of days in secs */
	  age *= 86400;

     return age;
}

/*******************************************************************/
/***** Error Reporting *********************************************/
/*******************************************************************/

void logvprintf(char *fn, char *format, va_list ap)
{
     FILE *fp = NULL;
     char *outbuff = NULL;

     fp = fopen(fn, "a");
     if (fp == NULL)
	  return;

     outbuff = dupvsprintf(format, ap);

     fprintf(fp, "%u.%s.%f: %s%s", getpid(), my_strdatetime(NULL), 
	  my_clock(), outbuff, MY_EOL);

     fclose(fp);

     my_free(outbuff);
}

#define HAZEL_LOG_CLASS_ERROR  1
#define HAZEL_LOG_CLASS_DEBUG  2
#define HAZEL_LOG_CLASS_DEPREC 3
#define HAZEL_LOG_CLASS_COMMON 4
#define HAZEL_LOG_CLASS_STATE  5

const char *Hazel_get_logfile_name(int logclass)
{
     char          *customfield = NULL, *defaultfile = NULL, *fn = NULL;
     static int     isham = -1;

     if (isham < 0)
	  isham = get_var_as_boolean(DICT_HAZEL, "HAM_VERSION") ? 1 : 0;

     switch (logclass) {
     case HAZEL_LOG_CLASS_ERROR:
	  customfield = isham ? "HAM_ERROR_LOG" : "HAZEL_ERROR_LOG";
	  defaultfile = isham ? "ham.err" : "hazel.err";
	  break;
     case HAZEL_LOG_CLASS_STATE:
	  customfield = isham ? "HAM_STATE_LOG" : "HAZEL_STATE_LOG";
	  defaultfile = isham ? "ham.st" : "hazel.st";
	  break;
     case HAZEL_LOG_CLASS_DEBUG:
	  customfield = isham ? "HAM_DEBUG_LOG" : "HAZEL_DEBUG_LOG";
	  defaultfile = isham ? "ham.bug" : "hazel.bug";
	  break;
     case HAZEL_LOG_CLASS_DEPREC:
	  customfield = isham ? "HAM_DEPREC_LOG" : "HAZEL_DEPREC_LOG";
	  defaultfile = isham ? "ham.dep" : "hazel.dep";
	  break;
     case HAZEL_LOG_CLASS_COMMON: /* fall through */
     default:  /** this should never happen, but just in case **/
	  customfield = isham ? "HAM_COMMON_LOG" : "HAZEL_COMMON_LOG";
	  defaultfile = isham ? "ham.log" : "hazel.log";
	  break;
     }

     fn = get_var_as_string(DICT_CONFIG, customfield);
     if (!*fn)
	  fn = defaultfile;

     return fn;
}

void hzerror(char *format, ...)
{
     va_list      ap;
     static int   debug_mode = -1;
     char         *fn = NULL;

     if (!debug_mode)
	  return;

     fn = (char *)Hazel_get_logfile_name(HAZEL_LOG_CLASS_ERROR);

     if (debug_mode == -1)
	  debug_mode = fn_exists(fn, "r") ? 1 : 0;

     if (!debug_mode)
	  return;

     va_start(ap, format);
     logvprintf(fn, format, ap);
     va_end(ap);
}

void hzlog(char *format, ...)
{
     va_list      ap;
     static int   debug_mode = -1;
     char         *fn = NULL;

     if (!debug_mode)
	  return;

     fn = (char *)Hazel_get_logfile_name(HAZEL_LOG_CLASS_COMMON);

     if (debug_mode == -1)
	  debug_mode = fn_exists(fn, "r") ? 1 : 0;

     if (!debug_mode)
	  return;

     va_start(ap, format);
     logvprintf(fn, format, ap);
     va_end(ap);
}

void hzdeprec(char *format, ...)
{
     va_list      ap;
     static int   debug_mode = -1;
     char         *fn = NULL;

     if (!debug_mode)
	  return;

     fn = (char *)Hazel_get_logfile_name(HAZEL_LOG_CLASS_DEPREC);

     if (debug_mode == -1)
	  debug_mode = fn_exists(fn, "r") ? 1 : 0;

     if (!debug_mode)
	  return;

     va_start(ap, format);
     logvprintf(fn, format, ap);
     va_end(ap);
}

void hzdebug(char *format, ...)
{
     va_list      ap;
     static int   debug_mode = -1;
     char         *fn = NULL;

     if (!debug_mode)
	  return;

     fn = (char *)Hazel_get_logfile_name(HAZEL_LOG_CLASS_DEBUG);

     if (debug_mode == -1)
	  debug_mode = fn_exists(fn, "r") ? 1 : 0;

     if (!debug_mode)
	  return;

     va_start(ap, format);
     logvprintf(fn, format, ap);
     va_end(ap);
}

void hzdebugst(char *format, ...)
{
     va_list      ap;
     static int   debug_mode = -1;
     char         *fn = NULL, *ruhash = NULL, *prepformat = NULL;

     /** Routine for debugging state-tracking related info.  Prepends
	 a mnemonically friendly hash of the current user.
     */

     if (!debug_mode)
	  return;

     fn = (char *)Hazel_get_logfile_name(HAZEL_LOG_CLASS_STATE);

     if (debug_mode == -1)
	  debug_mode = fn_exists(fn, "r") ? 1 : 0;

     if (!debug_mode)
	  return;

     ruhash = remote_user_hash();
     prepformat = dupsprintf("ST:::%s%c: %s", ruhash,
			     is_secure_request() ? 'S' : 'N', format);

     va_start(ap, format);
     logvprintf(fn, prepformat, ap);
     va_end(ap);

     my_free(prepformat);
}

void write_session_log_line(int status)
{
     char *tmp_str = NULL, *log_format = NULL, *log_line = NULL;

     /* Build a description of the action. */
     tmp_str = get_var_as_string(DICT_SHOPPER, "ACTION");
     if (my_stristr("SERVE;RETURN", tmp_str))
	  set_var(DICT_HAZEL, "LOG_ACTION_DESC", TYPE_STR, dupsprintf("%s %s", tmp_str, get_var_as_string(DICT_SHOPPER, "PAGE")));
     else
	  set_var(DICT_HAZEL, "LOG_ACTION_DESC", TYPE_STR, my_strdup(tmp_str));

     /* Grab other necessary data. */
     set_var(DICT_HAZEL, "LOG_CART_STRING", TYPE_STR,
	     my_strdup(get_selected_products_string()));

     /* The benchmark for this request/session. */
     set_var(DICT_HAZEL, "LOG_CLOCK", TYPE_STR, dupsprintf("%.3f", my_clock()));

     /* The exit status. */
     set_var(DICT_HAZEL, "LOG_STATUS", TYPE_INT, status);

     /* See if we have a log format.  If not, set the default. */
     if (get_var_as_boolean(DICT_HAZEL, "HAM_VERSION"))
	  log_format = get_var_as_string(DICT_CONFIG, "HAM_LOG_FORMAT");
     else
	  log_format = get_var_as_string(DICT_CONFIG, "LOG_FORMAT");

     if (*log_format)
	  ; /* ok */
     else if (get_var_as_boolean(DICT_HAZEL, "HAM_VERSION"))
	  log_format = "\"%HZH_REMOTE_HOST|%HZH_REMOTE_ADDR\" %HZH_HAM_USERNAME <%HZH_HAM_UID> %HZH_LOG_ACTION_DESC (%HZH_LOG_CLOCK seconds; status = %HZH_LOG_STATUS)";
     else
	  log_format = "\"%HZH_REMOTE_HOST|%HZH_REMOTE_ADDR\" %HZE_CLIENT %HZH_LOG_ACTION_DESC [%HZH_LOG_CART_STRING] (%HZH_LOG_CLOCK seconds; status = %HZH_LOG_STATUS)";

     /* HZML-sub it and log it. */
     log_line = render_HZML_String(log_format);
     hzlog("%s", log_line);
     my_free(log_line);
}

void cgidie(char *format, ...)
{
     va_list ap;
     char *fn = NULL, *newoutbuff = NULL;
     Var *tmp = NULL;
     static char *outbuff = NULL;
     static char good_chars[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890_-.%,+=:;()^@ ";

     record_error();

     if (outbuff != NULL) {
	  /* Must sanitize outbuff before public consumption (20070924 meb) */
	  /* newoutbuff = strstripc(outbuff, good_chars); */
	  /* Replace special html characters with html entities (20090421 jfs) */
	  newoutbuff = html_special_chars_encode(outbuff);
	  xprintf("<title>Something's Wrong...</title>\r\n\r\n<body bgcolor=\"white\">\r\n\r\n<hr>\r\n\r\n<blockquote><p>%s</p></blockquote>\r\n\r\n<hr>\r\n", newoutbuff);
	  my_exit(1);
     }

     va_start(ap, format);
     outbuff = dupvsprintf(format, ap);
     va_end(ap);

     /* Must sanitize outbuff before public consumption (20070924 meb) */
     /* newoutbuff = strstripc(outbuff, good_chars); */
     /* Replace special html characters with html entities (20090421 jfs) */
     newoutbuff = html_special_chars_encode(outbuff);

     set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, newoutbuff);

     tmp = get_var(DICT_CONFIG, "CAT_DIR");
     if (tmp == NULL)
	  cgidie("%s", newoutbuff);

     croak_custom_message("FATAL", "error", newoutbuff, TRUE, NULL);

/*      fn = get_template_pathname("error"); */
/*      if (!fn_exists(fn, "r")) */
/* 	  cgidie("%s", outbuff); */
/*      print_template(fn); */
/*      my_free(fn); */

     my_exit(1);
}

/* A copy of cgidie() so I don't have to replace it everywhere just to handle a 404 in a few places (2013-05-09 meb) */
void cgidie404(char *format, ...)
{
     va_list ap;
     char *fn = NULL, *newoutbuff = NULL;
     Var *tmp = NULL;
     static char *outbuff = NULL;
     static char good_chars[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890_-.%,+=:;()^@ ";

     record_error();

     if (outbuff != NULL) {
	  /* Must sanitize outbuff before public consumption (20070924 meb) */
	  /* newoutbuff = strstripc(outbuff, good_chars); */
	  /* Replace special html characters with html entities (20090421 jfs) */
	  newoutbuff = html_special_chars_encode(outbuff);
	  xprintf("<title>Something's Wrong...</title>\r\n\r\n<body bgcolor=\"white\">\r\n\r\n<hr>\r\n\r\n<blockquote><p>%s</p></blockquote>\r\n\r\n<hr>\r\n", newoutbuff);
	  my_exit(1);
     }

     va_start(ap, format);
     outbuff = dupvsprintf(format, ap);
     va_end(ap);

     /* Must sanitize outbuff before public consumption (20070924 meb) */
     /* newoutbuff = strstripc(outbuff, good_chars); */
     /* Replace special html characters with html entities (20090421 jfs) */
     newoutbuff = html_special_chars_encode(outbuff);

     set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, newoutbuff);

     tmp = get_var(DICT_CONFIG, "CAT_DIR");
     if (tmp == NULL)
	  cgidie("%s", newoutbuff);

     /* looks for optional custom/404.html error template */
     croak_custom_message("404", "error", newoutbuff, TRUE, NULL);

/*      fn = get_template_pathname("error"); */
/*      if (!fn_exists(fn, "r")) */
/* 	  cgidie("%s", outbuff); */
/*      print_template(fn); */
/*      my_free(fn); */

     my_exit(1);
}

void cgimsg(char *format, ...)
{
     va_list ap;
     char *fn = NULL;
     char *outbuff = NULL, *newoutbuff = NULL;
     static char good_chars[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890_-.%,+=:;()^@ ";

     va_start(ap, format);
     outbuff = dupvsprintf(format, ap);
     va_end(ap);

     /* Sanitize outbuff */
     /* newoutbuff = strstripc(outbuff, good_chars); */
     /* Replace special html characters with html entities (20090421 jfs) */
     newoutbuff = html_special_chars_encode(outbuff);
     set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, newoutbuff);

     fn = get_template_pathname("message");
     print_template(fn);
     my_free(fn);

     write_client();

     my_exit(0);
}

int get_timeout_seconds(void)
{
     int seconds = 0;

     seconds = get_var_as_integer(DICT_CONFIG, "HAZEL_TIMEOUT", -1);
     if (seconds == -1)
	  seconds = HAZEL_TIMEOUT_DEF;
     else if (seconds < HAZEL_TIMEOUT_MIN)
	  seconds = HAZEL_TIMEOUT_MIN;
     else if (seconds > HAZEL_TIMEOUT_MAX)
	  seconds = HAZEL_TIMEOUT_MAX;

     return seconds;
}

/**************************************************************************/
/* Customization Routines ************************************************ */
/**************************************************************************/

const char *v_cook_custom_message(const char *id, const char *def, bool_t hzml, va_list ap)
{
     char *base = NULL, *working = NULL, *tmp = NULL, *s = NULL, *r = NULL;
     static char msg[MY_MAX_STRING + 1];

     /**
	cook_custom_message("id", "default"[, "search", "replace"]*, NULL)
	Arguments must be NULL-terminated!
     */

     maybe_get_custom_rules();

     base = get_var_as_string(DICT_MESSAGES, id);
     if (!*base)
	  base = (char *) def;


#ifndef BROKEN_VARARGS
     while (1) {
	  s = (char *) va_arg(ap, char *);
	  if (s == NULL)
	       break;

	  r = (char *) va_arg(ap, char *);
	  if (r == NULL)
	       break;

	  if (working == NULL)
	       working = strisub(base, s, r);
	  else {
	       tmp = strisub(working, s, r);
	       my_free(working);
	       working = tmp;
	  }
     }
#endif

     if (hzml) {
	  if (working == NULL)
	       working = hzmlsub(base);
	  else {
	       tmp = hzmlsub(working);
	       my_free(working);
	       working = tmp;
	  }
     }
     strncpy(msg, ((working == NULL) ? base : working), MY_MAX_STRING);
     msg[MY_MAX_STRING] = 0;

     if (working != NULL)
	  my_free(working);

     return msg;
}

const char *cook_custom_message(const char *id, const char *def, bool_t hzml, ...)
{
     va_list ap;
     char *msg = NULL;

     va_start(ap, hzml);
     msg = (char *)v_cook_custom_message(id, def, hzml, ap);
     va_end(ap);

     return msg;
}

void v_print_custom_message(const char *id, const char *def_template, const char *def_fmt, bool_t hzml, va_list ap)
{
     char *ld = NULL, *fn = NULL, *msg = NULL;

     /* Construct a template name with the basename of a canonicalized  */
     /* lowercase `id', an html extension, and a prefix in the `custom' */
     /* subdirectory of the templates path. */
     ld = lowercase(dupsprintf("custom/%s.html", id));
     fn = get_template_pathname(ld);
     my_free(ld);

     /* If the template doesn't exist, use whatever was passed as default, */
     /* which should usually be either `error' or `message'.  If it isn't, */
     /* and that template doesn't exist either, use `message'. */
     if (!fn_exists(fn, "r")) {
	  my_free(fn);
	  fn = get_template_pathname(def_template);

	  if (!fn_exists(fn, "r")) {
	       my_free(fn);
	       fn = get_template_pathname("message");
	  }
     }


     /* Use the arguments passed to fill an `%HZM_MESSAGE' just in case */
     /* the template wants to display it. */
     msg = (char *)v_cook_custom_message(id, def_fmt, hzml, ap);
     set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, my_strdup(msg));
     
     /* Pass the print_HZML_File to print or DIE, cleanup, go home. */
     /* Handle special case if 404 Not Found passed through id */
     if (strsame(id, "404"))
     	     print_HZML_File(404, fn);
     else
     	     print_HZML_File(200, fn);
     my_free(fn);

}

void speak_custom_message(const char *id, const char *def_template, const char *def_fmt, bool_t hzml, ...)
{
     va_list  ap;

     /* Pass to print the message, possibly in a custom template. */
     va_start(ap, hzml);
     v_print_custom_message(id, def_template, def_fmt, hzml, ap);
     va_end(ap);
}

void croak_custom_message(const char *id, const char *def_template, const char *def_fmt, bool_t hzml, ...)
{
     va_list  ap;

     /* Pass to print the message, possibly in a custom template. */
     va_start(ap, hzml);
     v_print_custom_message(id, def_template, def_fmt, hzml, ap);
     va_end(ap);

     /* Then DIE DIE DIE! */
     my_exit(1);
}

/*******************************************************************/
/***** Syntax Checks ***********************************************/
/*******************************************************************/

int invalid_credit_card_date(int exp_month, int exp_year)
{
     int         now_month = 0, now_year = 0;
     time_t      s;
     struct tm  *t;

     if ((exp_month < 0) || (exp_year < 0))
	  return -1;

     s = time(NULL);
     t = localtime(&s);

     now_month = t->tm_mon  + 1;
     now_year  = t->tm_year + 1900;

     if (exp_year < 69)  /* less than the beginning of the epoch */
	  exp_year += 2000;
     else if (exp_year < 100)  /* otherwise... */
	  exp_year += 1900;

     if (exp_year == now_year)
	  return now_month > exp_month ? 1 : 0;
     else
	  return now_year > exp_year;
}

/*
 * Do a Luhn check of the passed in credit card number
 *
 * Return 0 for valid cardnum, not 0 for invalid cardnumber
 */
int invalid_credit_card(char *cardnum)
{
     char *dupcardnum = NULL, *inputcard = NULL;
     int i = 0, j = 0, modnum = 0, sum = 0, ccdigit = 0, gotdigit = 0;
     size_t sl = 0;

     dupcardnum = stralloc(32);

     /* Remove all non-digits from card number. */
     /* Die if non-digits are not spaces, dashes. */
     for (i = 0, j = 0; (j <= 32) && cardnum[i]; ++i) {
	  if (isdigit(cardnum[i])) {
	       dupcardnum[j++]  = cardnum[i];
	       gotdigit        += (cardnum[i] - '0');
	  } else if (!strchr(" -/", cardnum[i])) {
	       my_free(dupcardnum);
	       return -1;
	  }
     }
     dupcardnum[j] = 0;

     /* Fail with -1 if first character is a zero. */
     if (!gotdigit) {
	  my_free(dupcardnum);
	  return -1;
     }

     /* Prefix and Length checks from http://www.beachnet.com/~hstiles/cardtype.html

	Mastercard
	if ((!strbeg(dupcardnum, '51') && !strbeg(dupcardnum, '52') && !strbeg(dupcardnum, '53') &&
		!strbeg(dupcardnum, '54') && !strbeg(dupcardnum, '55') && strlen(dupcardnum) != 16)

	Visa
	|| (!strbeg(dupcardnum, '4') && strlen(dupcardnum) != 16 && strlen(dupcardnum) != 13)

	AMEX
	|| (!strbeg(dupcardnum, '34') && !strbeg(dupcardnum, '37') && strlen(dupcardnum) != 15)

	Discover
	|| (!strbeg(dupcardnum, '6011') && strlen(dupcardnum) != 16)

	Diners Club / Carte Blanche
	||

     */

     /* Get mod info using length of CC number */

     modnum = strlen(dupcardnum) % 2;

     /* The LUHN algorythm. */
     /* Stepping thru each char of CC. 'i' holds the position in CC */
     i = 1;
     for (inputcard = dupcardnum; *inputcard; ++i) {

	  /* Get the next CC digit */
	  ccdigit = (*inputcard++) - 48;

	  /***********************************************************
	   * If there are an EVEN number of digits in CC and we're at
	   * an ODD position in CC then multiply this CC digit by 2
	   **********************************************************
	   */
	  if ((modnum == 0) && ((i % 2) != 0))
	       ccdigit *= 2;

	  /***********************************************************
	   * If there are an ODD number of digits in CC and we're at
	   * an EVEN position in CC then multiply this CC digit by 2
	   **********************************************************
	   */
	  if ((modnum != 0) && ((i % 2) == 0))
	       ccdigit *= 2;

	  /* Subtract 9 from this cc digit if it is greater than 9. 
	   * This in effect adds the individual numbers of ccdigit
	   * if greater than 9.
	   */
	  if (ccdigit > 9)
	       ccdigit -= 9;

	  /* Add this cc digit to the sum. */
	  sum += ccdigit;
     }

     /* Fail with -2 if the card number is too short or too long. */
     if (((sl = strlen(dupcardnum)) < 13) || (sl > 16)) {
	  hzdebug("valid luhn; invalid length");
	  my_free(dupcardnum);
	  return -2;
     }

     /* Free the temporary cardspace. */
     my_free(dupcardnum);

     /* Return the result of sum mod 10 */
     return (sum % 10);
}

/*******************************************************************/
/***** System Tasks ************************************************/
/*******************************************************************/

int hazel_sort(const void *a, const void *b, int ascending)
{
    char   *astr, *bstr;
    double  anum,  bnum;

    astr = (char *)a;
    bstr = (char *)b;

    if (ascending) {
	 if ((!astr && !b) || (!*astr && !*bstr))
	      return 0;
	 else if (!*astr)
	      return 1;
	 else if (!*bstr)
	      return -1;
    }

    if (!is_numeric(astr) || !is_numeric(bstr))
	return strcmp(astr, bstr);

    anum = atof(astr);
    bnum = atof(bstr);

    if (anum < bnum)
	return -1;
    else if (bnum > anum)
	return 1;

    return 0;
}

bool_t maybe_nag(void)
{
     char *cid = NULL, *nagfield = NULL;
     int regstatus = 0;

/*   if (is_registered_version() || ((trial_time_left() / 86400) >= 30)) */
     regstatus = is_unregistered_version();
     if (!regstatus)
	  return FALSE;

     if (trial_time_left() > NAG_THRESHOLD)
	  return FALSE;

     cid = (char *)get_client_id();
     if (cid == NULL)
	  return FALSE;

     nagfield = dupsprintf("NAGGED_%s", cid);

	/* 2006-12-05 meb: fields are always uppercase so we have to uppercase the nagfield before doing this check */
     if (get_var_as_boolean(DICT_SHOPPER, UPPERCASE(nagfield))) {
	  my_free(nagfield);
	  return FALSE;
     }

     if (regstatus > 0) {
	  xprintf("<html>\r\n");
	  xprintf("<head><title>Unregistered Hazel</title></head>\r\n");
	  xprintf("<body>\r\n");
	  xprintf("<h1>Unregistered Hazel</h1>\r\n");
	  xprintf("<hr><blockquote>\r\n");
	  xprintf("<p><i>This message will be shown once to each patron of this unregistered version of Netsville's \"Hazel\" catalog system.  Once the shopkeeper has purchased and installed a registered key, this message will no longer be displayed.");
	  xprintf("  Visit the <a href=\"http://hazel.netsville.com/\">Hazel Homepage</a> for more information or to order online, or call <a href=\"http://www.netsville.com/\">Netsville</A> toll free at 1-888-NETSVILLE.  Click <a href=\"%s=return\">this link</a> to enter the catalog.</i></p>\r\n", get_var_as_string(DICT_URL, "ACTION"));
	  xprintf("</blockquote><hr>\r\n</body>\r\n</html>");
     }
     else { /* if (regstatus == -1) */
	  xprintf("<html>\r\n");
	  xprintf("<head><title>Demo Hazel</title></head>\r\n");
	  xprintf("<body>\r\n");
	  xprintf("<h1>Demo Hazel</h1>\r\n");
	  xprintf("<hr><blockquote>\r\n");
	  xprintf("<p><i>This message will be shown once to each patron of this demonstration version of Netsville's \"Hazel\" catalog system.  Visit the <a href=\"http://hazel.netsville.com/\">Hazel Homepage</a> for more information on Hazel.  Click <a href=\"%s=return\">this link</a> to enter the catalog.</i></p>\r\n", get_var_as_string(DICT_URL, "ACTION"));
	  xprintf("</blockquote><hr>\r\n</body>\r\n</html>");
     }

     set_dict_shopper_safe(nagfield, TYPE_NUM, 1);
     my_free(nagfield);

     return TRUE;
}

/*******************************************************************/
/***** Custom System Paths and Template Accessors ******************/
/*******************************************************************/

/*
 * If id is NULL return the full path to the pending orders directory, 
 * else add it plus a .txt extension.
 */
char *Hazel_get_pending_orders_path(const char *id)
{
     char *fn = NULL, *basedir = NULL;

     if (*(fn = get_var_as_string(DICT_CONFIG, "PENDING_DIR")))
	  basedir = my_strdup(fn);
     else
	  basedir = dupsprintf("%s/pending",
                get_var_as_string(DICT_CONFIG, "CAT_DIR"));

     if (!id)
	  return basedir;

     fn = dupsprintf("%s/%s.txt", basedir, id);
     my_free(basedir);

     return fn;
}

/*
 * If id is NULL return the full path to the trash orders directory, 
 * else add the path plus a .txt extension.
 */
char *Hazel_get_trash_orders_path(const char *id)
{
     char *fn = NULL, *basedir = NULL;

     if (*(fn = get_var_as_string(DICT_CONFIG, "TRASH_DIR")))
	  basedir = my_strdup(fn);
     else
	  basedir = dupsprintf("%s/trash", Hazel_get_orders_path(NULL));

     if (!id)
	  return basedir;

     fn = dupsprintf("%s/%s.txt", basedir, id);
     my_free(basedir);

     return fn;
}

/*
 * If id is NULL return the full path to the orders directory,
 * else add the path plus a .txt extension.
 */
char *Hazel_get_orders_path(const char *id)
{
     char *fn = NULL, *basedir = NULL;

     if (*(fn = get_var_as_string(DICT_CONFIG, "ORDERS_DIR")))
	  basedir = my_strdup(fn);
     else
	  basedir = dupsprintf("%s/orders",
                get_var_as_string(DICT_CONFIG, "CAT_DIR"));

     if (!id)
	  return basedir;

     fn = dupsprintf("%s/%s.txt", basedir, id);
     my_free(basedir);

     return fn;
}

/*
 * If id is NULL return the full path to the users directory, 
 * else add the path plus a .txt extension.
 */
char *Hazel_get_users_path(const char *id)
{
     char *fn = NULL, *basedir = NULL;

     if (*(fn = get_var_as_string(DICT_CONFIG, "USERS_DIR")))
	  basedir = my_strdup(fn);
     else
	  basedir = dupsprintf("%s/users",
                get_var_as_string(DICT_CONFIG, "CAT_DIR"));

     if (!id)
	  return basedir;

     fn = dupsprintf("%s/%s.txt", basedir, id);
     my_free(basedir);

     return fn;
}

bool_t accept_template_filename(const char *fn)
{
     char *r = NULL, *ext = NULL;

     if (!fn_safe(fn))
	  return FALSE;

     r = strrchr(fn, '.');
     if (r == NULL)
	  return FALSE;

     r++;

     if (striword("htm;html;txt;hzm;hzml;js", r))
	  return TRUE;

     ext = get_var_as_string(DICT_CONFIG, "ALLOWED_EXTENSIONS");
     if (*ext && striword(ext, r))
	  return TRUE;

     return FALSE;
}

char *get_themed_doc_pathname_or_default(const char *fn)
{
     char *defaulttheme = NULL, *currenttheme = NULL, *themepath = NULL;
     char *docroot = NULL;

     /** First check for the given fn in the given subdir in whatever    **/
     /** theme is currently active. If it does not exist, return either  **/
     /** the pathname in the default theme root (if DEFAULT_THEME is set **/
     /** in hazel.config), or the pathname directly off DOC_DIR.         **/

     docroot = get_var_as_string(DICT_CONFIG, "DOC_DIR");

     currenttheme = (char *)get_theme();
     themepath = dupsprintf("%s/themes/%s/%s", docroot, currenttheme, fn);
     if (fn_exists(themepath, "r"))
	  return themepath;
     my_free(themepath);

     defaulttheme = get_var_as_string(DICT_CONFIG, "DEFAULT_THEME");

     if (*defaulttheme)
	  return dupsprintf("%s/themes/%s/%s", docroot, defaulttheme, fn);
     else
	  return dupsprintf("%s/%s", docroot, fn);
}

char *get_servable_pathname(const char *fn)
{
     Text          *words = NULL;
     TextString    *ts = NULL;
     char          *theme = NULL, *theme_suffix = NULL, *fullpath = NULL;

     if (get_var_as_boolean(DICT_CONFIG, "DOC_DIR_FOLLOWS_THEME")
	 && *(theme = (char *)get_theme())) {
	  char *foundpath = NULL;

	  foundpath = get_themed_doc_pathname_or_default(fn);
	  if (fn_exists(foundpath, "r"))
	       return foundpath;
	  my_free(foundpath);

	  theme_suffix = dupsprintf("themes/%s/", theme);
     } else {
	  theme_suffix = my_strdup("");
     }

     words = to_words(get_var_as_string(DICT_CONFIG, "DOC_DIR"), ';');

     for (ts = words->first; ts; ts = ts->next) {
	  if (fullpath)
	       my_free(fullpath);

	  fullpath = dupsprintf("%s/%s%s", ts->v, theme_suffix, fn);

	  if (fn_exists(fullpath, "r"))
	       break;
     }

     free_text(words);
     my_free(theme_suffix);

     /* Only dup it if its empty. */
     return *fullpath ? fullpath : my_strdup(fullpath);
}

bool_t Hazel_is_customizable_template_id(const char *id)
{
	char *customizables = NULL;

	customizables = get_var_as_string(DICT_CONFIG, "CUSTOM_TEMPLATE_RE");
	if (!*customizables)
		customizables = "^(search/|detail|message|checkout|view)";

	return Hazel_regmatch(id, customizables) ? FALSE : TRUE;
}

char *get_template_pathname(const char *id)
{
     char *tmp_str = NULL, *fmt = NULL, *safeid = NULL;
     char *fn = NULL, *qfn = NULL;

     /** This is a sneaky kludge to bulletproof people from entering   **/
     /** forbidden template name formats (eg. "..") in unlikely areas, **/
     /** such as PAYMENT_METHOD.  Many thanks to Tom Woozle for pointing **/
     /** out that potentially very bad security problem. **/
     if (!fn_safe(id)) {
	  set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, dupsprintf("The page specified by the identifier \"%s\" cannot be served.", id));
	  safeid = "error";
     } else
	  safeid = (char *)id;

     fmt = get_var_as_string(DICT_CONFIG, "TEMPLATE_NAME_FORMAT");
     if (!*fmt)
	  fmt = "%s.html";

     if (!Hazel_is_customizable_template_id(safeid)) {
	  qfn = NULL;
	  /*hzdebug("%s is NOT a customizable template id", safeid);*/
     } else if (!get_var_as_boolean(DICT_HAZEL, "USED_PASSED_TEMPLATE")) {
	  qfn = get_var_as_string(DICT_SHOPPER, "TEMPLATE");
	  /*hzdebug("%s is a customizable template id, using it", safeid);*/
     } else {
	  qfn = NULL;
	  /*hzdebug("%s is a customizable template id, but one has already been used", safeid);*/
     }

     /*hzdebug("usedpassedtemplate=%s; id=\"%s\"; qfn=\"%s\";", get_var_as_boolean(DICT_HAZEL, "USED_PASSED_TEMPLATE") ? "Yes" : "No", id, qfn);*/

     if (striword("error;empty;e204;minorder;message;welcome", safeid)) {
	  /* these are always hardcoded */
	  tmp_str = strsub(fmt, "%s", safeid);
     } else if (stribeg(safeid, "actions/") || stribeg(safeid, "hooks/")) {
	  /* let custom actions get through, dammit! */
	  tmp_str = my_strdup(safeid);
     } else if (!get_var_as_boolean(DICT_CONFIG, "CUSTOM_SEARCH_FAILED") &&
	      strsame(safeid, "search/failed.html")) {
	  /* this one is always hardcoded */
	  tmp_str = my_strdup(safeid);
     } else if (qfn && accept_template_filename(qfn)) {
	  /* passed a template */

	  if (get_var_as_boolean(DICT_CONFIG, "FLAT_PASSED_TEMPLATES"))
	       tmp_str = my_strdup(qfn);
	  else
	       tmp_str = dupsprintf("custom/%s", qfn);

	  set_var(DICT_HAZEL, "USED_PASSED_TEMPLATE", TYPE_INT, 1);
     } else if (striword("view;view_frame;detail;checkout;frameset;receipt;frameset_msie", safeid)) {
	  tmp_str = strsub(fmt, "%s", safeid);
     } else {
	  tmp_str = my_strdup(safeid);  /* hardcoded template */
     }

     fn = get_themed_pathname_or_default("templates", tmp_str);
/*      root = get_theme_root(); */
/*      fn = dupsprintf("%s/templates/%s", root, tmp_str); */
/*      my_free(root); */
     my_free(tmp_str);

     /** XXX: Should probably `unset' qfn here, or otherwise note that the
      ** passed `template' has already been used, else we have slurps with 
      ** Template attribute looking for that same template. **/

     return fn;
}

char *get_rules_pathname(const char *id)
{
/*      char          *fn, *root; */

/*      root = get_theme_root(); */
/*      fn = dupsprintf("%s/rules/%s", root, id); */
/*      my_free(root); */
/*      return fn */
     
     return get_themed_pathname_or_default("rules", id);
}

char *get_loops_pathname(const char *id)
{
/*      char          *fn, *root; */

/*      root = get_theme_root(); */
/*      fn = dupsprintf("%s/loops/%s", root, id); */
/*      my_free(root); */
/*      return fn; */

     return get_themed_pathname_or_default("loops", id);
}

char *get_payment_methods_file_pathname(void)
{
     char *fn = NULL;

     fn = get_var_as_string(DICT_CONFIG, "PAYMENT_METHODS_FILE");
     if (!*fn)
	  fn = "payment_methods.txt";

     return get_themed_pathname_or_default("loops", fn);
}

char *get_credit_types_file_pathname(void)
{
     char *fn = NULL;

     fn = get_var_as_string(DICT_CONFIG, "CREDIT_TYPES_FILE");
     if (!*fn)
	  fn = "credit_types.txt";

     return get_themed_pathname_or_default("loops", fn);
}

char *get_shipping_methods_file_pathname(void)
{
     char *fn = NULL;

     fn = get_var_as_string(DICT_CONFIG, "SHIPPING_METHODS_FILE");
     if (!*fn)
	  fn = "ship_methods.txt";

     return get_themed_pathname_or_default("loops", fn);
}

char *get_states_file_pathname(void)
{
     char *fn = NULL;

     fn = get_var_as_string(DICT_CONFIG, "STATES_FILE");
     if (!*fn)
	  fn = "states.txt";

     return get_themed_pathname_or_default("loops", fn);
}

char *get_countries_file_pathname(void)
{
     char *fn = NULL;

     fn = get_var_as_string(DICT_CONFIG, "COUNTRIES_FILE");
     if (!*fn)
	  fn = "countries.txt";

     return get_themed_pathname_or_default("loops", fn);
}

char  *get_options_file_pathname(void)
{
     char *fn = NULL;

     fn = get_var_as_string(DICT_CONFIG, "OPTIONS_FILE");
     if (!*fn)
	  fn = "options.txt";
/*
     char *pn;
     char *root;
     root = get_theme_root();
     pn = dupsprintf("%s/%s", root, fn);
     my_free(root);
     return pn;
*/
     return get_themed_pathname_or_default("", fn);
}

char  *get_products_file_pathname(void)
{
     char  *fn = NULL, *root = NULL, *pn = NULL;

     fn = get_var_as_string(DICT_CONFIG, "PRODUCTS_FILE");
     if (!*fn)
	  fn = "products.txt";

     root = get_theme_root();
     pn = dupsprintf("%s/%s", root, fn);
     my_free(root);

     return pn;
}

char  *get_products_file_pathname_readonly(void)
{
     char  *fn = NULL;

     fn = get_var_as_string(DICT_CONFIG, "PRODUCTS_FILE");
     if (!*fn)
	  fn = "products.txt";

     return get_themed_pathname_or_default("", fn);
}

char  *get_themed_pathname_or_default(const char *subdir, const char *fn)
{
     char *defaulttheme = NULL, *themepath = NULL, *catroot = NULL;
     char *subdircopy = NULL;

     /** First check for the given fn in the given subdir in whatever    **/
     /** theme is currently active. If it does not exist, return either  **/
     /** the pathname in the default theme root (if DEFAULT_THEME is set **/
     /** in hazel.config), or the pathname directly off CAT_DIR.         **/

     themepath = get_themed_pathname_only(subdir, fn);
/*      hzdebug("trying %s;", themepath); */
     if (fn_exists(themepath, "r"))
	  return themepath;

     my_free(themepath);

     /* if CAT_DIR ends with a '/' get rid of it */
     catroot = maybe_trim_trailing_char(get_var_as_string(DICT_CONFIG, "CAT_DIR"), '/');

     /* if subdir ends with a '/' get rid of it */
     subdircopy = my_strdup(subdir);
     subdircopy = maybe_trim_trailing_char(subdircopy, '/');

     defaulttheme = get_var_as_string(DICT_CONFIG, "DEFAULT_THEME");

     if (*defaulttheme) {
          if (!*subdir)
                themepath = dupsprintf("%s/themes/%s/%s", catroot, defaulttheme, fn);
          else
	        themepath = dupsprintf("%s/themes/%s/%s/%s", catroot, defaulttheme, subdircopy, fn);
     } else {
          if (!*subdir)
               themepath = dupsprintf("%s/%s", catroot, fn);
          else
	       themepath = dupsprintf("%s/%s/%s", catroot, subdircopy, fn);
     }
     my_free(subdircopy);

     return themepath;
}

char  *get_themed_pathname_only(const char *subdir, const char *fn)
{
     char  *themeroot = NULL, *themepath = NULL, *subdircopy = NULL;

     /* if subdir ends with a '/' get rid of it */
     subdircopy = my_strdup(subdir);
     subdircopy = maybe_trim_trailing_char(subdircopy, '/');

     themeroot = get_theme_root();
     themepath = dupsprintf("%s/%s/%s", themeroot, subdircopy, fn);
     my_free(themeroot);
     my_free(subdircopy);

     return themepath;
}

char  *get_theme_root(void)
{
     char  *catroot = NULL, *lnf = NULL;

     /* A directory containing configuration files appropriate for the */
     /* shopper's prefered "look and feel" code.  This can be used to */
     /* determine which loops, rules and templates directories should be */
     /* used when interacting with the shopper. */

     catroot = get_var_as_string(DICT_CONFIG, "CAT_DIR");
     /* if CAT_DIR ends with a '/' get rid of it */
     catroot = maybe_trim_trailing_char(catroot, '/');

     lnf = (char *)get_theme();
     if (*lnf)
	  return dupsprintf("%s/themes/%s", catroot, lnf);

     return my_strdup(catroot);
}

const char *get_theme(void)
{
     char *lnf = NULL;

     /** Return the currently active theme.  First check for a
	 THEME value passed by the shopper, then use the DEFAULT_THEME
	 config value if it exists.
     */

     lnf = get_var_as_string(DICT_SHOPPER, "THEME");
     if (*lnf)
	  return lnf;

     lnf = get_var_as_string(DICT_CONFIG, "DEFAULT_THEME");
     if (*lnf)
	  return lnf;

     return "";
}


#define MAX_LOOP_CACHE_ENTRIES 10

struct LoopCache {
     char *name;
     Text *text;
};

Text *get_loop_text(char *src)
{
     FILE *fp = NULL;
     char *fn = NULL;
     int   i = 0;
     Text *lines = NULL;
     struct LoopCache *newcached;
     static int nextcache = 0;
     static struct LoopCache *cached[MAX_LOOP_CACHE_ENTRIES];

     /* Check for cached loop text. */
     for (i = 0; i < nextcache; i++) {
	  if (strsame(cached[i]->name, src)) {
/* 	    hzdebug("%s was cached", src); */
	       return cached[i]->text;
	  }
     }

     /* See if the loop even exists. */
     fn = get_loops_pathname(src);
     if (fn_safe(fn) && (fp = fopen(fn, "r"))) {
	  lines = new_text(NULL);
	  fp_slurp_file(fp, lines, '#');
	  fclose(fp);
     }
     my_free(fn);

/* 	    hzdebug("caching %s...", src); */

     if (nextcache <= MAX_LOOP_CACHE_ENTRIES) {
	  /* Cache the result, whether NULL or actual text. */
	  newcached = my_malloc(sizeof(struct LoopCache));
	  newcached->name = my_strdup(src);
	  newcached->text = lines;
	  cached[nextcache++] = newcached;
     } else {
	  hzdebug("MAX_LOOP_CACHE_ENTRIES %d exceeded",
		  MAX_LOOP_CACHE_ENTRIES);
     }

     return lines; /* Return the result. */
}

/*******************************************************************/
/* Registration Information Display                                */
/*******************************************************************/

void actionSHOWREG(void)
{
     Var         *tmp_var;
     char        *version, *compat, *tmp_str, *tmp_str2, *alias, *configfn;
     int          i, j;
     extern char *build_date, *build_time;
     extern char *required_config_fields[];
     char        *cat_path, *cgi_path, *doc_path, *tmp_path;
     char        *plugdata;

     version = get_var_as_string(DICT_HAZEL, "HAZEL_VERSION");
     alias   = get_var_as_string(DICT_HAZEL, "HAZEL_VERSION_NAME");
     compat  = get_var_as_string(DICT_CONFIG, "BACKWARDS_VERSION");

     xprintf("<html>\r\n");
     xprintf("<head><title>%s Registration Information</title></head>\r\n", get_var_as_string(DICT_CONFIG, "STORE_NAME"));
     xprintf("<body bgcolor=\"white\">\r\n\r\n");

     xprintf("<h1>%s</h1>\r\n\r\n", get_var_as_string(DICT_CONFIG, "STORE_NAME"));

     xprintf("<tt><pre>\r\n");

     xprintf("Version:   %s", version);
     if (*alias)
	  xprintf(" (AKA \"%s\")\r\n", alias);
     else
	  xprintf("\r\n");
/*     xprintf(" Serial:  <a href=\"http://www.netsville.com/cgi-bin/getrec.cgi?%s\">%s</a>\r\n", get_var_as_string(DICT_CONFIG, "HAZEL_SERNO"), get_var_as_string(DICT_CONFIG, "HAZEL_SERNO")); */
     xprintf("Serial:    %s\r\n", get_var_as_string(DICT_CONFIG, "HAZEL_SERNO"));
     xprintf("Built:     %s %s", build_date, build_time);
     xprintf(" on %s\r\n", HOSTTYPE);
     xprintf("Notes:    %s\r\n", FEATURES);
     tmp_str = my_strdup(my_uname());
     chrsub(tmp_str, '\t', ' ');
     xprintf("System:    %s\r\n", tmp_str);

     tmp_str  = getenv("SERVER_SOFTWARE");
     tmp_str2 = getenv("SERVER_PROTOCOL");
     if ((tmp_str != NULL) && (tmp_str2 != NULL))
	  xprintf("Server:    %s (%s)\r\n", tmp_str, tmp_str2);

     xprintf("\r\n");

     explain_key_status("Hardgoods:", KEY_HARDGOODS);
     if (registration_failed(REG_ANY))
	  tmp_str = "<em>requires valid Hardgoods key</em>";
     else
	  tmp_str = "<em>included with valid Hardgoods key</em>";

     xprintf("Softgoods: %s\r\n", tmp_str);
     xprintf("Search:    %s\r\n", tmp_str);
     xprintf("Options:   %s\r\n", tmp_str);
/*     explain_key_status("Softgoods:", KEY_SOFTGOODS); */
/*     explain_key_status(" Search:   ", KEY_SEARCH); */
/*     explain_key_status(" Options:  ", KEY_OPTIONS); */

     i = count_products();
     j = product_limit();
     if (j == FULL_PRODUCT_LIMIT)
	  xprintf("\r\nProducts:  %d (no limit)\r\n", i);
     else if (i > j)
	  xprintf("\r\nProducts:  %d/%d *** License Violation! ***\r\n", i, j);
     else
	  xprintf("\r\nProducts:  %d/%d\r\n", i, j);

     xprintf("</pre></tt>\r\n");

     plugdata = poll_plugin_versions();
     xprintf("<h2>Plugins</h2>\r\n<pre>\r\n%s\r\n</pre>", plugdata);
     my_free(plugdata);

     tmp_var = get_var(DICT_CONFIG, "SHOWREG_CONFIG");
     if ((tmp_var == NULL) || var_as_boolean(tmp_var)) {
	  xprintf("\r\n<!--\r\n");

	  configfn = find_existing_config_fn();
	  if (configfn) {
	       xprintf("\r\n");

	       /** Hi, I'm Lazy McHacker! **/
	       if (strpbrk(configfn, "/\\:"))
		    xprintf("hazel.config: %s\r\n", configfn);
	       else
		    xprintf("hazel.config: %s/%s\r\n", my_getcwd(), configfn);
	       my_free(configfn);
	  }


	  xprintf("BACKWARDS_VERSION: \"%s\"\r\n\r\n", compat);
	  xprintf("getcwd(): \"%s\"\r\n", my_getcwd());
	  xprintf("argv[0]:  \"%s\"\r\n",
		  get_var_as_string(DICT_HAZEL, "HAZEL_ARGV0"));
	  xprintf("CGI-URL:  \"%s\"\r\n",
		  get_var_as_string(DICT_CONFIG, "HTTP_CGI_BIN"));
	  xprintf("CGI-URI:  \"%s\"\r\n",
		  get_var_as_string(DICT_CONFIG, "HAZEL_CGI_BIN"));
	  xprintf("Timeout:  %d (%d)\r\n",
		  get_var_as_integer(DICT_CONFIG, "HAZEL_TIMEOUT", -1),
		  get_timeout_seconds());

	  xprintf("\r\n");

	  for (i = 0; required_config_fields[i][0]; i++)
	       xprintf("%-14.14s = \"%s\"\r\n", required_config_fields[i],
		       get_var_as_string(DICT_CONFIG, required_config_fields[i]));

	  cat_path = get_var_as_string(DICT_CONFIG, "CAT_DIR");
	  cgi_path = get_var_as_string(DICT_CONFIG, "CGI_DIR");
	  doc_path = get_var_as_string(DICT_CONFIG, "DOC_DIR");

	  xprintf("\r\n");

	  if (stribeg(cat_path, cgi_path))
	       xprintf("Warning: CAT_DIR under CGI_DIR\r\n");

	  if (stribeg(cat_path, doc_path))
	       xprintf("Warning: CAT_DIR under DOC_DIR\r\n");

	  if (fn_world_writable(cat_path) > 0)
	       xprintf("Warning: CAT_DIR +w\r\n");

	  if (fn_world_execable(cat_path) > 0)
	       xprintf("Warning: CAT_DIR +x\r\n");

	  tmp_path = Hazel_get_users_path(NULL);
	  if (fn_world_writable(tmp_path) > 0)
	       xprintf("Warning: CAT_DIR/users +w\r\n");
	  my_free(tmp_path);

#ifndef WIN32
#ifdef HAVE_GETEUID
	  if (geteuid() != fn_owner(cat_path))
	       xprintf("Warning: Not running as CAT_DIR owner.\r\n");
#endif /** #ifdef  HAVE_GETEUID **/
#endif /** #ifndef WIN32 **/

	  xprintf("\r\n-->\r\n");
     }

     xprintf("\r\n<hr>");
     xprintf("<em><a href=\"http://hazel.netsville.com\">Hazel</a> was born and raised in <a href=\"http://www.netsville.com/\">Netsville</a>.</em>\r\n");
     xprintf("\r\n</body>\r\n\r\n</html>\r\n");
}

void explain_key_status(const char *desc, int type)
{
     char        *msg, *date_str;
     KeyResult   *kr;

     verify_extended_key(type, &kr);

     msg = (char *)describe_key_result(kr);

     if (kr->checked == HZKEY_EXPIRED) {
	  date_str = my_timesub("%m/%d/%Y", &(kr->exp_date), TIMESUB_LOCAL);
	  xprintf("%s %s (since %s)\r\n", desc, msg, date_str);
	  my_free(date_str);
     }
     else if ((kr->checked != HZKEY_OK) || (kr->exp_date == MAGIC_TIME) || (kr->exp_date == DEMO_TIME)) {
	  xprintf("%s %s\r\n", desc, msg);
     }
     else {
	  date_str = my_timesub("%m/%d/%Y", &(kr->exp_date), TIMESUB_LOCAL);
	  xprintf("%s %s (expires %s)\r\n", desc, msg, date_str);
	  my_free(date_str);
     }
}

const char *describe_key_result(KeyResult *result)
{

     switch (result->checked) {
     case HZKEY_INVALID:
	  return "Invalid";
     case HZKEY_EXPIRED:
	  return "Expired";
     case HZKEY_ERROR:
	  return "Corrupt";
     case HZKEY_MISSING:
	  return "Missing";
     case HZKEY_OK:
	  if (result->exp_date == MAGIC_TIME)
	       return "Registered";
	  else if (result->exp_date == DEMO_TIME)
	       return "Demo";
	  else
	       return "Trial";
     }

     return "Unknown??";
}



int is_unregistered_version(void)
{
     KeyResult   *kr;

     verify_extended_key(KEY_HARDGOODS, &kr);
     if (kr->checked == HZKEY_OK) {
	  if (kr->exp_date == MAGIC_TIME)
	       return 0;
	  else if (kr->exp_date == DEMO_TIME)
	       return -1;
     }

     verify_extended_key(KEY_SOFTGOODS, &kr);
     if (kr->checked == HZKEY_OK) {
	  if (kr->exp_date == MAGIC_TIME)
	       return 0;
	  else if (kr->exp_date == DEMO_TIME)
	       return -1;
     }

     verify_extended_key(KEY_SEARCH, &kr);
     if (kr->checked == HZKEY_OK) {
	  if (kr->exp_date == MAGIC_TIME)
	       return 0;
	  else if (kr->exp_date == DEMO_TIME)
	       return -1;
     }

     return 1;
}

time_t trial_time_left(void)
{
     KeyResult   *kr_hard, *kr_soft;

     verify_extended_key(KEY_HARDGOODS, &kr_hard);
     verify_extended_key(KEY_SOFTGOODS, &kr_soft);

     return max(kr_hard->sec_left, kr_soft->sec_left);
}

int product_limit(void)
{
     KeyResult   *kr_hard, *kr_soft, *kr_search;
     int          maxprod;

     /** This is not so great an idea.  If someone simply did a   **/
     /** Hazel-Vset on %HZH_HAM_VERSION to anything, they receive **/
     /** unlimited product access. **/
     if (get_var_as_boolean(DICT_HAZEL, "HAM_VERSION"))
	  return FULL_PRODUCT_LIMIT;

     verify_extended_key(KEY_HARDGOODS, &kr_hard);
     verify_extended_key(KEY_SOFTGOODS, &kr_soft);

     maxprod = max(kr_hard->products, kr_soft->products);

     verify_extended_key(KEY_SEARCH, &kr_search);
     return max(kr_search->products, maxprod);
}

/*******************************************************************/
/* Config Loading and Validation Routines                          */
/*******************************************************************/

char  *fill_config(void)
{
     FILE       *fp;
     char       *excuse = NULL;
     char        buffer[MAX_CONFIG_FILE_LINE_LEN+1];
     ColonBlow   f;

     if (!(fp = fopen(CONFIG_FILENAME, "r")))
	  excuse = find_config(&fp);

     if (excuse)
	  return excuse;

     if (fp) {
	  while (my_fgets(buffer, MAX_CONFIG_FILE_LINE_LEN, fp)) {
	       if (explode_colon(":", '#', buffer, &f))
		    continue;

	       set_var(DICT_CONFIG, f.key, TYPE_STR, my_strdup(f.val));
	  }

	  fclose(fp);
     }

     /* 970127: Mark end of options read from config file */

     set_var(DICT_CONFIG, CONFIG_END_MARKER, TYPE_NULL);
/*     hzerror("var_as_string(DICT_CONFIG) => %s;", var_as_string(DICT_CONFIG)); */

     return NULL;
}

char  *find_existing_config_fn(void)
{
     char  *cfg_env;
     char  *argv0, *path, *last_slash, *r, *prefix, *fn;

     if (fn_exists(CONFIG_FILENAME, "r"))
	  return my_strdup(CONFIG_FILENAME);
  
     cfg_env = (char *)getenv("HAZEL_CONFIG");
     if (cfg_env && *cfg_env && fn_exists(cfg_env, "r"))
	  return my_strdup(cfg_env);

     argv0 = get_var_as_string(DICT_HAZEL, "HAZEL_ARGV0");

     last_slash = strrchr(argv0, '/');
     if (last_slash) {
	  /* hmm maybe this is the full path... */

	  path = strdupuntil(argv0, last_slash);

	  r = strrchr(last_slash+1, '.');
	  if (r)
	       prefix = strdupuntil(last_slash+1, r);
	  else
	       prefix = my_strdup(last_slash+1);
     }
     else {
	  path = my_strdup(".");

	  r = strrchr(argv0, '.');
	  if (r)
	       prefix = strdupuntil(argv0, r);
	  else
	       prefix = my_strdup(argv0);
     }

     fn = dupsprintf("%s/%s.config", path, prefix);
     my_free(path);
     my_free(prefix);

     if (fn_exists(fn, "r"))
	  return fn;

     return NULL;
}

char  *find_config(FILE **fp)
{
     char  *fn, *errmsg, *tmp;

     fn = find_existing_config_fn();
     if (fn) {
	  *fp = fopen(fn, "r");
	  my_free(fn);
	  return NULL;
     }

     errmsg = (char *)record_error();
     tmp = dupsprintf("Hazel could not find her configuration file.  In the best of worlds, it should exist as a readable file named \"hazel.config\" in the same directory as your Hazel CGI.  Check to make sure it is there. If hazel.config exists in the same directory as your Hazel CGI and is readable, then your server probably does not set her \"current working directory\".  Right now, Hazel thinks she is in \"%s\". The easy solution is to move your hazel.config file to that directory.  However, you should consult your web server documentation (or your ISP) to find out if your server has an option to set a CGI working directory to its location.", errmsg, my_getcwd());
     return tmp;
}

void validate_config(void)
{
     int            i;
     char          *tmp_str;
     extern char   *required_config_fields[];

     /* Check for required fields. */
     for (i = 0; required_config_fields[i][0]; i++) {
	  if (get_var(DICT_CONFIG, required_config_fields[i]) == NULL)
	       cgidie("Your config file is missing its %s field. Please enter it with the appropriate value.", required_config_fields[i]);
     }

     /* Set the HZML_Tag_Chars. Default defined in hazel.c. */
     tmp_str = get_var_as_string(DICT_CONFIG, "HZML_TAG_CHARS");
     if (strlen(tmp_str) == 2) {
	  HZML_Tag_Open = tmp_str[0];
	  HZML_Tag_Close = tmp_str[1];
     }

     /* Canonicalize slashes in the various paths. */
     chrsub(get_var_as_string(DICT_CONFIG, "CAT_DIR"), '\\', '/');
     chrsub(get_var_as_string(DICT_CONFIG, "CGI_DIR"), '\\', '/');
     chrsub(get_var_as_string(DICT_CONFIG, "DOC_DIR"), '\\', '/');
     chrsub(get_var_as_string(DICT_CONFIG, "MAIL_PATH"), '\\', '/');

     /* Squeeze the spaces in e-mail addresses into a single comma. */
     set_var(DICT_CONFIG, "ORDER_RECIPIENTS", TYPE_STR, chrsqz(get_var_as_string(DICT_CONFIG, "ORDER_RECIPIENTS"), ' ', ','));
     set_var(DICT_CONFIG, "STORE_EMAIL", TYPE_STR, chrsqz(get_var_as_string(DICT_CONFIG, "STORE_EMAIL"), ' ', ','));

     /* Set REMEMBER_HOSTS to a default of 1 if unset. */
     if (get_var(DICT_CONFIG, "REMEMBER_HOSTS") == NULL)
	  set_var(DICT_CONFIG, "REMEMBER_HOSTS", TYPE_NUM, 1);

     /* Make sure Hazel's name contains "hazel". */
     if (!my_stristr(get_var_as_string(DICT_CONFIG, "HAZEL_NAME"), "hazel"))
	  cgidie("%s", BAD_NAME_MSG);

     /* Setup all Hazel's URL settings. */
     initialize_url();
}


void initialize_url(void)
{
     char  *tmp_str, *uri, *r, *third_slash = NULL;
     char  *cgi_nonsecure;

     /* Strip off trailing slashes in URL.  While the extra slashes */
     /* usually don't matter, we might as well make it clean. */
     trimr(get_var_as_string(DICT_CONFIG, "HTTP_CGI_BIN"), '/');
     trimr(get_var_as_string(DICT_CONFIG, "HTTPS_CGI_BIN"), '/');
     trimr(get_var_as_string(DICT_CONFIG, "HTTP_DOC_ROOT"), '/');
     trimr(get_var_as_string(DICT_CONFIG, "HTTPS_DOC_ROOT"), '/');

     /* If HTTPS_ALWAYS is true, the merchant wants the catalog to be */
     /* served through their secure server at all times.  In this case, */
     /* HTTPS_ENABLED (just in case), and also HTTP_DOC_ROOT and */
     /* HTTP_CGI_BIN to their secure counterparts, as a convenience. */
     if (get_var_as_boolean(DICT_CONFIG, "HTTPS_ALWAYS")) {
	  set_var(DICT_CONFIG, "HTTPS_ENABLED", TYPE_INT, 1);

	  set_var(DICT_CONFIG, "HTTP_DOC_ROOT", TYPE_STR,
		  my_strdup(get_var_as_string(DICT_CONFIG, "HTTPS_DOC_ROOT")));
	  set_var(DICT_CONFIG, "HTTP_CGI_BIN", TYPE_STR,
		  my_strdup(get_var_as_string(DICT_CONFIG, "HTTPS_CGI_BIN")));
     }


     /* If HTTPS_ENABLED, make sure the merchant has also set the HTTPS */
     /* URL fields in his config file. */
     if (get_var_as_boolean(DICT_CONFIG, "HTTPS_ENABLED")) {
	  if (!get_var_as_string(DICT_CONFIG, "HTTPS_CGI_BIN"))
	       cgidie("<KBD>HTTPS_ENABLED</KBD> is set true in the <B><TT>hazel.config</TT></B> file, but the <KBD>HTTPS_CGI_BIN</KBD> field is missing or empty.  Please set it to the URL of Hazel's CGI files on your secure server, or set <KBD>HTTPS_ENABLED</KBD> to '0' to disable HTTPS.");
	  else if (!get_var_as_boolean(DICT_CONFIG, "HTTPS_DOC_ROOT"))
	       cgidie("<KBD>HTTPS_ENABLED</KBD> is set true in the <B><TT>hazel.config</TT></B> file, but the <KBD>HTTPS_DOC_ROOT</KBD> field is missing or empty.  Please set it to the URL of Hazel's documents on your secure server, or set <KBD>HTTPS_ENABLED</KBD> to '0' to disable HTTPS.");
     }


     populate_url_namespace();


     /* Derive HAZEL_CGI_BIN if it isn't explicitly given.  It is used */
     /* primarily to determine where Hazel should insert a client field */
     /* into served pages containing CGI links to Hazel. */
     cgi_nonsecure = get_var_as_string(DICT_URL, "MAIN_NONSECURE");
     tmp_str = get_var_as_string(DICT_CONFIG, "HAZEL_CGI_BIN");
     if (*tmp_str) {
	  uri = my_strdup(tmp_str);
	  uri = trimr(uri, '/');
     } else {
	  if ((r = strstr(cgi_nonsecure, "://")) == NULL)
	       uri = my_strdup("");
	  else if ((third_slash = strchr(r+3, '/')) == NULL)
	       uri = my_strdup("");
	  else
	       uri = my_strdup(third_slash);
     }
     set_var(DICT_CONFIG, "HAZEL_CGI_BIN", TYPE_STR, uri);
}

/*******************************************************************/
/* Key Verification Routines                                       */
/*******************************************************************/

char  *registration_failed(int type)
{
     KeyResult  *kr;
     char       *hard_fail = "", *soft_fail = "";

/**
   Check one of the basic forms of catalog registration.

   REG_ANY        - Required to get past main().
   REG_CHECKOUT   - Required to go through any checkout action.
   REG_HARDGOODS  - Required for shipping miscellany.
   REG_SOFTGOODS  - Required for softgoods operation.

   Return a new string describing why the registration failed (suitable for cgidie) or NULL if the registration exists.
*/

     if (!verify_hardgoods_key(&kr))
	  hard_fail = (char *)describe_key_result(kr);

     if (!verify_softgoods_key(&kr))
	  soft_fail = (char *)describe_key_result(kr);

/*      hzdebug("hard_fail=\"%s\"; soft_fail=\"%s\";", hard_fail, soft_fail); */

     switch (type) {
     case REG_HARDGOODS:
	  return (*hard_fail) ? dupsprintf("The hardgoods key for this catalog is invalid (%s).", hard_fail) : NULL;
     case REG_SOFTGOODS:
	  return (*soft_fail) ? dupsprintf("The softgoods key for this catalog is invalid (%s).", soft_fail) : NULL;
     case REG_CHECKOUT:
	  if (*hard_fail && *soft_fail)
	       return dupsprintf("In order to perform the functions of an online store, Hazel requires a valid hardgoods (\"%s\") or softgoods (\"%s\") key.  Contact Netsville at 1-888-NETSVILLE for information on ordering one.", hard_fail, soft_fail);
	  break;
     case REG_ANY:
	  if (*hard_fail && *soft_fail)
	       return dupsprintf("In order to function, Hazel requires a valid hardgoods (\"%s\") softgoods (\"%s\") key.  Contact Netsville at 1-888-NETSVILLE for information on ordering one.", hard_fail, soft_fail);
	  break;
     }

     return NULL;
}

/* Don't allow DEMO keys for "features" to be used with registered catalogs. */

int verify_search_key(KeyResult **kr)
{
     int r;

     /** H4 includes search key. */
     r = verify_extended_key(KEY_SEARCH, kr);
     return 1;
}

int verify_options_key(KeyResult **kr)
{
     int r;

     /** H4 includes search key. */
     r = verify_extended_key(KEY_OPTIONS, kr);
     return 1;
}

int verify_extended_key(int type, KeyResult **kr)
{
     static KeyResult *results[8] = { NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL };
     KeyResult        *result;

     result = results[type];
     if (result == NULL) {
	  result = new_key_result(type);
	  inspect_extended_key(result);

	  results[type] = result;
     }

     if (kr != NULL)
	  *kr = result;

/*  debug_key_result(result); */

     return (result->checked >= HZKEY_OK) && (result->sec_left);
}

void inspect_extended_key(KeyResult *result)
{
     char       *serno, *key;

     serno = get_var_as_string(DICT_CONFIG, "HAZEL_SERNO");

     if (*KEY_VERSION_PREFIX) {
	  char  *vkey;

	  vkey = dupsprintf("%s%s", KEY_VERSION_PREFIX, result->field);

	  key = get_var_as_string(DICT_CONFIG, vkey);
	  if (!*key)
	       key = get_var_as_string(DICT_CONFIG, result->field);

	  my_free(vkey);
     }
     else
	  key = get_var_as_string(DICT_CONFIG, result->field);

     inspect_any_key(serno, key, result);
}


void inspect_any_key(const char *serno, const char *key, KeyResult *result)
{
     char       *p, *r;
     char        bitchar;
     int         multiple;

     if (!*key) {
	  result->checked = HZKEY_MISSING;
	  return;
     }

     /* original hazel key was 19 characters */
     /* original registered search/options/softgoods keys were 20 characters */

     if (strlen(key) != MY_ENCRYPTED_LENGTH) {
	  result->checked = HZKEY_ERROR;
	  return;
     }

     result->decrypted = my_decrypt_string(key, result->seed);

     /* if decrypted string begins with DEMO, it's a demo */
     /* decrypted+11 begins the serial number */
     /* between is padded with seed[0], the first slot */
     /* contains seed[x] where x * 5 is the product limit */

     /* convert non-digits to zeroes.  obfuscation rules!!! */

     if (result->decrypted == NULL) {
	  result->checked = HZKEY_ERROR;
	  return;
     }

     if (strlen(result->decrypted) != 21) {
	  result->checked = HZKEY_ERROR;
	  return;
     }

     for (p = result->decrypted+11; *p; p++)
	  if (!isdigit(*p))
	       *p = '0';

     if (!strsame(serno, result->decrypted + 11)) {
	  result->checked = HZKEY_INVALID;
	  return;
     }

     bitchar  = result->decrypted[10];

     if (strbeg(result->decrypted, "DEMO")) {
/*     bitchar  = result->decrypted[4]; */
	  multiple = DEMO_PRODUCT_LIMIT;
	  result->exp_date = MAGIC_TIME - 1; /* just less than registered */
     }
     else {
	  multiple = BASE_PRODUCT_LIMIT;
	  result->decrypted[10] = MY_NULL_CHAR;
	  result->exp_date      = atoi(result->decrypted);
	  result->decrypted[10] = bitchar;
     }

     result->sec_left = result->exp_date - time(NULL);

     if (result->sec_left < 1)
	  result->checked = HZKEY_EXPIRED;
     else
	  result->checked = HZKEY_OK;

     /*  hzerror("bitchar == '%c';", bitchar);  */

     if (bitchar == INDEX_CRYPT_SEED[0])
	  result->products = multiple;
     else if (bitchar == INDEX_CRYPT_SEED[1])
	  result->products = FULL_PRODUCT_LIMIT;
     else if ((r = strchr(INDEX_CRYPT_SEED, bitchar)))
	  result->products = ((r - INDEX_CRYPT_SEED) - 1) * multiple;
     else
	  result->products = multiple;

     return;
}

/*******************************************************************/
/***** The KeyResult Structure *************************************/          
/*******************************************************************/     

KeyResult *new_key_result(int type)
{
     char           *field, *seed3;
     KeyResult      *kr;

     switch (type) {
     case KEY_HARDGOODS_H3:
	  field  = "H3_HARDGOODS_KEY";
	  seed3  = H3_HARDGOODS_CRYPT_SEED;
	  break;
     case KEY_SOFTGOODS_H3:
	  field  = "H3_SOFTGOODS_KEY";
	  seed3  = H3_SOFTGOODS_CRYPT_SEED;
	  break;
     case KEY_HARDGOODS:
	  field  = "HARDGOODS_KEY";
	  seed3  = HARDGOODS_CRYPT_SEED;
	  break;
     case KEY_SOFTGOODS:
	  field  = "SOFTGOODS_KEY";
	  seed3  = SOFTGOODS_CRYPT_SEED;
	  break;
     case KEY_SEARCH:
	  field  = "SEARCH_KEY";
	  seed3  = SEARCH_CRYPT_SEED;
	  break;
     case KEY_OPTIONS:
	  field  = "OPTIONS_KEY";
	  seed3  = OPTIONS_CRYPT_SEED;
	  break;
     case KEY_PLUGIN:
	  field  = "PLUGIN_KEY";
	  seed3  = HAZEL_PLUGIN_SEED;
	  break;
     default:
	  return NULL;
     }

     kr = my_malloc(sizeof(KeyResult));

     kr->type      = type;
     kr->checked   = HZKEY_UNCHECKED;

     kr->field     = field;
     kr->seed      = seed3;

     kr->msg       = NULL;
     kr->decrypted = NULL;

     kr->sec_left  = 0;
     kr->exp_date  = 0;
     kr->products  = BASE_PRODUCT_LIMIT;

     return kr;
}

void free_key_result(KeyResult *kr)
{
     if (kr == NULL)
	  return;

     if (kr->msg != NULL)
	  my_free(kr->msg);

     if (kr->decrypted != NULL)
	  my_free(kr->decrypted);

     my_free(kr);
}

/* int debug_key_result(KeyResult *kr) {  hzerror("%s", kr->seed);  hzerror(" \"%s\" <%d>", kr->field, kr->type);  hzerror("kr->msg: \"%s\"", kr->msg);  hzerror("kr->decrypted: \"%s\"", kr->decrypted);  hzerror("kr->checked: %d (%d, %d seconds left, %d products)", kr->checked, kr->exp_date, kr->sec_left, kr->products);  return 0; } */

/*******************************************************************/
/* API Interpretation Routines                                     */
/*******************************************************************/

int run_user_script(const char *script_name, const char *argstr, Text *input, Text *output)
{
     char        *cgi_root, *fn, *cid, *cmdline;
     int          result;

     /* run_user_script("script_name", "cmdline-args", {input}, {output}) */

     /* Run the given script, assumed to be in the CGI_DIR. */
     /* First argument to script will always be the client-id. */
     /* If no extra cmdline-args, send empty string "" --not NULL! */
     /* Return 0 if the script was successfully executed.   */

     if (!script_name || !fn_safe(script_name)) {
          hzdebug("script name not passed in or not a safe script name %s", script_name);
	  return -1;
     }

     cgi_root = get_var_as_string(DICT_CONFIG, "CGI_DIR");
     fn       = dupsprintf("%s/%s", cgi_root, script_name);

     if (!fn_exists(fn, "r")) {
          hzdebug("script not found or cannot read script %s", fn);
	  return 1;
     }

     cid = (char *)get_client_id();
     if (cid)
	  cmdline = dupsprintf("%s '%s'%s%s", fn, cid,
	       argstr ? " " : "", argstr);
     else
	  cmdline = dupsprintf("%s%s%s", fn, argstr ? " " : "", argstr);

     write_script_data(1);
     result = my_run_command(cmdline, input, output, FALSE);
     write_script_data(0);

     return result;
}

void interpret_api_script_output(Text *output)
{
     TextString  *ts = NULL;
     ColonBlow    cb;
     bool_t       is_action = FALSE, logapi = FALSE, cfgapi = FALSE;
     bool_t       dieapi = FALSE;
     char        *tmp_str = NULL, *header = NULL, *r = NULL;
     Var         *root = NULL, *tmproot = NULL, *prodroot = NULL;

     /* A Hazel API script's output is interpreted as follows.

     !DIE:msg        # cgidie with the given 'msg'.
     !MSG:msg        # quit with the given 'msg' in the message template.
     !LOG:msg        # hzerror with the given 'msg'.

     !CROAK:custom-code
     !WHINE:custom-code

     The above will display a template in hazel-cat/templates/custom
     with the given basename if it exists, else display either the
     error (CROAK) or message (WHINE) template with the custom.rules
     message keyed to the given custom-code.  WHINE saves user data
     before dying; CROAK does not.

     %HZx_y:z

     Set value `Y' in HZML token root `X' to string value `Z'.

     %HZI_y:z

     A line beginning with `%HZI_' is interpreted exactly as a
     products file line without that prepension.  It will either
     create or modify an existing product record.

     %HZQ_y:z

     Set the quantity of item `Y' to `Z'.  This should _only_
     be used in hooks such as MY_FILTER_CART.  It could otherwise
     result in incorrect order totals.

     Any non-zero return value signals failure; all output will
     be ignored.
     */

     logapi = get_var_as_boolean(DICT_CONFIG, "API_LOG");
     cfgapi = get_var_as_boolean(DICT_CONFIG, "API_CONFIG");

     tmp_str = get_var_as_string(DICT_SHOPPER, "ACTION");
     if (*tmp_str && (
	     strisame(tmp_str, "CONFIRM") || strisame(tmp_str, "FINISH") ||
	     striword(get_var_as_string(DICT_CONFIG, "API_DIE_ACTIONS"), tmp_str)))
	      dieapi = TRUE;
     else
	      dieapi = FALSE;

     for (ts = output->first; ts != NULL; ts = ts->next) {
	      tmp_str = trim_ws(ts->v);
          
	      if (logapi)
	           hzdebug("> \"%s\"", tmp_str);
          
	      if ((*tmp_str == '[') && (r = strrchr(tmp_str, ']'))) {
	           header    = strdupuntil(tmp_str + 1, r);
          
	           is_action = FALSE;
	           root      = NULL;
          
	           if (strisame(header, "ACTION"))
	                is_action = TRUE;
	           else if (strisame(header, "QUERY"))
	                root = DICT_SHOPPER;
	           else if (strisame(header, "NOTES"))
	                root = DICT_NOTES;
	           else if (strisame(header, "TOTALS"))
	                root = DICT_TOTALS;
	           else if (cfgapi && strisame(header, "CONFIG"))
	                root = DICT_CONFIG;
          
	           my_free(header);
	      } else if (explode_colon(":", 0, tmp_str, &cb)) {
	           ; /* no parsed pairs */
	      } else if (is_action) {
	           if (dieapi && strisame(cb.key, "DIE")) {
	                cgidie("%s", cb.val);      /* KABLOOIE */
	           } else if (dieapi && strisame(cb.key, "CROAK")) {
	                croak_custom_message(cb.val, "error", "", FALSE, NULL);
	           } else if (dieapi && strisame(cb.key, "WHINE")) {
	                write_client();
	                croak_custom_message(cb.val, "message", "", FALSE, NULL);
	           } else if (strisame(cb.key, "LOG")) {
	                hzlog("%s", cb.val);
	           }
	      } else if (cb.key[0] == '!') {
	           if (dieapi && strisame(cb.key+1, "DIE")) {
	                cgidie("%s", cb.val);      /* KABLOOIE */
	           } else if (dieapi && strisame(cb.key+1, "MSG")) {
	                cgimsg("%s", cb.val);      /* kablooie */
	           } else if (dieapi && strisame(cb.key+1, "CROAK")) {
	                croak_custom_message(cb.val, "error", "", FALSE, NULL);
	           } else if (dieapi && strisame(cb.key+1, "WHINE")) {
	                write_client();
	                croak_custom_message(cb.val, "message", "", FALSE, NULL);
	           } else if (strisame(cb.key+1, "LOG")) {
	                hzlog("%s", cb.val);
	           }
	      } else if ((cb.key[0] != '%') || (strlen(cb.key) < 6) || (cb.key[4] != '_')) {
	           if (root)
	            set_var(root, cb.key, TYPE_STR, unescape_nl(my_strdup(cb.val)));
	      } else if (strisame(cb.key, "%HZM_NOTE") || strisame(cb.key, "%HZH_NOTE")) {
	           set_var(DICT_NOTES, NULL, TYPE_STR, unescape_nl(my_strdup(cb.val)));
	      } else if (stribeg(cb.key, "%HZI_")) {
	           if (strisame(cb.key + 5, "SKUID")) 
	                prodroot = new_or_existing_product(cb.val);
	           else if (prodroot != NULL)
	                set_var(prodroot, cb.key + 5, TYPE_STR, my_strdup(cb.val));
	      } else if (stribeg(cb.key, "%HZQ_")) {
	           set_selected_quantity(cb.key + 5, atoi(cb.val));
	      } else if (stribeg(cb.key, "%HZ")) {
	           switch (cb.key[3]) {
	           case 'E': /* Fall through */
	           case 'e':
	                tmproot = DICT_SHOPPER;
	                break;
	           case 'H': /* Fall through */
	           case 'h':
	                tmproot = DICT_HAZEL;
	                break;
	           case 'V': /* Fall through */
	           case 'v':
	                tmproot = DICT_VARIABLES;
	                break;
	           case 'T': /* Fall through */
	           case 't':
	                tmproot = DICT_TOTALS;
	                break;
	           case 'M': /* Fall through */
	           case 'm':
	                tmproot = cfgapi ? DICT_CONFIG : NULL;
	                break;
	           default:
	                tmproot = NULL;
	                break;
	           }
          
	           if (tmproot != NULL)
	                set_var(tmproot, cb.key+5, TYPE_STR, unescape_nl(my_strdup(cb.val)));
	      }
     }

     return;
}

int do_api_script(const char *script_name)
{
     Text        *output = NULL;
     int          result = 0;

     /** Run the given script_name in CGI_DIR and interpret its output
	 as a Hazel API script.
     **/

     /** But first, check to make sure we have not already run this script
         for this session. We also unset the script_name var if we don't
         get an expected result from run_user_script() -- meb (20060501)
     **/
     if (get_var_as_boolean(DICT_HAZEL, script_name)) return 0;

     output = new_text(NULL);

     result = run_user_script(script_name, "", NULL, output);
     if (!result)
	  interpret_api_script_output(output);
     else
          set_var(DICT_HAZEL, script_name, TYPE_INT, 0);

     free_text(output);

     return result;
}

void write_script_data(int mode) {
     Var     *p = NULL, *i = NULL;
     FILE    *fp;
     char    *cid, *fn, *pstr, *tmp, *udir;
     bool_t   basic_options = TRUE, masked_credit = FALSE, frank = TRUE;

     cid = (char *)get_client_id();
     if (cid == NULL)
	  return;

     /** If we be "frank", write all field values, even credit info. */
     frank = get_var_as_boolean(DICT_CONFIG, "API_FRANK");

     udir = Hazel_get_users_path(NULL);
     fn = dupsprintf("%s/data%s.txt", udir, cid);
     my_free(udir);

     if (!mode) {
	  fn_delete(fn);
     my_free(fn);

	return;
     }

     if ((fp = fopen(fn, "w")) == NULL)
	  cgidie("Failed to open script data file (%s) for writing.", fn);

     my_free(fn);

     /* ----- Write miscellaneous %HZM data. ----- */

     fprintf(fp, "\r\n%s\r\n", DICT_CONFIG->name);

     for (p = DICT_CONFIG->next; p != NULL; p = p->next) {
	  if (basic_options) {
	       if (strsame(p->name, CONFIG_END_MARKER))
		    basic_options = FALSE;

	       continue;
	  } else if (!frank && (!masked_credit) && 
	       (strsame(p->name, "CREDIT_INFO") || strsame(p->name, "PAYMENT_INFO"))) {
	       masked_credit = TRUE;
	       continue;
	  }

	  pstr = var_as_string(p);
	  if (var_type(p) == TYPE_STR) {
	       tmp = my_strdup(pstr);
	       fprintf(fp, "%s:%s\r\n", p->name, escape_nl(tmp));
	       my_free(tmp);
	  } else {
	       fprintf(fp, "%s:%s\r\n", p->name, pstr);
	  }
     }

     /* ----- Write user/query data. ----- */
     fprintf(fp, "\r\n%s\r\n", DICT_SHOPPER->name);

     for (p = DICT_SHOPPER->next; p != NULL; p = p->next) {
	  if (!frank && !strstr("ACTION|ITEM|TEMPLATE", p->name) && !field_rules_save_field(p->name))
		continue;

	  pstr = var_as_string(p);
	  if (var_type(p) == TYPE_STR) {
	       tmp = my_strdup(pstr);
	       fprintf(fp, "%s:%s\r\n", p->name, escape_nl(tmp));
	       my_free(tmp);
	  } else {
	       fprintf(fp, "%s:%s\r\n", p->name, pstr);
	  }
     }

     /* ----- Write selected items, totals, and notes. ----- */

     write_script_var(fp, DICT_SELECTED);
     write_script_var(fp, DICT_TOTALS);
     write_script_var(fp, DICT_NOTES);
     write_script_var(fp, DICT_HAZEL);
     write_script_var(fp, DICT_VARIABLES);

     /* ----- Write product information. ----- */

     for (i = DICT_PRODUCTS->next; i != NULL; i = i->next) {
	if (var_type(i) != TYPE_VAR)
	    continue;

	p = var_as_var(i);

	fprintf(fp, "\r\n[SKUID_%s]\r\n", i->name);

	for (p = p->next; p != NULL; p = p->next) {
	    pstr = var_as_string(p);
	    if (var_type(p) == TYPE_STR) {
		tmp = my_strdup(pstr);
		fprintf(fp, "%s:%s\r\n", p->name, escape_nl(tmp));
		my_free(tmp);
	    } else {
		fprintf(fp, "%s:%s\r\n", p->name, pstr);
	    }
	}
     }

     fclose(fp);
}

void write_script_var(FILE *fp, Var *p)
{
    char *pstr = NULL, *tmp = NULL;

    fprintf(fp, "\r\n%s\r\n", p->name);

    for (p = p->next; p != NULL; p = p->next) {

	pstr = var_as_string(p);
	if (var_type(p) == TYPE_STR) {
	    tmp = my_strdup(pstr);
	    fprintf(fp, "%s:%s\r\n", p->name, escape_nl(tmp));
	    my_free(tmp);
	}
	else {
	    fprintf(fp, "%s:%s\r\n", p->name, pstr);
	}
    }
}


/********************************************************************/
/***** Purging User Files *******************************************/
/********************************************************************/

int get_order_reap_threshold(void)
{
     int age;

     age = get_var_as_integer(DICT_CONFIG, "ORDER_FILE_AGE", -1);
     if (age < 1)
	  age  = -1;
     else if (age < 1800)
	  age *= 86400;
     else
	  ; /* age is expressed in seconds */

     return age;
}

int get_pending_order_reap_threshold(void)
{
     int age;

     age = get_var_as_integer(DICT_CONFIG, "PENDING_ORDER_FILE_AGE", -1);
     if (age < 1)
	  age  = 86400 * 7;
     else if (age < 1800)
	  age *= 86400;
     else
	  ; /* age is expressed in seconds */

     return age;
}

int get_user_reap_threshold(void)
{
     int age;

     age = get_var_as_integer(DICT_CONFIG, "USER_FILE_AGE", -1);
     if (age < 1)
	  age  = 86400;
     else if (age < 1800)
	  age *= 86400;
     else
	  ; /* age is expressed in seconds */

     if (!get_var_as_boolean(DICT_CONFIG, "DEMAX_USER_FILE_AGE"))
	  age = min(age, MAX_USER_REAP_THRESHOLD);

     return age;
}

int purge_user_files(void)
{
        Var *parms;
        int total_nuked = 0;

        /* See if a plugin will handle this, otherwise, do it the old-fashioned way */
        /* You need to return how many "user files" or more likely, sessions you've */
        /* purged. "total_nuked" is returned below outside of this if-else          */
        parms = create_var(NULL, "TOTAL_NUKED", create_value(TYPE_INT, total_nuked), NULL);

        if (poll_plugins("plugin_purge_user_files", parms) == PLUGIN_HANDLED) {
                /* was plugin-handled, set number of sessions purged */
                total_nuked = get_var_as_integer(parms, "TOTAL_NUKED", 0);
        } else {
                time_t         age, mdate, last_mod;
                char          *fn, *user_dir;
                Text          *contents;
                TextString    *ts;

                user_dir = Hazel_get_users_path(NULL);

                age = get_user_reap_threshold();

                mdate = time(NULL) - age;

                contents = fn_ls(user_dir);
                if (!contents) {
                        cgidie("Failed to open user directory (%s) for maintenance.", user_dir);
                }

                for (ts = contents->first; ts; ts = ts->next) {
                        if (!strbeg(ts->v, "user") && !strbeg(ts->v, "data"))
                                continue;

                        fn = dupsprintf("%s/%s", user_dir, ts->v);

                        last_mod = fn_lastmod(fn);

                        if ((last_mod > 0) && (last_mod < mdate)) {
                                fn_delete(fn);
                                total_nuked++;
                        }

                        my_free(fn);
                }

                my_free(user_dir);
        }

        return total_nuked;
}

int wipe_cache_files(void)
{
     int            total_nuked = 0;
     char          *fn, *cache_dir;
     Text          *contents;
     TextString    *ts;

     /* TODO: Put cache files in their own (sub)directory? */
     cache_dir = Hazel_get_cache_path();

     contents = fn_ls(cache_dir);
     if (!contents) {
       cgidie("Failed to open user directory (%s) for maintenance.",
            cache_dir);
     }

     for (ts = contents->first; ts; ts = ts->next) {
          if (!strbeg(ts->v, "cache")) continue;
          fn = dupsprintf("%s/%s", cache_dir, ts->v);
          fn_delete(fn);
          my_free(fn);
          total_nuked++;
     }

     my_free(cache_dir);
     return total_nuked;
}

int purge_pending_orders(void)
{
     time_t         mdate, last_mod;
     int            total_nuked = 0;
     char          *fn, *pendir;
     Text          *contents;
     TextString    *ts;

     pendir = Hazel_get_pending_orders_path(NULL);
     mdate = time(NULL) - get_pending_order_reap_threshold();

     contents = fn_ls(pendir);
     if (!contents) {
	  return -1;
     }

     for (ts = contents->first; ts; ts = ts->next) {
	  fn = dupsprintf("%s/%s", pendir, ts->v);

	  last_mod = fn_lastmod(fn);

          if (striend(fn, ".txt") && (last_mod > 0) && (last_mod < mdate)) {
	       fn_delete(fn);
	       total_nuked++;
	  }

	  my_free(fn);
     }

     my_free(pendir);
     return total_nuked;
}

int purge_orders(void)
{
     time_t offset, mdate, last_mod;
     int total_nuked = 0;
     char *fn = NULL, *pendir = NULL;
     Text *contents;
     TextString *ts;

     pendir = Hazel_get_orders_path(NULL);

     offset = get_order_reap_threshold();
     if (offset < 0)
	  return -1;

     mdate = time(NULL) - offset;

     contents = fn_ls(pendir);
     if (!contents) {
	  return -1;
     }

     for (ts = contents->first; ts; ts = ts->next) {
	  fn = dupsprintf("%s/%s", pendir, ts->v);

	  last_mod = fn_lastmod(fn);

          if (striend(fn, ".txt") && (last_mod > 0) && (last_mod < mdate)) {
	       fn_delete(fn);
	       total_nuked++;
	  }

	  my_free(fn);
     }

     my_free(pendir);
     return total_nuked;
}
