
/*******************************************************************/
/***** HAM Users and Policies **************************************/
/*******************************************************************/

#include "ham_auth.h"

#define HAM_MAX_USERNAME_LEN 16
#define HAM_USERNAME_CHARS \
"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"


void HAM_log_action_results(const char *action, List *values)
{
     Value *v = NULL;
     int    i = 0;

     if (!values || !Hazel_list_length(values))
	  return;

     for (i = 0; (v = list_fetch(values, i)); i++)
	  HAM_log_action("%s %s", action, value_as_string(v));

     return;
}

void HAM_log_action(const char *format, ...)
{
     va_list      ap;
     static char *prepformat = NULL;

     if (!get_var_as_boolean(DICT_CONFIG, "HAM_LOG_ACTIONS"))
	  return;

     if (!prepformat)
	  prepformat = dupsprintf("%s <%d> %s", get_var_as_string(DICT_HAZEL, "HAM_USERNAME"),  get_var_as_integer(DICT_HAZEL, "HAM_UID", 0), format);

     va_start(ap, format);
     logvprintf("ham.actions", prepformat, ap);
     va_end(ap);

     return;
}

char *HAM_username_malformed(const char *username)
{
     char  *u2 = NULL;

     if (!username || !*username)
	  return my_strdup("none entered");
     else if (strwhite(username))
	  return my_strdup("contains all spaces");
     else if (strlen(username) >= HAM_MAX_USERNAME_LEN)
	  return dupsprintf("too long (try less than %d characters)",
			    HAM_MAX_USERNAME_LEN);

     for (u2 = (char *)username; *u2; u2++)
	  if (!strchr(HAM_USERNAME_CHARS, *u2))
	       return dupsprintf(
		    "contains invalid character `%c' (use only alphanumerics)",
		    *u2);

     return NULL;
}

int HAM_next_userid(void)
{
     char       *pwfn = NULL;
     int         uid = -1;
     Text       *pwfile = NULL;
     TextString *ts = NULL;

     /** HAM_next_userid()
	 Return the next available userid, 0 if passwd.txt does not exist.
     */

     pwfn = HAM_get_system_pathname("passwd.txt");
     pwfile = read_HZML_File(pwfn);
     my_free(pwfn);

     if (!pwfile)
	  return 0;

     for (ts = pwfile->first; ts; ts = ts->next)
	  uid = atoi(ts->v);

     free_text(pwfile);

     return uid+1;
}

/*
 * HAM_purge_deleted_password_entries()
 * Get rid of any deleted entries still in the passwd file.
 * 
 * Return NULL on success, a freeable error string otherwise.
 */
char *HAM_purge_deleted_passwd_entries(void)
{
     FILE       *fp = NULL, *fp_new = NULL, *fp_bak = NULL;
     char       *fn = NULL, *fn_new = NULL, *fn_bak = NULL, *err = NULL;
     List       *deleteduids = NULL;
     char        buffer[MAX_PRODUCT_FILE_LINE_LEN+1];
     char       *untouched = NULL;
     int         uid = 0;
     HAM_Passwd_Entry  *entry = NULL;

     fn     = HAM_get_system_pathname("passwd.txt");
     fn_new = dupsprintf("%s.new", fn);
     fn_bak = HAM_generate_backup_filename(fn);

     if (!(fp = fopen(fn, "r"))) {
	  err = dupsprintf("failed to open password file %s", fn);
     } else if (!(fp_new = fopen(fn_new, "w"))) {
	  err = dupsprintf("failed to open temporary password file %s", fn_new);
	  fclose(fp);
     } else if (!(fp_bak = fopen(fn_bak, "w"))) {
	  err = dupsprintf("failed to open backup password file %s", fn_bak);
	  fclose(fp);
	  fclose(fp_new);
     }

     if (err) {
	  my_free(fn);
	  my_free(fn_new);
	  my_free(fn_bak);

	  return err;
     }

     deleteduids = new_list(1);

     while (my_fgets(buffer, MAX_PRODUCT_FILE_LINE_LEN, fp)) {
	  untouched = my_strdup(buffer);
	  fputs(untouched, fp_bak);

	  entry = HAM_Passwd_Entry_deserialize(buffer);
	  if (entry) {
	       if (!entry->userid || !entry->password ||
		   !strbeg(entry->password, HAM_USER_DELETED_PREFIX))
		    fputs(untouched, fp_new);
	       else
		    list_append(deleteduids, create_value(TYPE_INT,
							  entry->userid));

	       free_HAM_Passwd_Entry(entry);
	  } else {
	       fputs(untouched, fp_new);
	  }

	  my_free(untouched);
     }

     fclose(fp);
     fclose(fp_new);
     fclose(fp_bak);

     if (!fn_rename(fn_new, fn)) {
	  char  *userhome = NULL;
	  Value *v = NULL;
	  int    i = 0;

	  for (i = 0; (v = list_fetch(deleteduids, i)); i++) {
	       uid = value_as_integer(v, -1);
	       if (uid > 0) {
		    userhome = HAM_get_user_pathname(uid, "");
		    fn_delete_r(userhome);
		    my_free(userhome);
	       }
	  }
     } else {
	  err = dupsprintf("failed to rename new password file %s to main password file %s", fn_new, fn);
     }

     my_free(fn);
     my_free(fn_new);
     my_free(fn_bak);

     free_list(deleteduids);

     return err;
}

/*
 * HAM_update_passwd_entry()
 * Update the system password file with the given entry's data.
 * Usually this means changing the password.
 * 
 * Return NULL on success, a freeable error string otherwise.
 * This routine will not add a new user. See HAM_user_add().
 */
char *HAM_update_passwd_entry(HAM_Passwd_Entry *entry)
{
     FILE       *fp = NULL, *fp_new = NULL, *fp_bak = NULL;
     char       *fn = NULL, *fn_new = NULL, *fn_bak = NULL, *err = NULL;
     char        buffer[MAX_PRODUCT_FILE_LINE_LEN+1];
     char       *untouched = NULL;

     fn     = HAM_get_system_pathname("passwd.txt");
     fn_new = dupsprintf("%s.new", fn);
     fn_bak = HAM_generate_backup_filename(fn);

     if (!(fp = fopen(fn, "r"))) {
	  err = dupsprintf("failed to open password file %s", fn);
     } else if (!(fp_new = fopen(fn_new, "w"))) {
	  err = dupsprintf("failed to open temporary password file %s", fn_new);
	  fclose(fp);
     } else if (!(fp_bak = fopen(fn_bak, "w"))) {
	  err = dupsprintf("failed to open backup password file %s", fn_bak);
	  fclose(fp);
	  fclose(fp_new);
     }

     if (err) {
	  my_free(fn);
	  my_free(fn_new);
	  my_free(fn_bak);

	  return err;
     }

     while (my_fgets(buffer, MAX_PRODUCT_FILE_LINE_LEN, fp)) {
	  untouched = my_strdup(buffer);
	  fputs(untouched, fp_bak);

          if (atoi(buffer) != entry->userid)
	       fputs(untouched, fp_new);
	  else
	       fprintf(fp_new, "%04d:%s:%s\n",
		       entry->userid, entry->username, entry->password);

	  my_free(untouched);
     }

     fclose(fp);
     fclose(fp_new);
     fclose(fp_bak);

     if (fn_rename(fn_new, fn))
	  err = dupsprintf("failed to rename new password file %s to main password file %s", fn_new, fn);

     my_free(fn);
     my_free(fn_new);
     my_free(fn_bak);

     return err;
}

char *HAM_user_add(const char *username, const char *password, bool_t isgod)
{
     FILE  *fp = NULL;
     int    uid = -1;
     char  *fn = NULL, *err = NULL, *ndn = NULL, *hashpass = NULL;
     HAM_Passwd_Entry  *entry = NULL;

     /** Ensure username doesn't already belong to someone. */

     entry = HAM_get_passwd_entry(username);
     if (entry) {
	  hzdebug("got an entry for %s", username);
	  err = dupsprintf("username `%s' already exists", username);
	  hzdebug("userid(%d) username(s) password(%s)", entry->userid, entry->username, entry->password);
	  my_free(entry);
	  return err;
     }

     /** Find the next available userid. */

     uid = HAM_next_userid();

     /** Append the new user's info to the password file. */

     fn = HAM_get_system_pathname("passwd.txt");
     fp = fopen(fn, "a");
     if (!fp) {
	  err = dupsprintf("failed to append to password file %s", fn);
	  my_free(fn);
	  return err;
     }
     my_free(fn);

     hashpass = HAM_password_hash(password);
     fprintf(fp, "%04d:%s:%s\n", uid, username, hashpass);
     my_free(hashpass);
     fclose(fp);

     /** Create a directory to house the new user's perms/prefs. */

     ndn = dupsprintf("%s/HAM/users/%04d",
		      get_var_as_string(DICT_CONFIG, "CAT_DIR"), uid);
     err = HAM_ensure_dir_exists(ndn, FALSE);

     if (err) {
	  err = dupsprintf("failed to create user directory %s", ndn);
	  my_free(ndn);
	  return err;
     }

     my_free(ndn);

     /** Write default perms file. */

     fn = HAM_get_user_pathname(uid, "perms.txt");
     if (!fn_exists(fn, "r") && (fp = fopen(fn, "w"))) {
	  fputs("## Set GOD:1 if this user may edit ALL Hazel files.\n", fp);
	  fprintf(fp, "GOD:%d\n", isgod ? 1 : 0);
	  fprintf(fp, "## Can read/write products file?\n");
	  fprintf(fp, "## PRODUCTS:rw\n");
	  fprintf(fp, "## Can read/write hazel.config file?\n");
	  fprintf(fp, "## CONFIG:rw\n");
	  fprintf(fp, "## Can read/write Hazel orders?\n");
	  fprintf(fp, "## ORDERS:rw\n");
	  fprintf(fp, "## Can read/write HAM users?\n");
	  fprintf(fp, "## USERS:rw\n");
	  fclose(fp);
     }
     my_free(fn);

     return NULL;
}

/* 
 * Return true if the install lockfile exists.
 */
bool_t HAM_install_lockfile_exists(void)
{
     return fn_exists(HAM_INSTALL_LOCKFILE, "r");
}

/* 
 * Something to identify the shopkeeper as he installs Hazel/HAM.
 * If return value is not NULL, it should be freed.
 */
char *HAM_install_lockfile_secret(void)
{
     char    *ipaddr = NULL;

     ipaddr = getenv("REMOTE_ADDR");
     if (!ipaddr || !*ipaddr)
	  return NULL;

     return my_strdup(ipaddr);
}

bool_t HAM_install_lockfile_pass(void)
{
     FILE    *fp = NULL;
     char    *cookie = NULL, buf[MY_MAX_STRING+1];
     bool_t   result = FALSE;

     cookie = HAM_install_lockfile_secret();
     if (!cookie)
	  return FALSE;

     fp = fopen(HAM_INSTALL_LOCKFILE, "r");
     if (!fp) {
	  my_free(cookie);
	  return FALSE;
     }

     if (my_fgets(buf, MY_MAX_STRING, fp) && stribeg(buf, cookie))
	  result = TRUE;

     fclose(fp);
     my_free(cookie);

     return result;
}

bool_t HAM_install_lockfile_create(void)
{
     FILE    *fp = NULL;
     char    *cookie = NULL;

     cookie = HAM_install_lockfile_secret();
     if (!cookie) {
        my_free(cookie);
	return FALSE;
     }

     fp = fopen(HAM_INSTALL_LOCKFILE, "w");
     if (!fp) {
	  fclose(fp);
	  return FALSE;
     }

     fprintf(fp, "%s\n", cookie);

     fclose(fp);
     my_free(cookie);

     return TRUE;
}

/*
 * Return encrypted version of passed in cleartext password.
 */
char *HAM_password_hash(const char *clear)
{
     return my_encrypt_string_2(clear, HAM_CRYPT2_SEED, 26);
}

bool_t HAM_password_matches(const char *clear, const char *obscured)
{
     char   *unencrypted = NULL;
     bool_t  result = FALSE;

     unencrypted = my_decrypt_string_2(obscured, HAM_CRYPT2_SEED);
     if (!unencrypted) {
	  hzerror("HAM_password_matches: could not decrypt saved password");
	  return FALSE;
     }

     /*hzdebug("clear = %s; obscured = %s; unencrypted = %s;", clear, obscured, unencrypted);*/

     result = strsame(clear, unencrypted);
     my_free(unencrypted);

     return result;
}

HAM_Passwd_Entry *new_HAM_Passwd_Entry(void)
{
     HAM_Passwd_Entry  *entry = NULL;

     /* FIXME: Potential buffer overrun alert!!! */
     entry = my_malloc(sizeof(HAM_Passwd_Entry));

     entry->userid   = -1;
     entry->username = NULL;
     entry->password = NULL;

     return entry;
}

void free_HAM_Passwd_Entry(HAM_Passwd_Entry *entry)
{
     if (entry->username)
	  my_free(entry->username);

     if (entry->password)
	  my_free(entry->password);

     my_free(entry);
}

/*
 * HAM_attempt_login(username, password)
 * 
 * Return uid of the given username if password matches, or
 * a negative number if login has failed.
 */
int HAM_attempt_login(const char *username, const char *password)
{
     int   uid = -1;
     HAM_Passwd_Entry  *entry = NULL;

     if (!*username) {
	  /*hzdebug("HAM_attempt_login: empty username");*/
	  return HAM_UID_NOBODY;
     } else if (!*password) {
	  /*hzdebug("HAM_attempt_login: empty password");*/
	  return HAM_UID_NOBODY;
     }

     /*hzdebug("HAM_attempt_login(\"%s\", \"%s\");", username, password);*/

     entry = HAM_get_passwd_entry(username);
     if (!entry) {
	  /*hzdebug("HAM_attempt_login: no password entry for %s", username);*/
	  uid = HAM_UID_NOBODY;
     } else if (!HAM_password_matches(password, entry->password)) {
	  /*hzdebug("HAM_attempt_login: password mismatch");*/
	  uid = HAM_UID_NOBODY;
     } else {
	  /*hzdebug("HAM_attempt_login: passwords match: %d", uid);*/
	  uid = entry->userid;
     }

     if (entry)
	  free_HAM_Passwd_Entry(entry);

     set_var(DICT_HAZEL, "HAM_USERNAME", TYPE_STR, my_strdup(username));
     /*hzdebug("HAM_attempt_login: username set to %s", username);*/

     return uid;
}

/*
 * HAM_Passwd_Entry_deserialize(line)
 * 
 * Return a password entry described by the given line of text, or
 * NULL if unparsable.
 */
HAM_Passwd_Entry *HAM_Passwd_Entry_deserialize(const char *line)
{
     char  *r = NULL, *r2 = NULL, *u2 = NULL, *thedup = NULL;
     HAM_Passwd_Entry *entry = NULL;

     thedup = my_strdup((char *)line);
     trimr_ws(thedup);

     r = strchr(thedup, ':');
     if (!r) {
	  my_free(thedup);
	  return NULL;
     }
     *r = 0;

     r2 = strchr(r+1, ':');
     if (!r2) {
	  my_free(thedup);
	  return NULL;
     }
     r2++;

     u2 = strdupuntil(r+1, r2-1);

     entry = new_HAM_Passwd_Entry();
     
     entry->userid = atoi(thedup);
     entry->username = u2;
     entry->password = my_strdup(r2);
     trimr_ws(entry->password);

     my_free(thedup);

     return entry;
}

/* 
 * HAM_get_passwd_entry(username)
 * 
 * Return freeable string of passwd file entry for username, or
 * NULL if none found.
 */
HAM_Passwd_Entry *HAM_get_passwd_entry(const char *username)
{
     char             *pwfn = NULL;
     Text             *pwfile = NULL;
     TextString       *ts = NULL;
     HAM_Passwd_Entry *entry = NULL;

     pwfn = HAM_get_system_pathname("passwd.txt");
     pwfile = read_HZML_File(pwfn);
     my_free(pwfn);

     if (!pwfile)
	  return NULL;

     for (ts = pwfile->first; ts; ts = ts->next) {
	  entry = HAM_Passwd_Entry_deserialize(ts->v);
	  if (!entry) {
	       ;
	  } else if (!strisame(entry->username, username)) {
	       free_HAM_Passwd_Entry(entry);
	       entry = NULL;
	  } else {
	       break;  /** got it! **/
	  }
     }

     free_text(pwfile);
     return entry;
}

/*
 * HAM_get_passwd_lines(username)
 * 
 * Return a Text structure consisting of lines from the password
 * file.  Basically a wrapper around a read_HZML_File for now,
 * but if the password file syntax changes in the future, this
 * will still return a uid:username:cryptedpassword line format.
 */
Text *HAM_get_passwd_lines(void)
{
     char  *pwfn = NULL;
     Text  *pwfile = NULL;

     pwfn = HAM_get_system_pathname("passwd.txt");
     pwfile = read_HZML_File(pwfn);
     my_free(pwfn);

     return pwfile;
}

char *HAM_cookie_bake(const char *username, const char *password)
{
     char *loginval = NULL, *cookieval = NULL, *datestr = NULL, *cookie = NULL;

     loginval = dupsprintf("%s~%s~%s", getenv("REMOTE_ADDR"),
			   username, password);
     /*hzdebug("HAM_cookie_bake: loginval = \"%s\";", loginval);*/
     cookieval = my_encrypt_string_2(loginval, HAM_CRYPT2_SEED, 26);
     /*hzdebug("HAM_cookie_bake: cookieval = \"%s\";", cookieval);*/
     /*hzdebug("HAM_cookie_bake: decrypted = \"%s\";", my_decrypt_string_2(cookieval, HAM_CRYPT2_SEED));*/

     my_free(loginval);

     if (!cookieval)
	  return NULL;

     /*datestr = cookie_time(time(NULL) + get_cookie_expire_period());*/
     /* Override the standard expiration for now, stick it to a day. */
     datestr = cookie_time(time(NULL) + 86400);
     cookie = bake_multidomain_cookie("hamcookie", cookieval, datestr);
     my_free(datestr);

     return cookie;
}

char *HAM_cookie_burn(void)
{
     char *datestr = NULL, *cookie = NULL;

     datestr = cookie_time(1);
     cookie = bake_multidomain_cookie("hamcookie", "", datestr);
     my_free(datestr);

     return cookie;
}

int HAM_cookie_login(void)
{
     char  *cookiehash = NULL, *cookieval = NULL, *hostip = NULL; 
     char  *username = NULL, *password = NULL, *r = NULL;
     int    result;

     digest_cookies();

     cookiehash = get_var_as_string(DICT_COOKIES, "HAMCOOKIE");
     /*hzdebug("HAM_cookie_login: cookiehash = \"%s\";", cookiehash);*/
     if (!*cookiehash) {
	  /*hzdebug("HAM_cookie_login: no cookie");*/
	  return -1;
     }

     /* 200205014: Snip multiple cookies, dammit. */
     r = strchr(cookiehash, MY_RS);
     if (r) {
	  /*hzdebug("HAM_cookie_login: snipping: %s", r+1);*/
	  *r = 0;
     }

     /* FIXME: split cookie from hostip:username:password */
     cookieval = my_decrypt_string_2(cookiehash, HAM_CRYPT2_SEED);
     /*hzdebug("HAM_cookie_login: cookieval: %s", cookieval);*/
     if (!cookieval) {
	  return -1;
     }

     r = strchr(cookieval, '~');
     if (!r)
	  return -1;
     *r = 0;

     hostip = cookieval;
     /*hzdebug("HAM_cookie_login: %s vs %s", hostip, getenv("REMOTE_ADDR"));*/

     if (!strsame(hostip, getenv("REMOTE_ADDR")))
	  return -1;

     username = r + 1;

     r = strchr(username, '~');
     if (!r) {
	  /*hzdebug("HAM_cookie_login: missing delimiter");*/
	  return -1;
     }
     *r = 0;

     password = r+1;

     result = HAM_attempt_login(username, password);
     my_free(cookieval);

     return result;
}

/*
 * Return if the current HAM_uid() is allowed to perform the given
 * action for the current get_theme() theme.
 * 
 * If not allowed, die.
 */
char *HAM_challenge_user(const char *action, bool_t die)
{
     char  *theme = NULL, *msg = NULL;

     theme = (char *)get_theme();
     if (!*theme)
	  theme = NULL;

     if (HAM_user_can(HAM_uid(), action, theme))
	  return NULL;

     msg = my_strdup("You are not allowed to perform this action.");

     if (die)
	  HAM_die(msg);

     return msg;
}

bool_t HAM_user_can(int uid, const char *action, const char *theme)
{
     char   *pwfn = NULL, *r = NULL, *c_action = NULL; 
     char   *c_theme_god = NULL, *c_theme_action = NULL;
     char    c_mode = 0;
     FILE   *pwfp = NULL;
     Var    *perms = NULL, *perm = NULL;
     bool_t  cando = FALSE;

     /*hzdebug("HAM_user_can(%d, \"%s\", \"%s\");", uid, action, theme);*/

     /* The install user can do everything. */
     if (uid == HAM_UID_INSTALL)
	  return TRUE;

     pwfn = HAM_get_user_pathname(uid, "perms.txt");
     pwfp = fopen(pwfn, "r");
     if (!pwfp)
	  return FALSE;
     my_free(pwfn);

     c_action = my_strdup(action);
     UPPERCASE(c_action);
     r = strchr(c_action, ':');
     if (r) {
	  *r = 0;
	  r++;
	  c_mode = toupper(*r);
     }

     if (theme) {
	  UPPERCASE(c_theme_god = dupsprintf("%s.GOD", theme));
	  UPPERCASE(c_theme_action = dupsprintf("%s.%s", theme, c_action));
     }

     perms = new_var("[Permissions]");
     fp_parse_prefs(pwfp, perms, TRUE);

     if (get_var_as_boolean(perms, "GOD")) {
	  /*hzdebug("GOD perms");*/
	  cando = TRUE;
     } else if (c_theme_god && get_var_as_boolean(perms, c_theme_god)) {
	  /*hzdebug("theme GOD perms"); */
	  cando = TRUE;
     } else {
	  /** FIXME: doesn't the sequence below preclude having perms for any particular theme? **/
	  if (!(perm = get_var(perms, c_action)))
	       ;
	  else if (!c_mode)
	       cando = var_as_boolean(perm);
	  else if (strchr(UPPERCASE(var_as_string(perm)), c_mode))
	       cando = TRUE;
	  else
	       cando = FALSE;

	  if (cando)
	       ; /** we can already do it as god **/
	  else if (!c_theme_action || !(perm = get_var(perms, c_theme_action)))
	       ; /** theme can't help us **/
	  else if (!c_mode)
	       cando = var_as_boolean(perm);
	  else if (strchr(UPPERCASE(var_as_string(perm)), c_mode))
	       cando = TRUE;
	  else
	       cando = FALSE;
     }

     nuke_var(perms);
     my_free(c_action);

     if (theme) {
	  my_free(c_theme_action);
	  my_free(c_theme_god);
     }

     return cando;
}

/* 
 * Return the UID of the current HAM user.
 * Return HAM_UID_NOBODY if the user has not logged in.
 * HAM_UID is set in ham.c::HAM_auth_challenge.
 */
int HAM_uid(void)
{
     return get_var_as_integer(DICT_HAZEL, "HAM_UID", HAM_UID_NOBODY);
}

/*
 * Generate random password of passed in length
 */
char *HAM_random_password(size_t len)
{
     const char *vowels     = "aeiou";
     const char *consonants = "bcdfghjklmnpqrstvwxyz";
     char       *word = NULL, c = '\0';
     int         mode = 0, i = 0;

     mode = time(NULL) % 2;
     word = stralloc(len);

     my_srandom(-1);

     for (i = 0; i < len; i++) {
          if ((mode = !mode))
               c = vowels[my_random(5)];
          else
               c = consonants[my_random(21)];
    
          word[i] = c;
     }
     word[i] = 0;

     return word;
}

/*
 * Renders email_password.txt template with %HZH_CHANGED_USERNAME
 * %HZH_CHANGED_PASSWORD set to the given parameters.  Sends to
 * either HAM_ADMIN_EMAIL or STORE_EMAIL, in that precedence.
 * 
 * Return true on success, false on failure.
 */
bool_t HAM_email_password(const char *username, const char *passclear)
{
     char   *email_fn = NULL;
     Var    *headers = NULL;
     Text   *body = NULL;
     char   *subj_field = NULL, *to_field = NULL, *reply_to = NULL;
     bool_t  success = FALSE;

     set_var(DICT_HAZEL, "CHANGED_USERNAME",
	     TYPE_STR, my_strdup(username));
     set_var(DICT_HAZEL, "CHANGED_PASSWORD",
	     TYPE_STR, my_strdup(passclear));

     to_field = get_var_as_string(DICT_CONFIG, "HAM_ADMIN_EMAIL");
     if (!*to_field)
	  to_field = get_var_as_string(DICT_CONFIG, "STORE_EMAIL");

     if (*to_field) {
	  reply_to = to_field;
	  headers  = new_var("Mail-Headers");

	  subj_field = "New %HZM_STORE_NAME HAM Password";
	  subj_field  = hzmlsub(subj_field);

	  set_var(headers, "To", TYPE_STR, my_strdup(to_field));
	  set_var(headers, "Subject", TYPE_STR, my_strdup(subj_field));
	  my_free(subj_field);
	  set_var(headers, "From", TYPE_STR, my_strdup(reply_to));
	  set_var(headers, "Reply-To",TYPE_STR, my_strdup(reply_to));
	  set_var(headers, "Return-Path",TYPE_STR, my_strdup(reply_to));

	  email_fn = HAM_get_system_pathname("templates/email_password.txt");
	  body = render_HZML_Invoice(email_fn);
	  my_free(email_fn);

	  process_email_template(body, headers, TRUE);

	  /* This prevents Hazel from sending headers during her
	   * my_send_mail() process. */
	  xprintf(NULL);

	  success = my_send_mail(headers, body) ? FALSE : TRUE;

	  nuke_var(headers);
	  free_text(body);
     }

     return success;
}
