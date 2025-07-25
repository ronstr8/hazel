
/*******************************************************************/
/***** HAM Initial Configuration and Installation Routines *********/
/*******************************************************************/

#include "ham_install.h"

/*******************************************************************/
/***** Local Definitions *******************************************/
/*******************************************************************/

#define HAZEL_CGI_AND_YOU "http://hazel.netsville.com/docs/cgi.html#nobody"
List *HAM_update_distro(const char *local, const char *base, bool_t overwrite);
char *HAM_update_distro_mkdir(const char *local, const char *fn, bool_t openrx);
char *HAM_update_distro_get(const char *base, const char *local, const char *fn, bool_t overwrite);

List *HAM_get_CGI_list(const char *cgi, const char *message, const char *base);

char *HAM_config_guess_anything(const char *fieldname, const char *def);
char *HAM_config_guess_HTTP_CGI_BIN(void);
char *HAM_config_guess_HTTP_DOC_ROOT(void);
char *HAM_config_guess_CGI_DIR(void);
char *HAM_config_guess_DOC_DIR(void);
char *HAM_config_guess_CAT_DIR(void);
char *HAM_config_guess_MAIL_HOST(void);
char *HAM_config_guess_MAIL_PATH(void);

void  HAM_action_install_home(void);
char *HAM_build_form_install_home(const char *note);

void  HAM_action_install_register_trial(void);
char *HAM_build_form_install_register_trial(const char *note);

void  HAM_action_install_config_keys(void);
char *HAM_build_form_install_config_keys(const char *note);

void  HAM_action_install_config_dirs(void);
char *HAM_build_form_install_config_dirs(const char *note);

void  HAM_action_install_config_http(void);
char *HAM_build_form_install_config_http(const char *note);

void  HAM_action_install_config_mail(void);
char *HAM_build_form_install_config_mail(const char *note);

void  HAM_action_install_config_info(void);
char *HAM_build_form_install_config_info(const char *note);

void  HAM_action_install_download_cat(void);
char *HAM_build_form_install_download_cat(const char *note);

void  HAM_action_install_download_doc(void);
char *HAM_build_form_install_download_doc(const char *note);

void  HAM_action_install_download_cgi(const char *cgi);
char *HAM_build_form_install_download_cgi(const char *note);

void  HAM_action_install_HAM_base(void);
char *HAM_build_form_install_HAM_base(const char *note);

void  HAM_action_install_HAM_config(void);
char *HAM_build_form_install_HAM_config(const char *note);

void  HAM_action_install_HAM_finished();

/*******************************************************************/
/***** Distribution Updating ***************************************/
/*******************************************************************/

char *HAM_update_distro_mkdir(const char *local, const char *fn, bool_t openrx)
{
     char  *dir = NULL, *result = NULL;

     dir = dupsprintf("%s/%s", local, fn);

     /** should actually check here that it exists, then that it succeeded **/
     if (fn_exists(dir, "r"))
	  result = dupsprintf("O: local directory %s already exists", fn);
     else if (fn_mkdir(dir, openrx))
	  result = dupsprintf("E: failed to create local directory %s", fn);
     else
	  result = dupsprintf("O: created local directory %s", fn);

     my_free(dir);

     return result;
}

char *HAM_update_distro_get(const char *base, const char *local, const char *fn, bool_t overwrite)
{
     HTTP_Output  *ho = NULL;
     int    r = 0;
     char  *request = NULL, *localfn = NULL, *result = NULL, *basedir = NULL;

     basedir = strdup(base);
     basedir = maybe_trim_trailing_char(basedir, '/');
     localfn = dupsprintf("%s/%s", local, fn);

     if (!overwrite && fn_exists(localfn, "r")) {
	  result = dupsprintf("O: local file %s already exists", fn);
     } else {
	  request = dupsprintf("%s/%s", basedir, fn);
	  ho = HTTP_fetch_url_binary(HAM_UPDATE_REQUEST_HOST, 80, request);
	  my_free(request);

	  if (ho->error)
	       result = dupsprintf("E: failed to fetch %s/%s: %s", basedir, fn, ho->error);
	  else if ((ho->status < 200) || (ho->status > 299))
	       result = dupsprintf("E: failed to fetch %s/%s: HTTP %d%s", basedir, fn, ho->status, ho->reason);
	  else if ((r = HTTP_Output_to_file(ho, localfn)) >= 0)
	       result = dupsprintf("O: wrote %d bytes to local file %s", r, localfn);
	  else
	       result = dupsprintf("E: failed to write local file %s", localfn);

	  free_HTTP_Output(ho);
     }

     my_free(localfn);
     my_free(basedir);

     return result;
}

List *HAM_update_distro(const char *local, const char *base, bool_t overwrite)
{
     Text        *broken = NULL;
     TextString  *ts = NULL;
     char        *request = NULL, *error = NULL;
     List        *results = NULL;
     HTTP_Output *ho = NULL;

     request = dupsprintf("%s/%s", base, "MANIFEST.txt");
     ho = HTTP_fetch_url_binary(HAM_UPDATE_REQUEST_HOST, 80, request);
     my_free(request);

     results = new_list(1);

     if (ho->error)
	  error = dupsprintf("E: failed to fetch distribution manifest: %s", ho->error);
     else if ((ho->status < 200) || (ho->status > 299))
	  error = dupsprintf("E: failed to fetch distribution manifest: HTTP %d %s", ho->status, ho->reason);
     else
	  error = NULL;

     if (error) {
	  list_append(results, create_value(TYPE_STR, error));
	  free_HTTP_Output(ho);
	  hzdebug("returning with error %s", error);

	  return results;
     }

     list_append(results,
		 create_value(TYPE_STR, dupsprintf("I: saving local files to %s", local)));

     broken = HTTP_Output_to_broken_text(ho);

     for (ts = broken->first; ts; ts = ts->next) {
	  if (strbeg(ts->v, "MKD "))
	       list_append(results, create_value(TYPE_STR, HAM_update_distro_mkdir(local, ts->v+4, FALSE)));
	  else if (strbeg(ts->v, "MKR "))
	       list_append(results, create_value(TYPE_STR, HAM_update_distro_mkdir(local, ts->v+4, TRUE)));
	  else if (strbeg(ts->v, "GET "))
	       list_append(results, create_value(TYPE_STR, HAM_update_distro_get(base, local, ts->v+4, overwrite)));
	  else
	       list_append(results, create_value(TYPE_STR, dupsprintf("E: confused by manifest line %s", ts->v)));

	  /* FIXME: CMT comment: or just ignore anything not understood */
	  /* FIXME: MSG message: add to notes for user after finished */
	  /* FIXME: VHM version *: version-conditional cmd */
	  /* FIXME: VHZ version *: version-conditional cmd */
     }

     free_HTTP_Output(ho);
     free_text(broken);

     return results;
}

List *HAM_update_hazel_cat(const char *local, bool_t overwrite)
{
     List   *results = NULL;

     results = HAM_update_distro(local, HAM_UPDATE_REQUEST_BASE_CAT, overwrite);

     list_append(results, create_value(TYPE_STR, HAM_update_distro_mkdir(local, "orders", FALSE)));
     list_append(results, create_value(TYPE_STR, HAM_update_distro_mkdir(local, "pending", FALSE)));
     list_append(results, create_value(TYPE_STR, HAM_update_distro_mkdir(local, "users", FALSE)));

     return results;
}

/*
 * This function downloads the requested CGI Binary (hazel or ham)
 * from the Hazel website at:
 * 	http://hazel.netsville.com/WebUps/cgi-bin/hazel<x>/
 * where <x> is the Hazel version number to the webserver's
 * cgi bin directory and then returns a list of HTML statements to
 * display on the resulting page. Expanded to get the latest hazel or ham
 * cgi file.
 * 
 * Returns a list of HTML statements.
 */
List *HAM_update_cgi(const char *cgi, unsigned int version, bool_t overwrite)
{
     List *results = NULL;
     char *base = NULL, *subdir = NULL, *cgidir = NULL;
     char *localfn = NULL, *fn = NULL;
     char *sysname = NULL, *machine = NULL, *release = NULL;
     char *request = NULL, *result = NULL, *cginame = NULL;
     int   r = 0;
     HTTP_Output *ho = NULL;

     cgidir = get_var_as_string(DICT_CONFIG, "CGI_DIR");
     switch (version) { /* determine subdir from version */
	  case 3: subdir = "hazel3"; break;
	  case 4: subdir = "hazel4"; break;
	  case 5: subdir = "hazel5"; break; /* someday */
	  case 6: subdir = "hazel6"; break; /* someday */
	  case 7: subdir = "hazel7"; break; /* someday */
	  default: subdir = "hazel4";
     }

#ifdef WIN32
     cginame = dupsprintf("%s.exe", cgi);
     localfn = dupsprintf("%s/%s", cgidir, cginame);
     fn = dupsprintf("%s/%s-latest-i386-win32.exe", subdir, cgi);
#else
     cginame = dupsprintf("%s.cgi", cgi);
     localfn = dupsprintf("%s/%s", cgidir, cginame);

     sysname = lowercase(my_uname_sysname());
     release = strtok(my_uname_release(), "."); /* get just the major release number */
     machine = my_uname_machine();

     /* uname -m returns Power Macintosh on Mac OS X powerpc  */
     /* uname -p returns inconsistent and poor results on most OS's */
     if (strsame(machine, "Power Macintosh"))
	  machine = "powerpc";

     /* hazel ex hazel4/hazel-latest-i386-freebsd5.cgi */
     /* ham ex hazel4/ham-latest-i386-darwin9.cgi */
     fn = dupsprintf("%s-latest-%s-%s%s.cgi", cgi, machine, sysname, release);
#endif

     base = dupsprintf("%s%s", HAM_UPDATE_REQUEST_CGI_PATH, subdir);
     request = dupsprintf("%s/%s", base, fn);
     ho = HTTP_fetch_url_binary(HAM_UPDATE_REQUEST_HOST, 80, request);
     my_free(request);

     if (ho->error) {
	  result = dupsprintf("E: Failed to fetch %s/%s: %s", 
	       base, fn, ho->error);
	  results = HAM_get_CGI_list(cgi, result, base);
	  free_HTTP_Output(ho);
	  return results;
     } else if ((ho->status < 200) || (ho->status > 299)) {
	  result = dupsprintf("E: Failed to fetch %s/%s: HTTP %d%s", 
	       base, fn, ho->status, ho->reason);
	  results = HAM_get_CGI_list(cgi, result, base);
	  free_HTTP_Output(ho);
	  return results;
     } else {
	  if (!overwrite && fn_exists(localfn, "r")) {
	       result = dupsprintf("O: file %s already exists", localfn);
	  } else {
	       result = dupsprintf("I: Saved %s to %s for %s%s.x on %s.", 
		    cginame, cgidir, sysname, release, machine);

	       results = HAM_get_CGI_list(cgi, result, base);
	       if ((r = HTTP_Output_to_file(ho, localfn)) > 0) {
		    list_append(results, create_value(TYPE_STR, 
		         dupsprintf("O: wrote %d bytes to %s", r, cginame)));
#ifndef WIN32
		    r = fn_make_executable(localfn, 
			 get_var_as_boolean(DICT_HAZEL, "HAM_SETUID"));
		    if (r)
			 list_append(results, create_value(TYPE_STR, 
			      dupsprintf("O: set %s executable", cginame)));
		    else
			 list_append(results, create_value(TYPE_STR, 
		              dupsprintf("E: failed to set %s executable", cginame)));

		    if (fn_setuid(localfn))
			 list_append(results, create_value(TYPE_STR, 
			      dupsprintf("O: set %s setuid", cginame)));
#endif
	       }

	       return results;
          }
     }
     results = HAM_get_CGI_list(cgi, result, base);

     return results;
}

/*
* This function returns a list of links to the
* Hazel CGI Binaries for the available platforms and OS's. 
* The list is hard-coded to the platforms currently 
* available for Hazel 4. A better way to impliment this
* function would be to parse the hazel webserver page:
*	http://hazel.netsville.com/WebUps/cgi-bin/hazel<x>/
* where <x> is the hazel version number (3 or 4, maybe 5 
* someday) to create a list of available binaries, and then
* return that list. 
* 
* Returns List of HTML Statements.
*/
List *HAM_get_CGI_list(const char *cgi, const char *message, const char *base)
{
     List  *results = NULL;

     results = new_list(1);
     list_append(results, create_value(TYPE_STR, message));
     list_append(results, create_value(TYPE_STR,
		dupsprintf("I: You can manually download an appropriate %s binary \
for your web server from the list of binaries below. Choose a file that \
seems like it will work for your platform and operating system. Right \
click the link below and save the file to your computer, then upload it to \
the cgi bin directory of your web server in \"raw\" or \"binary\" mode as \
specified in the Hazel walkthrough.", cgi)));
     list_append(results, create_value(TYPE_STR, "I: -------------------------"));
     list_append(results, create_value(TYPE_STR, dupsprintf(
		"I: <tt><a href=\"http://%s%s/%s-latest-i386-linux2.cgi\">%s</a></tt>", 
		HAM_UPDATE_REQUEST_CGI_HOST, base, cgi, "Linux on i386")));
     list_append(results, create_value(TYPE_STR, dupsprintf(
		"I: <tt><a href=\"http://%s%s/%s-latest-i386-freebsd7.cgi\">%s</a></tt>", 
		HAM_UPDATE_REQUEST_CGI_HOST, base, cgi, "FreeBSD 7.x on i386")));
     list_append(results, create_value(TYPE_STR, dupsprintf(
		"I: <tt><a href=\"http://%s%s/%s-latest-i386-freebsd6.cgi\">%s</a></tt>", 
		HAM_UPDATE_REQUEST_CGI_HOST, base, cgi, "FreeBSD 6.x on i386")));
     list_append(results, create_value(TYPE_STR, dupsprintf(
		"I: <tt><a href=\"http://%s%s/%s-latest-i386-freebsd5.cgi\">%s</a></tt>", 
		HAM_UPDATE_REQUEST_CGI_HOST, base, cgi, "FreeBSD 5.x on i386")));
     list_append(results, create_value(TYPE_STR, dupsprintf(
		"I: <tt><a href=\"http://%s%s/%s-latest-i386-freebsd4.cgi\">%s</a></tt>", 
		HAM_UPDATE_REQUEST_CGI_HOST, base, cgi, "FreeBSD 4.x on i386")));
     list_append(results, create_value(TYPE_STR, dupsprintf(
		"I: <tt><a href=\"http://%s%s/%s-latest-i386-darwin9.cgi\">%s</a></tt>", 
		HAM_UPDATE_REQUEST_CGI_HOST, base, cgi, "Mac OS X on i386")));
     list_append(results, create_value(TYPE_STR, dupsprintf(
		"I: <tt><a href=\"http://%s%s/%s-latest-powerpc-darwin8.cgi\">%s</a></tt>", 
		HAM_UPDATE_REQUEST_CGI_HOST, base, cgi, "Mac OS X on PowerPC")));
     list_append(results, create_value(TYPE_STR, dupsprintf(
		"I: <tt><a href=\"http://%s%s/%s-latest-i386-win32.exe\">%s</a></tt>", 
		HAM_UPDATE_REQUEST_CGI_HOST, base, cgi, "Microsoft Windows")));
     list_append(results, create_value(TYPE_STR, "I: More binaries are available at: \
<a href=\"http://hazel.netsville.com/WebUps/cgi-bin/\">http://hazel.netsville.com/WebUps/cgi-bin/</a>"));
     list_append(results, create_value(TYPE_STR, "I: -------------------------"));
	
     return results;
}

List *HAM_update_HAM(const char *local, bool_t overwrite)
{
     List  *results = NULL;

     results = HAM_update_distro(local, HAM_UPDATE_REQUEST_BASE_HAM, overwrite);
     return results;
}

List *HAM_install_HAM(void)
{
     List  *results = NULL;
     char  *fn = NULL, *err = NULL, *newpass = NULL;

     fn = dupsprintf("%s/HAM", get_var_as_string(DICT_CONFIG, "CAT_DIR"));

     err = HAM_ensure_dir_exists(fn, TRUE);
     if (err) {
	  results = new_list(1);
	  list_append(results, create_value(TYPE_STR, err));
	  return results;
     }

     results = HAM_update_HAM(fn, FALSE);
     my_free(fn);

     newpass = HAM_random_password(5);

     err = HAM_user_add("admin", newpass, TRUE);
     if (err)
	  list_append(results, create_value(TYPE_STR, err));
     else {
	  list_append(results, create_value(TYPE_STR, dupsprintf("created user 'admin' with password '%s'", newpass)));

	  if (HAM_email_password("admin", newpass))
	       list_append(results, create_value(TYPE_STR, dupsprintf("emailed new admin password")));
	  else
	       list_append(results, create_value(TYPE_STR, dupsprintf("failed to email new admin password")));
     }

     my_free(newpass);
     return results;
}

/*******************************************************************/
/***** Initial Configuration Guesses *******************************/
/*******************************************************************/

/*
 * Return TRUE if HAM and Hazel have been installed, 
 * otherwise return false.
 */
bool_t HAM_has_been_installed(void)
{
     char   *fn = NULL;
     bool_t  ok = FALSE;

     /** If there is no hazel.config, we're not installed. **/
     fn = find_existing_config_fn();
     if (!fn)
	  return FALSE;
     my_free(fn);

     /* This is exceedingly troublesome, but since the hazel.config is 
      * written early in the install process, it's enough to allow us to write
      * a ham.lock to indicate we're within the install process. */
     fn = HAM_get_system_pathname("passwd.txt");
     ok = fn_exists(fn, "r");
     my_free(fn);

     return ok;
}

char *HAM_config_guess_anything(const char *fieldname, const char *def)
{
     char *existing = NULL, *fetchname = NULL, *attempt = NULL, *guess = NULL;

     existing = get_var_as_string(DICT_CONFIG, fieldname);
     if (*existing)
	  return my_strdup(existing);
     
     fetchname = dupsprintf("CONFIG_%s", fieldname);
     if (*(attempt = get_var_as_string(DICT_INPUT, fetchname)))
	  guess = my_strdup(attempt);
     else
	  guess = my_strdup(def);
     my_free(fetchname);

     return guess;
}

char *HAM_config_guess_HTTP_CGI_BIN(void)
{
     char  *scriptname = NULL, *r = NULL, *scriptpath = NULL, *url = NULL;

     scriptname = getenv("SCRIPT_NAME");
     if (!scriptname || !*scriptname || !(r = strrchr(scriptname, '/')))
	  return my_strdup(HAM_HTTP_host_url());

     scriptpath = strdupuntil(scriptname, r);
     url = dupsprintf("%s%s", HAM_HTTP_host_url(), scriptpath);
     my_free(scriptpath);

     return url;
}

char *HAM_config_guess_HTTP_DOC_ROOT(void)
{
     char  *existing = NULL;

     existing = get_var_as_string(DICT_CONFIG, "HTTP_DOC_ROOT");
     if (*existing)
	  return my_strdup(existing);

     return my_strdup(HAM_HTTP_host_url());
}


char *HAM_config_guess_CGI_DIR(void)
{
     char  *cwd = NULL, *existing = NULL;

     existing = get_var_as_string(DICT_CONFIG, "CGI_DIR");
     if (*existing && fn_exists(existing, "r"))
	  return my_strdup(existing);

     cwd = my_strdup(my_getcwd());
     chrsub(cwd, '\\', '/');
     return cwd;
}

char *HAM_config_guess_DOC_DIR(void)
{
     char  *document_root = NULL, *cwd = NULL, *r = NULL;
     char  *common_names[] = {"public_html", "htdocs", "www", ""};
     int    i = 0;
     char  *existing = NULL;

     existing = get_var_as_string(DICT_CONFIG, "DOC_DIR");
     if (*existing && fn_exists(existing, "r"))
	  return my_strdup(existing);

     cwd = my_getcwd();
     for (i = 0; *common_names[i]; i++) {
	  if ((r = striword(cwd, common_names[i]))) {
	       r += strlen(common_names[i]);
	       return strdupuntil(cwd, r);
	  }
     }

     document_root = getenv("DOCUMENT_ROOT");
     if (document_root && *document_root)
	  return my_strdup(document_root);

     return my_strdup(get_var_as_string(DICT_INPUT, "CONFIG_DOC_DIR"));
}

char *HAM_config_guess_CAT_DIR(void)
{
     char  *home = NULL, *guessed_DOC_DIR = NULL, *guess = NULL, *r = NULL;
     char  *existing = NULL;

     existing = get_var_as_string(DICT_CONFIG, "CAT_DIR");
     if (*existing && fn_exists(existing, "r"))
	  return my_strdup(existing);

     home = getenv("HOME");
     if (home && *home)
	  return dupsprintf("%s/hazel-cat", home);

     guessed_DOC_DIR = HAM_config_guess_DOC_DIR();
     if ((r = strrchr(guessed_DOC_DIR, '/'))) {
	  char *stripped;

	  stripped = strdupuntil(guessed_DOC_DIR, r);
	  guess = dupsprintf("%s/hazel-cat", stripped);
	  my_free(stripped);
     }

     my_free(guessed_DOC_DIR);

     if (!guess)
	  guess = get_var_as_string(DICT_INPUT, "CONFIG_CAT_DIR");

     return my_strdup(guess);
}


char *HAM_config_guess_MAIL_HOST(void)
{
     char  *existing = NULL;

     existing = get_var_as_string(DICT_CONFIG, "MAIL_HOST");
     if (*existing)
	  return my_strdup(existing);

     return my_strdup("localhost");
}

char *HAM_config_guess_MAIL_PATH(void)
{
     char    *pathnames[] = {"/usr/sbin/sendmail", "/usr/lib/sendmail", ""};
     char    *pathname = NULL, *guess = NULL;
     int      idx = 0;
     char    *existing = NULL;

     existing = get_var_as_string(DICT_CONFIG, "MAIL_PATH");
     if (*existing && fn_user_execable(existing))
	  return my_strdup(existing);

     for (idx = 0; *(pathname = pathnames[idx]); idx++) {
	  if (!fn_user_execable(pathname))
	       continue;

	  guess = pathname;
	  break;
     }

     if (!guess)
	  guess = get_var_as_string(DICT_INPUT, "CONFIG_MAIL_PATH");

     return my_strdup(guess);
}

/*******************************************************************/
/***** Initial Configuration Actions *******************************/
/*******************************************************************/

bool_t HAM_route_install_action(const char *action)
{
     char  *error = NULL;

     if ((error = HAM_is_improperly_permed()))
	  HAM_die("The HAM CGI does not appear to possess the operating permissions required to install Hazel (%s).  For information on fixing this, see the Hazel CGI page at <a href=\"%s\">%s</a>.", error, HAZEL_CGI_AND_YOU, HAZEL_CGI_AND_YOU);

     if (strsame(action, "INSTALL_HOME"))
	  HAM_action_install_home();
     else if (strsame(action, "INSTALL_REGISTER_TRIAL"))
	  HAM_action_install_register_trial();
     else if (strsame(action, "INSTALL_CONFIG_KEYS"))
	  HAM_action_install_config_keys();
     else if (strsame(action, "INSTALL_CONFIG_DIRS"))
	  HAM_action_install_config_dirs();
     else if (strsame(action, "INSTALL_CONFIG_HTTP"))
	  HAM_action_install_config_http();
     else if (strsame(action, "INSTALL_CONFIG_MAIL"))
	  HAM_action_install_config_mail();
     else if (strsame(action, "INSTALL_CONFIG_INFO"))
	  HAM_action_install_config_info();
     else if (strsame(action, "INSTALL_DOWNLOAD_CAT"))
	  HAM_action_install_download_cat();
     else if (strsame(action, "INSTALL_DOWNLOAD_DOC"))
	  HAM_action_install_download_doc();
     else if (strsame(action, "INSTALL_DOWNLOAD_CGI"))
	  HAM_action_install_download_cgi("hazel");
     else if (strsame(action, "INSTALL_DOWNLOAD_HAZEL_CGI"))
	  HAM_action_install_download_cgi("hazel");
     else if (strsame(action, "INSTALL_DOWNLOAD_HAM_CGI"))
	  HAM_action_install_download_cgi("ham");
     else if (strsame(action, "INSTALL_HAM_BASE"))
	  HAM_action_install_HAM_base();
     else if (strsame(action, "INSTALL_HAM_CONFIG"))
	  HAM_action_install_HAM_config();
     else if (strsame(action, "INSTALL_HAM_FINISHED"))
	  HAM_action_install_HAM_finished();
     else if (!HAM_has_been_installed()) /** start over **/
	  HAM_action_install_home();
     else 
	  return FALSE;

     return TRUE;
}

void HAM_action_install_home(void)
{
     char  *output = NULL, *note = NULL;

     note = dupsprintf("<p>Welcome to Hazel's Admin Module -- HAM!  HAM will fetch everything you need to run a Hazel catalog.</p>\n\n");
     output = HAM_build_form_install_home(note);
     my_free(note);

     if (output) {
	  HAM_printf("%s", output);
	  my_free(output);
     }
}

char *HAM_build_form_install_home(const char *note)
{
     char    *tmp = NULL;
     Stream  *html = NULL;

     html = new_stream(MY_MAX_STRING);

     tmp = HAM_HTML_head("HAM Install: Home", NULL);
     stream_puts(html, tmp);
     my_free(tmp);

     if (note)
	  stream_puts(html, note);

     stream_printf(html, "<form method=\"GET\" action=\"%s\">\n",
		   HAM_HTML_form_action_url());
     stream_puts(html, "<p>If you don't already have Hazel installed, click the button below to begin. HAM will step you through everything from the trial registration (if necessary), to installing Hazel, to setting up the rest of your HAM.</p>\n");
     stream_puts(html, "<p><input type=\"submit\" name=\"Action_Install_Register_Trial\" value=\"Everything\"></p>\n");
     stream_puts(html, "<p>If you've already installed Hazel and just want to add HAM, click below.</p>\n");
     stream_puts(html, "<p><input type=\"submit\" name=\"Action_Install_HAM_Config\" value=\"HAM Only\"></p>\n");
     stream_puts(html, "</form>\n");

     tmp = HAM_HTML_foot();
     stream_puts(html, tmp);
     my_free(tmp);

     return empty_stream(html);
}

/*
 * Return a Var containing hazel.config KEY:VAL pairs for a
 * new serial number and standard trial keys, fetched from
 * the Netsville server.
 * 
 * If there was a failure, it will be indicated in a returned
 * ERROR field within the Var.
 */
Var *HAM_fetch_trial_keys(char *querystring)
{
     char  *request = NULL, *error = NULL;
     Var   *updated = NULL;
     HTTP_Output *ho = NULL;

     request = dupsprintf("%s?%s", HAZEL_TRIAL_REQUEST_PATH, querystring);
     ho = HTTP_fetch_url_binary(HAZEL_TRIAL_REQUEST_HOST, 80, request);
     my_free(request);

     if (ho->error)
	  error = dupsprintf("Failed to fetch trial keys: %s", ho->error);
     else if ((ho->status < 200) || (ho->status > 299))
	  error = dupsprintf("Failed to fetch trial keys: HTTP %d %s",
			     ho->status, ho->reason);
     else
	  error = NULL;

     if (error) {
	  updated = new_var(NULL);
	  set_var(updated, "ERROR", TYPE_STR, error);
     } else {
	  updated = HTTP_Output_to_var(ho);
     }

     free_HTTP_Output(ho);

     return updated;
}


void HAM_action_install_register_trial(void)
{
     Var     *fetched = NULL, *updated = NULL;
     char    *tmp = NULL, *output = NULL;
     bool_t   allgood = TRUE;
     List    *errs = NULL;
     Stream  *errstream = NULL, *querystream = NULL;
     char    *fieldnames[] = {"COMPANY_NAME", "COMPANY_STREET", "COMPANY_CITY", "COMPANY_STATE", "COMPANY_POSTAL_CODE", "COMPANY_COUNTRY", "CONTACT_NAME", "CONTACT_EMAIL", "CONTACT_PHONE", "CONTACT_FAX", ""};
     char    *fieldname = NULL, *fetchname = NULL, *encoded = NULL;
     int      idx = 0;
     char    *error = NULL, *result = NULL;
     List    *configupdated = NULL;

     errs = new_list(1);

     for (idx = 0; *(fieldname = fieldnames[idx]); idx++) {
	  fetchname = dupsprintf("TRIAL_%s", fieldname);

	  fetched = get_var(DICT_INPUT, fetchname);
	  if (!fetched)
	       allgood = FALSE; /* one of the required fields not submitted */
	  else if (*(tmp = var_as_string(fetched))) {
	       if (!querystream)
		    querystream = new_stream(1);
	       else
		    stream_putc(querystream, '&');

	       encoded = Hazel_url_encode(tmp);
	       stream_printf(querystream, "%s=%s", fieldname, encoded);
	       my_free(encoded);
	  }

	  my_free(fetchname);
     }

     if (querystream) {
	  char  *querystring = NULL;

	  stream_puts(querystream, "&REFID=ham");
	  stream_puts(querystream, "&SUBMIT_ACTION_AGREE=Yes");
	  stream_puts(querystream, "&REFERRED_BY=HAM");

	  querystring = empty_stream(querystream);
	  updated = HAM_fetch_trial_keys(querystring);
	  my_free(querystring);

	  if (!updated)
	       list_append(errs, create_value(TYPE_STR, my_strdup("Failed to parse new trial keys.")));
	  else if (*(error = get_var_as_string(updated, "ERROR")))
	       list_append(errs, create_value(TYPE_STR, my_strdup(error)));
	  else {
	       /* Here we will attempt to save the merchant from later
	        * re-inputting certain fields. */
	       if (!get_var_as_boolean(DICT_CONFIG, "STORE_NAME"))
		    set_var(updated, "STORE_NAME", TYPE_STR, my_strdup(get_var_as_string(DICT_INPUT, "TRIAL_COMPANY_NAME")));
	       if (!get_var_as_boolean(DICT_CONFIG, "STORE_ADDRESS1"))
		    set_var(updated, "STORE_ADDRESS1", TYPE_STR, my_strdup(get_var_as_string(DICT_INPUT, "TRIAL_COMPANY_STREET")));
	       if (!get_var_as_boolean(DICT_CONFIG, "STORE_ADDRESS2"))
		    set_var(updated, "STORE_ADDRESS2", TYPE_STR, dupsprintf("%s, %s %s", get_var_as_string(DICT_INPUT, "TRIAL_COMPANY_CITY"), get_var_as_string(DICT_INPUT, "TRIAL_COMPANY_STATE"), get_var_as_string(DICT_INPUT, "TRIAL_COMPANY_POSTAL_CODE"), get_var_as_string(DICT_INPUT, "TRIAL_COMPANY_COUNTRY")));
	       if (!get_var_as_boolean(DICT_CONFIG, "STORE_EMAIL"))
		    set_var(updated, "STORE_EMAIL", TYPE_STR, my_strdup(get_var_as_string(DICT_INPUT, "TRIAL_CONTACT_EMAIL")));
	       if (!get_var_as_boolean(DICT_CONFIG, "STORE_PHONE"))
		    set_var(updated, "STORE_PHONE", TYPE_STR, my_strdup(get_var_as_string(DICT_INPUT, "TRIAL_CONTACT_PHONE")));
	       if (!get_var_as_boolean(DICT_CONFIG, "STORE_FAX"))
		    set_var(updated, "STORE_FAX", TYPE_STR, my_strdup(get_var_as_string(DICT_INPUT, "TRIAL_CONTACT_FAX")));

	       /** This ignores any messages; I guess we assume it worked? **/
	       configupdated = HAM_update_config(updated, &result);
	       if (configupdated)
		    free_list(configupdated);
	       nuke_var(updated);

	       /** refill the config dictionary by reloading hazel.config **/
	       fill_config();
	  }
     }

     errstream = HAM_HTML_enlist_errors_input(errs);
     if (errstream) {
	  char  *emptied;

	  emptied = empty_stream(errstream);
	  output = HAM_build_form_install_register_trial(emptied);
	  my_free(emptied);
     } else if (allgood) {
	  HAM_action_install_config_keys();
     } else {
	  output = HAM_build_form_install_register_trial("<p>This form can be used to fetch a free 30-day trial from the Hazel registration server.</p>\n\n");
     }

     if (output) {
	  HAM_printf("%s", output);
	  my_free(output);
     }

     free_list(errs);
}


char *HAM_build_form_install_register_trial(const char *note)
{
     char    *tmp = NULL;
     Stream  *html = NULL;

     /* Ask for primary configuration directory paths. */

     html = new_stream(MY_MAX_STRING);

     tmp = HAM_HTML_head("HAM Install: Trial Registration", NULL);
     stream_puts(html, tmp);
     my_free(tmp);

     if (note)
	  stream_puts(html, note);

     stream_printf(html, "<form method=\"GET\" action=\"%s\">\n",
		   HAM_HTML_form_action_url());

     stream_puts(html, "<p>First, enter the name of your business or organization, and its address.</p>\n");
     stream_puts(html, "<table border=\"1\" cellpadding=\"3\">\n");
     stream_puts(html, "<tr><td bgcolor=\"white\">Organization Name</td><td><input type=\"text\" size=\"40\"  name=\"TRIAL_COMPANY_NAME\" value=\"\"></td>\n\n</tr>");
     stream_puts(html, "<tr><td bgcolor=\"white\">Street Address</td><td><input type=\"text\" size=\"40\"  name=\"TRIAL_COMPANY_STREET\" value=\"\"></td></tr>\n\n");
     stream_puts(html, "<tr><td bgcolor=\"white\">City</td><td><input type=\"text\" size=\"40\"  name=\"TRIAL_COMPANY_CITY\" value=\"\"></td></tr>\n\n");
     stream_puts(html, "<tr><td bgcolor=\"white\">State</td><td><input type=\"text\" size=\"40\"  name=\"TRIAL_COMPANY_STATE\" value=\"\"></td></tr>\n\n");
     stream_puts(html, "<tr><td bgcolor=\"white\">Postal Code</td><td><input type=\"text\" size=\"40\"  name=\"TRIAL_COMPANY_POSTAL_CODE\" value=\"\"></td></tr>\n\n");
     stream_puts(html, "<tr><td bgcolor=\"white\">Country</td><td><input type=\"text\" size=\"40\"  name=\"TRIAL_COMPANY_COUNTRY\" value=\"US\"></td></tr>\n\n");
     stream_puts(html, "</table>\n");

     stream_puts(html, "<p>Next, enter your contact information.</p>\n");
     stream_puts(html, "<table border=\"1\">\n");
     stream_puts(html, "<tr><td bgcolor=\"white\">Contact Name</td><td><input type=\"text\" size=\"40\"  name=\"TRIAL_CONTACT_NAME\" value=\"\"></td>\n\n</tr>");
     stream_puts(html, "<tr><td bgcolor=\"white\">E-mail</td><td><input type=\"text\" size=\"40\"  name=\"TRIAL_CONTACT_EMAIL\" value=\"\"></td>\n\n</tr>");
     stream_puts(html, "<tr><td bgcolor=\"white\">Phone</td><td><input type=\"text\" size=\"40\"  name=\"TRIAL_CONTACT_PHONE\" value=\"\"></td>\n\n</tr>");
     stream_puts(html, "<tr><td bgcolor=\"white\">Fax</td><td><input type=\"text\" size=\"40\"  name=\"TRIAL_CONTACT_FAX\" value=\"\"></td>\n\n</tr>");
     stream_puts(html, "</table>\n");

     stream_puts(html, "<p><input type=\"submit\" name=\"Action_Install_Register_Trial\" value=\"Receive Trial Keys\"></p>\n");
     stream_puts(html, "<p>Click the button above to submit the information to our registration server and receive your 30-day trial keys.</p>\n\n");

     stream_puts(html, "<p><input type=\"submit\" name=\"Action_Install_Config_Keys\" value=\"Enter Trial Keys\"></p>\n");
     stream_puts(html, "<p>If you already have trial or registered keys, click the above button to enter them manually.</p>\n\n");
     stream_puts(html, "</form>\n");

     tmp = HAM_HTML_foot();
     stream_puts(html, tmp);
     my_free(tmp);

     return empty_stream(html);
}


void HAM_action_install_config_keys(void)
{
     Var     *fetched = NULL, *updated = NULL;
     char    *tmp = NULL, *output = NULL, *serno = NULL;
     bool_t   allgood = TRUE, gothard = FALSE, gotsoft = FALSE;
     bool_t   ishard = FALSE, issoft = FALSE, gotsomething = FALSE;
     List    *errs = NULL;
     Stream  *errstream = NULL;
     char    *fieldnames[] = {"H4_HARDGOODS_KEY", "H4_SOFTGOODS_KEY", "H3_HARDGOODS_KEY", "H3_SOFTGOODS_KEY", "SEARCH_KEY", "OPTIONS_KEY", ""};
     int      fieldsyms[]  = {KEY_HARDGOODS, KEY_SOFTGOODS, KEY_HARDGOODS_H3, KEY_SOFTGOODS_H3, KEY_SEARCH, KEY_OPTIONS};
     char    *fieldname = NULL, *fetchname = NULL;
     int      idx = 0;
     char    *result = NULL;

     updated = new_var(NULL);
     errs = new_list(1);

     fetched = get_var(DICT_INPUT, "CONFIG_HAZEL_SERNO");
     if (!fetched)
	  allgood = FALSE; /* not even passed */
     else if (*(tmp = var_as_string(fetched))) {
	  int i = 0;

	  if (strlen(tmp) != 10)
	       list_append(errs, create_value(TYPE_STR, my_strdup("HAZEL_SERNO is not exactly 10 characters in length.")));

	  for (i = 0; tmp[i]; i++) {
	       if (!isdigit(tmp[i])) {
		    list_append(errs, create_value(TYPE_STR, my_strdup("HAZEL_SERNO contains non-numeric characters.")));
		    break;
	       }
	  }

	  set_var(DICT_CONFIG, "HAZEL_SERNO", TYPE_STR, my_strdup(tmp));
	  set_var(updated, "HAZEL_SERNO", TYPE_STR, my_strdup(tmp));
	  serno = my_strdup(tmp);

	  gotsomething = TRUE;
     } else {
	  list_append(errs, create_value(TYPE_STR, my_strdup("You didn't enter your HAZEL_SERNO.")));
     }

     for (idx = 0; *(fieldname = fieldnames[idx]); idx++) {
	  fetchname = dupsprintf("CONFIG_%s", fieldname);

	  ishard = strstr(fieldname, "HARD") ? TRUE : FALSE;
	  issoft = strstr(fieldname, "SOFT") ? TRUE : FALSE;

	  fetched = get_var(DICT_INPUT, fetchname);
	  if (!fetched) {
	       ;
	  } else if (*(tmp = var_as_string(fetched))) {
	       KeyResult  *kr;
	       int         result;
	       char       *oldval;

	       kr = new_key_result(fieldsyms[idx]);
	       inspect_any_key(serno, tmp, kr);
	       result = (kr->checked >= HZKEY_OK) && (kr->sec_left);

	       oldval = my_strdup(get_var_as_string(DICT_CONFIG, fieldname));
	       set_var(DICT_CONFIG, fieldname, TYPE_STR, my_strdup(tmp));

	       if (ishard && result) {
		    gothard = TRUE;
		    set_var(updated, fieldname, TYPE_STR, my_strdup(tmp));
	       }
	       else if (issoft && result) {
		    gotsoft = TRUE;
		    set_var(updated, fieldname, TYPE_STR, my_strdup(tmp));
	       }
	       else if (!result)
		    list_append(errs, create_value(TYPE_STR, dupsprintf("%s is %s.", fieldname, describe_key_result(kr))));
	       else
		    set_var(updated, fieldname, TYPE_STR, my_strdup(tmp));

	       set_var(DICT_CONFIG, fieldname, TYPE_STR, oldval);
	       free_key_result(kr);

	       gotsomething = TRUE;
	  }

	  my_free(fetchname);
     }

     if (gotsomething && !(gothard || gotsoft)) {
	  list_append(errs, create_value(TYPE_STR, my_strdup("At least a hardgoods or softgoods key must be entered.")));
     } else {
	  if (gothard && !get_var_as_boolean(DICT_CONFIG, "HARDGOODS_KEY") && 
	     *(tmp = get_var_as_string(updated, "H3_HARDGOODS_KEY")))
	       set_var(updated, "HARDGOODS_KEY", TYPE_STR, my_strdup(tmp));

	  if (gotsoft && !get_var_as_boolean(DICT_CONFIG, "SOFTGOODS_KEY") && 
	     *(tmp = get_var_as_string(updated, "H3_SOFTGOODS_KEY")))
	       set_var(updated, "SOFTGOODS_KEY", TYPE_STR, my_strdup(tmp));
     }

     HAM_update_config(updated, &result);
     if (result) {
	  list_append(errs, create_value(TYPE_STR, my_strdup(result)));
	  my_free(result);
     }

     nuke_var(updated);

     errstream = HAM_HTML_enlist_errors_input(errs);
     if (errstream) {
	  char  *emptied = NULL;

	  emptied = empty_stream(errstream);
	  output = HAM_build_form_install_config_keys(emptied);
	  my_free(emptied);
     } else if (allgood) {
	  HAM_action_install_config_dirs();
     } else {
	  output = HAM_build_form_install_config_keys("<p>Welcome to HAM -- Hazel's Administration Module!  The three fields below are required before any further configuration of your catalog can begin.  Each specifies a directory path on your server which will hold some of Hazel's operating data.</p>\n\n");
     }

     if (output) {
	  HAM_printf("%s", output);
	  my_free(output);
     }

     if (serno)
	  my_free(serno);

     free_list(errs);
}


char *HAM_build_form_install_config_keys(const char *note)
{
     char    *guess = NULL, *guess2 = NULL, *tmp = NULL;
     Stream  *html = NULL;

     /* Ask for primary configuration directory paths. */

     html = new_stream(MY_MAX_STRING);

     tmp = HAM_HTML_head("HAM Install: License Keys", NULL);
     stream_puts(html, tmp);
     my_free(tmp);

     if (note)
	  stream_puts(html, note);

     stream_printf(html, "<form method=\"POST\" action=\"%s\">\n",
		   HAM_HTML_form_action_url());

     guess = HAM_config_guess_anything("HAZEL_SERNO", "");
     stream_puts(html, "<p>The first field is <span class=\"keyname\">HAZEL_SERNO</span>.  This is the serial number assigned to you when you downloaded a trial or purchased Hazel.  It is a 10-digit number.  Get to know and love this number; you'll use it in interactions with Hazel support and for purchasing any upgrades.</p>\n");
     stream_printf(html, "<input type=\"text\" size=\"10\" maxlength=\"10\" name=\"CONFIG_HAZEL_SERNO\" value=\"%s\">\n\n", guess);
     my_free(guess);

     stream_puts(html, "<p>At this point, you'll have to decide whether you'll be using Hazel version 3 or 4.  If you applied for a trial download, you probably received keys for both.  Generally, the sample catalog installed will be switchable between both versions, but as you learn more about Hazel, you might find yourself using H4 elements which won't be available in H3.</p>");
     stream_puts(html, "<p>H4 has the most features (including those which were optional in H3), and it is the primary development track for Hazel.</p>\n"); 
     /*stream_puts(html, "<p>If money is your primary concern, H4 costs about a thousand dollars more than H3. If you don't want to spend that much right now, you're better off sticking with H3. (You can always upgrade later.)</p>\n");*/

     stream_puts(html, "<h2>Hazel 3</h2>\n");
     stream_puts(html, "<p>If you plan to use Hazel version 3, fill in the keys under this section.  If you plan to use Hazel 4, skip to the next section.</p>\n");

     guess = HAM_config_guess_anything("HARDGOODS_KEY", "");
     stream_puts(html, "<p>First up is your <span class=\"keyname\">HARDGOODS_KEY</span>.  This series of apparently nonsensical numbers and letters is tied to your serial number.  If Hazel considers it valid, she activates the <dfn>hardgoods</dfn> capabilities of your Hazel catalog.  Hardgoods are shippable items, as opposed to <dfn>softgoods</dfn>, which are digital goods immediately downloadable.</p>\n");
     stream_printf(html, "<span class=\"keyname\">H3_HARDGOODS_KEY</span> <input type=\"text\" size=\"80\" name=\"CONFIG_H3_HARDGOODS_KEY\" value=\"%s\">\n\n", guess);
     my_free(guess);

     guess = HAM_config_guess_anything("SOFTGOODS_KEY", "");
     stream_puts(html, "<p>A valid <span class=\"keyname\">SOFTGOODS_KEY</span> activates Hazel's ability to allow immediate download of digital content (pictures, e-books, music, etc.) when an order is submitted.  If you have a softgoods key and/or plan to use softgoods, enter it below.</p>\n");
     stream_printf(html, "<span class=\"keyname\">H3_SOFTGOODS_KEY</span> <input type=\"text\" size=\"80\" name=\"CONFIG_H3_SOFTGOODS_KEY\" value=\"%s\">\n\n", guess);
     my_free(guess);

     guess = HAM_config_guess_anything("SEARCH_KEY", "");
     stream_puts(html, "<p>Hazel's <span class=\"keyname\">SEARCH_KEY</span> enables features which allow you and your customers to search the contents of your products file.</p>\n");
     stream_printf(html, "<span class=\"keyname\">SEARCH_KEY</span> <input type=\"text\" size=\"80\" name=\"CONFIG_SEARCH_KEY\" value=\"%s\">\n\n", guess);
     my_free(guess);

     guess = HAM_config_guess_anything("OPTIONS_KEY", "");
     stream_puts(html, "<p>Finally, the <span class=\"keyname\">OPTIONS_KEY</span> enables the selling of multiple optioned permutations of each SKUID (such as colors, sizes, etc.)</p>\n");
     stream_printf(html, "<span class=\"keyname\">OPTIONS_KEY</span>  <input type=\"text\" size=\"80\" name=\"CONFIG_OPTIONS_KEY\" value=\"%s\">\n\n", guess);
     my_free(guess);

     stream_puts(html, "<h2>Hazel 4</h2>\n");
     stream_puts(html, "<p>If you plan to use Hazel version 4, fill in your hardgoods key under this section.</p>\n");

     guess2 = HAM_config_guess_anything("H4_HARDGOODS_KEY", "");
     stream_puts(html, "<p>Enter your <span class=\"keyname\">HARDGOODS_KEY</span>.  If Hazel considers it valid, she activates the <dfn>hardgoods</dfn> capabilities of your Hazel catalog.  Hardgoods are shippable items, as opposed to <dfn>softgoods</dfn>, which are digital goods immediately downloadable.</p>\n");
     stream_printf(html, "<span class=\"keyname\">H4_HARDGOODS_KEY</span> <input type=\"text\" size=\"80\" name=\"CONFIG_H4_HARDGOODS_KEY\" value=\"%s\">\n\n", guess2);
     my_free(guess2);

     stream_puts(html, "<p><em>The functionality provided by the <span class=\"keyname\">SOFTGOODS_KEY</span>, <span class=\"keyname\">SEARCH_KEY</span> and <span class=\"keyname\">OPTIONS_KEY</span> in H3 is included with H4, so there's no need to enter those keys.</em></p>\n");

     stream_puts(html, "<p><input type=\"submit\" name=\"Action_Install_Config_Keys\" value=\"Next\"></p>\n");
     stream_puts(html, "<p>Click the button above to submit your input for validation by the HAM.</p>\n\n");
     stream_puts(html, "</form>\n");

     tmp = HAM_HTML_foot();
     stream_puts(html, tmp);
     my_free(tmp);

     return empty_stream(html);
}

void HAM_action_install_config_dirs(void)
{
     char    *fieldnames[] = {"CGI_DIR", "DOC_DIR", "CAT_DIR", ""};
     char    *fieldname = NULL, *fetchname = NULL;
     bool_t   openrx[] = {TRUE, TRUE, FALSE};
     int      idx = 0;
     Var     *fetched = NULL, *updated = NULL;
     char    *tmp = NULL, *output = NULL;
     bool_t   allgood = TRUE;
     List    *errs = NULL;
     Stream  *errstream = NULL;

     updated = new_var(NULL);
     errs = new_list(1);

     for (idx = 0; *(fieldname = fieldnames[idx]); idx++) {
	  fetchname = dupsprintf("CONFIG_%s", fieldname);

	  fetched = get_var(DICT_INPUT, fetchname);
	  if (!fetched) {
	       allgood = FALSE; /* not even passed */
	  } else if (*(tmp = var_as_string(fetched))) {
	       char *err = NULL;

	       chrsub(tmp, '\\', '/');

	       err = HAM_ensure_dir_exists(tmp, openrx[idx]);
	       if (err) {
		    list_append(errs, create_value(TYPE_STR, dupsprintf("%s: %s", fieldname, err)));
		    my_free(err);
	       } else {
		    set_var(updated, fieldname, TYPE_STR, my_strdup(tmp));
	       }
	  } else {
	       list_append(errs, create_value(TYPE_STR, dupsprintf("You didn't enter your %s.", fieldname)));
	  }

	  my_free(fetchname);
     }

     /** Take this opportunity to set some no-brainers. **/
     if (!get_var_as_boolean(DICT_CONFIG, "HAZEL_NAME")) {
#ifdef WIN32
	  set_var(updated, "HAZEL_NAME", TYPE_STR, my_strdup("hazel.exe"));
#else
	  set_var(updated, "HAZEL_NAME", TYPE_STR, my_strdup("hazel.cgi"));
#endif
     }

     if (!get_var_as_boolean(DICT_CONFIG, "START_PAGE"))
	  set_var(updated, "START_PAGE", TYPE_STR, my_strdup("start.html"));

     HAM_update_config(updated, &tmp);
     nuke_var(updated);

     errstream = HAM_HTML_enlist_errors_input(errs);
     if (errstream) {
	  char  *emptied = NULL;

	  emptied = empty_stream(errstream);
	  output = HAM_build_form_install_config_dirs(emptied);
	  my_free(emptied);
     } else if (allgood) {
	  HAM_action_install_config_http();
     } else {
	  output = HAM_build_form_install_config_dirs("<p>Now that we have \
your serial number and valid keys, the next step is to tell Hazel where to \
find your catalog information. The three fields below are required before \
any further configuration of your catalog can begin. Each specifies a \
directory path on your server which will hold some of Hazel's operating \
data.</p>\n\n");
     }

     if (output) {
	  HAM_printf("%s", output);
	  my_free(output);
     }

     free_list(errs);
}


char *HAM_build_form_install_config_dirs(const char *note)
{
     char    *guess = NULL, *tmp = NULL;
     Stream  *html = NULL;

     /* Grab the requisite CAT_DIR, DOC_DIR.  We can imply the CGI_DIR
      * from our current directory, but present it anyway. */

     html = new_stream(MY_MAX_STRING);

     tmp = HAM_HTML_head("HAM Install: Directory Configuration", NULL);
     stream_puts(html, tmp);
     my_free(tmp);

     if (note)
	  stream_puts(html, note);

     stream_printf(html, "<form method=\"POST\" action=\"%s\">\n",
		   HAM_HTML_form_action_url());

     guess = HAM_config_guess_CGI_DIR();
     stream_puts(html, "<p>The first field is <span class=\"keyname\">CGI_DIR</span>.  It has been filled in below with the \"current working directory.\"  That is, where this HAM program thinks it is located on your server right now.  You should not change the default value unless you are certain it is incorrect.</p>\n");
     stream_printf(html, "<input type=\"text\" size=\"80\" name=\"CONFIG_CGI_DIR\" value=\"%s\">\n\n", guess);
     my_free(guess);

     guess = HAM_config_guess_DOC_DIR();
     stream_puts(html, "<p>The next field is <span class=\"keyname\">DOC_DIR</span>.  This is where most of your store's HTML files are stored.  Usually, this is the same as your web site's server root.</p>\n");
     stream_printf(html, "<input type=\"text\" size=\"80\" name=\"CONFIG_DOC_DIR\" value=\"%s\">\n\n", guess);
     my_free(guess);

     guess = HAM_config_guess_CAT_DIR();
     stream_puts(html, "<p>The last field is <span class=\"keyname\">CAT_DIR</span>.  This is where most of your store's catalog configuration will be stored, including your products file, templates for the checkout process, rules for shipping, and temporary shopper information.  It should <em>not</em> be visible from the web.  Only Hazel needs to read from (and write to) this directory.</p>\n");
     stream_printf(html, "<input type=\"text\" size=\"80\" name=\"CONFIG_CAT_DIR\" value=\"%s\">\n\n", guess);

     stream_puts(html, "<p><input type=\"submit\" name=\"Action_Install_Config_Dirs\" value=\"Next\"></p>\n");
     stream_puts(html, "<p>Click the button above to submit your input for validation by the HAM.</p>\n\n");

     stream_puts(html, "</form>\n");

     tmp = HAM_HTML_foot();
     stream_puts(html, tmp);
     my_free(tmp);

     return empty_stream(html);
}


void HAM_action_install_config_http(void)
{
     char    *fieldnames[] = {"HTTP_CGI_BIN", "HTTP_DOC_ROOT", ""};
     char    *fieldname = NULL, *fetchname = NULL;
     int      idx = 0;
     Var     *fetched = NULL, *updated = NULL;
     char    *tmp = NULL, *output = NULL;
     bool_t   allgood = TRUE;
     List    *errs = NULL;
     Stream  *errstream = NULL;

     updated = new_var(NULL);
     errs = new_list(1);

     for (idx = 0; *(fieldname = fieldnames[idx]); idx++) {
	  fetchname = dupsprintf("CONFIG_%s", fieldname);

	  fetched = get_var(DICT_INPUT, fetchname);
	  if (!fetched)
	       allgood = FALSE; /* not even passed */
	  else if (*(tmp = var_as_string(fetched))) {

	       if (!stribeg(tmp, "http://")) {
		    if (stribeg(tmp, "https://"))
			 list_append(errs, create_value(TYPE_STR, dupsprintf("The %s you entered starts with \"https://\", indicating an SSL (secure) URL, which is probably not what you want.  Please enter a fully qualified nonsecure URL.  If you really wanted an SSL URL, fake a nonsecure URL right now and edit %s (and set HTTPS_ALWAYS) manually later.", fieldname, fieldname)));
		    else
			 list_append(errs, create_value(TYPE_STR, dupsprintf("The %s you entered doesn't start with \"http://\"; try again with a fully qualified URL.", fieldname)));
	       } else {
		    set_var(updated, fieldname, TYPE_STR, my_strdup(tmp));
	       }
	  } else {
	       list_append(errs, create_value(TYPE_STR, dupsprintf("You didn't enter your %s.", fieldname)));
	  }

	  my_free(fetchname);
     }

     HAM_update_config(updated, &tmp);
     nuke_var(updated);

     errstream = HAM_HTML_enlist_errors_input(errs);
     if (errstream) {
	  char  *emptied = NULL;

	  emptied = empty_stream(errstream);
	  output = HAM_build_form_install_config_http(emptied);
	  my_free(emptied);
     } else if (allgood) {
	  HAM_action_install_config_mail();
     } else {
	  output = HAM_build_form_install_config_http("<p>Now that we have the file paths to various Hazel parts on your server, we need the corresponding <em>web</em> paths for two of them.</p>\n\n");
     }

     if (output) {
	  HAM_printf("%s", output);
	  my_free(output);
     }

     free_list(errs);
}

/* 
 * Ask for URL used by Hazel.
*/
char *HAM_build_form_install_config_http(const char *note)
{
     char    *guess = NULL, *tmp = NULL;
     Stream  *html = NULL;

     html = new_stream(MY_MAX_STRING);

     tmp = HAM_HTML_head("HAM Install: URL Configuration", NULL);
     stream_puts(html, tmp);
     my_free(tmp);

     if (note)
	  stream_puts(html, note);

     stream_printf(html, "<form method=\"POST\" action=\"%s\">\n",
		   HAM_HTML_form_action_url());

     guess = HAM_config_guess_HTTP_CGI_BIN();
     stream_puts(html, "<p>First we need your <span class=\"keyname\">HTTP_CGI_BIN</span>.  This is the URL to the directory which will contain the Hazel program herself, and corresponds to the <span class=\"keyname\">CGI_DIR</span> file path entered in the previous step.  That directory is also where the HAM goes, so if HAM has been working thus far, then there's a damn good chance the value below is already correct and you needn't change it.</p>\n");
     stream_puts(html, "<p><em>An exception-- if you called HAM through a secure connection, then the URL shown below should probably be changed to its nonsecure counterpart.</em></p>\n");
     stream_printf(html, "<input type=\"text\" size=\"80\" name=\"CONFIG_HTTP_CGI_BIN\" value=\"%s\">\n\n", guess);
     my_free(guess);

     guess = HAM_config_guess_HTTP_DOC_ROOT();
     stream_puts(html, "<p>Next up is your <span class=\"keyname\">HTTP_DOC_ROOT</span>.  This is the URL to the directory which will contain any documents and images you plan to use in your Hazel catalog.  It should correspond to the <span class=\"keyname\">DOC_DIR</span> field entered in the last step, which is where HAM dumped the default Hazel catalog documents.</p>\n");
     stream_printf(html, "<input type=\"text\" size=\"80\" name=\"CONFIG_HTTP_DOC_ROOT\" value=\"%s\">\n\n", guess);
     my_free(guess);

     stream_puts(html, "<p><input type=\"submit\" name=\"Action_Install_Config_HTTP\" value=\"Next\"></p>\n");
     stream_puts(html, "<p>Click the button above to submit your input for validation by the HAM.</p>\n\n");
     stream_puts(html, "</form>\n");

     tmp = HAM_HTML_foot();
     stream_puts(html, tmp);
     my_free(tmp);

     return empty_stream(html);
}

void HAM_action_install_config_mail(void)
{
     char    *fieldname = NULL, *fetchname = NULL;
     Var     *fetched = NULL, *updated = NULL;
     char    *tmp = NULL, *output = NULL;
     bool_t   allgood = TRUE;
     List    *errs = NULL;
     Stream  *errstream = NULL;

     updated = new_var(NULL);
     errs = new_list(1);

#ifdef WIN32
     fieldname = "MAIL_HOST";
     fetchname = dupsprintf("CONFIG_%s", fieldname);

     fetched = get_var(DICT_INPUT, fetchname);
     if (!fetched)
	  allgood = FALSE; /* not even passed */
     else if (*(tmp = var_as_string(fetched)))
	  /* we just assume it's good; we could try to connect... */
	  set_var(updated, fieldname, TYPE_STR, my_strdup(tmp));
     else
	  list_append(errs, create_value(TYPE_STR, dupsprintf("You didn't enter your %s.", fieldname)));

     my_free(fetchname);
#else
     fieldname = "MAIL_PATH";
     fetchname = dupsprintf("CONFIG_%s", fieldname);

     fetched = get_var(DICT_INPUT, fetchname);
     if (!fetched) {
	  allgood = FALSE; /* not even passed */
     } else if (*(tmp = var_as_string(fetched))) {
	  if (!fn_exists(tmp, "r"))
	       list_append(errs, create_value(TYPE_STR, dupsprintf("The %s you entered does not exist.", fieldname)));
	  else if (!fn_user_execable(tmp))
	       list_append(errs, create_value(TYPE_STR, dupsprintf("The %s you entered exists, but is not executable (\"runnable\") by the current user.", fieldname)));
	  else
	       set_var(updated, fieldname, TYPE_STR, my_strdup(tmp));
     } else {
	  list_append(errs, create_value(TYPE_STR, dupsprintf("You didn't enter your %s.", fieldname)));
     }

     my_free(fetchname);
#endif

     HAM_update_config(updated, &tmp);
     nuke_var(updated);

     errstream = HAM_HTML_enlist_errors_input(errs);
     if (errstream) {
	  char  *emptied = NULL;

	  emptied = empty_stream(errstream);
	  output = HAM_build_form_install_config_mail(emptied);
	  my_free(emptied);
     } else if (allgood) {
	  HAM_action_install_config_info();
     } else {
	  output = HAM_build_form_install_config_mail("<p>Hazel sends email upon completion of an order.  Before we ask to whom the email is sent, we need to know how to send email from your server.</p>\n\n");
     }

     if (output) {
	  HAM_printf("%s", output);
	  my_free(output);
     }

     free_list(errs);
}


/*
 *  Ask for mail paths/hosts used by Hazel.
 */
char *HAM_build_form_install_config_mail(const char *note)
{
     char    *guess = NULL, *tmp = NULL;
     Stream  *html = NULL;

     html = new_stream(MY_MAX_STRING);

     tmp = HAM_HTML_head("HAM Install: Mail Configuration", NULL);
     stream_puts(html, tmp);
     my_free(tmp);

     if (note)
	  stream_puts(html, note);

     stream_printf(html, "<form method=\"POST\" action=\"%s\">\n",
		   HAM_HTML_form_action_url());

#ifdef WIN32
     guess = HAM_config_guess_MAIL_HOST();
     stream_puts(html, "<p>For Windows servers, Hazel contacts a mail server on your network to send her outgoing email.  This server name is stored in <span class=\"keyname\">MAIL_HOST</span>.  Ask your system administrator for a mail host through which you are allowed to send outgoing email.</p>\n");
     stream_printf(html, "<input type=\"text\" size=\"80\" name=\"CONFIG_MAIL_HOST\" value=\"%s\">\n\n", guess);
     my_free(guess);
#else
     guess = HAM_config_guess_MAIL_PATH();
     stream_puts(html, "<p>For Unix-based servers, Hazel uses a mail agent on your server to send her outgoing email.  This program is usually named <tt>sendmail</tt> and its full path is stored in Hazel's <span class=\"keyname\">MAIL_PATH</span> config field.  Ask your system administrator for the location of your server's <tt>sendmail</tt> or similiar program.</p>\n");
     if (*guess)
	  stream_puts(html, "<p>The guess appearing below exists and is executable by the current user, so is probably the right answer.  Don't change it unless you're sure it's wrong.</p>\n");
     stream_printf(html, "<input type=\"text\" size=\"80\" name=\"CONFIG_MAIL_PATH\" value=\"%s\">\n\n", guess);
     my_free(guess);
#endif

     stream_puts(html, "<p><input type=\"submit\" name=\"Action_Install_Config_Mail\" value=\"Next\"></p>\n");
     stream_puts(html, "<p>Click the button above to submit your input for validation by the HAM.</p>\n\n");
     stream_puts(html, "</form>\n");

     tmp = HAM_HTML_foot();
     stream_puts(html, tmp);
     my_free(tmp);

     return empty_stream(html);
}

void HAM_action_install_config_info(void)
{
     char    *fieldnames[] = {
	  "STORE_NAME", "STORE_PHONE", "STORE_FAX", 
          "STORE_EMAIL", "STORE_HOMEPAGE", "STORE_ADDRESS1", 
          "STORE_ADDRESS2", ""
     };
     char    *fieldname = NULL, *fetchname = NULL;
     int      idx = 0;
     Var     *fetched = NULL, *updated = NULL;
     char    *tmp = NULL, *output = NULL;
     bool_t   allgood = TRUE;
     List    *errs = NULL;
     Stream  *errstream = NULL;

     updated = new_var(NULL);
     errs = new_list(1);

     for (idx = 0; *(fieldname = fieldnames[idx]); idx++) {
	  fetchname = dupsprintf("CONFIG_%s", fieldname);

	  fetched = get_var(DICT_INPUT, fetchname);
	  if (!fetched)
	       allgood = FALSE; /* not even passed */
	  else if (*(tmp = var_as_string(fetched)))
	       set_var(updated, fieldname, TYPE_STR, my_strdup(tmp));
	  else
	       list_append(errs, create_value(TYPE_STR, dupsprintf("You didn't enter your %s.", fieldname)));

	  my_free(fetchname);
     }

     if (!get_var_as_boolean(DICT_CONFIG, "ORDER_RECIPIENTS")) {
	  tmp = get_var_as_string(updated, "STORE_EMAIL");
	  if (*tmp)
	       set_var(updated, "ORDER_RECIPIENTS", TYPE_STR, my_strdup(tmp));
     }

     errstream = HAM_HTML_enlist_errors_input(errs);
     if (errstream) {
	  char  *emptied = NULL;

	  emptied = empty_stream(errstream);
	  output = HAM_build_form_install_config_info(emptied);
	  my_free(emptied);
	  errstream = NULL;
     } else {
	  tmp = NULL;
	  HAM_update_config(updated, &tmp);
	  nuke_var(updated);

	  if (tmp) {
	       output = HAM_build_form_install_config_info(tmp);
	       my_free(tmp);
	  } else if (allgood) {
	       HAM_action_install_download_cat();
	  } else {
	       output = HAM_build_form_install_config_info("<p>We're almost finished, and we've saved the easiest for last.  Here you'll enter some information about your store.</p>\n\n");
	  }
     }

     if (output) {
	  HAM_printf("%s", output);
	  my_free(output);
     }

     if (errs)
	  free_list(errs);
}

/* 
 * Ask for basic store information.
 */
char *HAM_build_form_install_config_info(const char *note)
{
     char    *guess = NULL, *guess2 = NULL, *tmp = NULL;
     Stream  *html = NULL;

     html = new_stream(MY_MAX_STRING);

     tmp = HAM_HTML_head("HAM Install: Store Info", NULL);
     stream_puts(html, tmp);
     my_free(tmp);

     if (note)
	  stream_puts(html, note);

     stream_printf(html, "<form method=\"POST\" action=\"%s\">\n",
		   HAM_HTML_form_action_url());

     guess = HAM_config_guess_anything("STORE_NAME", "");
     stream_puts(html, "<p>First we need your <span class=\"keyname\">STORE_NAME</span>.  This will appear in the title of Hazel's default checkout HTML templates, in emails sent by the store, and various other places.</p>\n");
     stream_printf(html, "<input type=\"text\" size=\"40\" name=\"CONFIG_STORE_NAME\" value=\"%s\">\n\n", guess);
     my_free(guess);

     guess = HAM_config_guess_anything("STORE_PHONE", "");
     stream_puts(html, "<p>Next we need your <span class=\"keyname\">STORE_PHONE</span>.  This phone number will appear as the contact for customers with questions regarding an order.</p>\n");
     stream_printf(html, "<input type=\"text\" size=\"40\" name=\"CONFIG_STORE_PHONE\" value=\"%s\">\n\n", guess);
     my_free(guess);

     guess = HAM_config_guess_anything("STORE_FAX", "none");
     stream_puts(html, "<p>Next we need your <span class=\"keyname\">STORE_FAX</span>.  By default, this is only used as the contact number for those who wish to send their orders via fax rather than order online.</p>\n");
     stream_printf(html, "<input type=\"text\" size=\"40\" name=\"CONFIG_STORE_FAX\" value=\"%s\">\n\n", guess);
     my_free(guess);

     guess = HAM_config_guess_anything("STORE_EMAIL", "");
     stream_puts(html, "<p>Next we need your <span class=\"keyname\">STORE_EMAIL</span>.  This is the address which will be used by customers to contact you with any order questions, as the return address for all email Hazel sends, and by default as the recipient for Hazel orders.</p>\n");
     stream_printf(html, "<input type=\"text\" size=\"40\" name=\"CONFIG_STORE_EMAIL\" value=\"%s\">\n\n", guess);
     my_free(guess);

     guess = HAM_config_guess_anything("STORE_HOMEPAGE", get_var_as_string(DICT_CONFIG, "HTTP_DOC_ROOT"));
     stream_puts(html, "<p>Next is your <span class=\"keyname\">STORE_HOMEPAGE</span>.  This is the URL of the homepage for your organization.</p>\n");
     stream_printf(html, "<input type=\"text\" size=\"40\" name=\"CONFIG_STORE_HOMEPAGE\" value=\"%s\">\n\n", guess);
     my_free(guess);

     guess = HAM_config_guess_anything("STORE_ADDRESS1", "");
     guess2 = HAM_config_guess_anything("STORE_ADDRESS2", "");
     stream_puts(html, "<p>The next two lines are for <span class=\"keyname\">STORE_ADDRESS1</span> and <span class=\"keyname\">STORE_ADDRESS2</span>.  This is the physical (\"snail-mail\") address for your organization.  By default, it's used only on the payment method for those wishing to mail in an order.</p>\n");
     stream_puts(html, "<p>Put street address in <span class=\"keyname\">STORE_ADDRESS1</span>, and city, state, country, etc. in <span class=\"keyname\">STORE_ADDRESS2</span>.</p>\n");
     stream_printf(html, "<input type=\"text\" size=\"40\" name=\"CONFIG_STORE_ADDRESS1\" value=\"%s\"><br>\n", guess);
     stream_printf(html, "<input type=\"text\" size=\"40\" name=\"CONFIG_STORE_ADDRESS2\" value=\"%s\">\n\n", guess2);
     my_free(guess);
     my_free(guess2);

     stream_puts(html, "<p><input type=\"submit\" name=\"Action_Install_Config_Info\" value=\"Next\"></p>\n");
     stream_puts(html, "<p>Click the button above to submit your input for validation by the HAM.</p>\n\n");
     stream_puts(html, "</form>\n");

     tmp = HAM_HTML_foot();
     stream_puts(html, tmp);
     my_free(tmp);

     return empty_stream(html);
}


void HAM_action_install_download_cat(void)
{
     Var     *fetched = NULL;
     char    *output = NULL;
     bool_t   allgood = TRUE, doit = FALSE;

     fetched = get_var(DICT_INPUT, "CONFIRM_DOWNLOAD_CAT");
     if (!fetched)
	  allgood = FALSE; /* not even passed */
     else if (strsame(var_as_string(fetched), "YES"))
	  doit = TRUE;
     else if (strsame(var_as_string(fetched), "NO"))
	  doit = FALSE;
     else
	  allgood = FALSE;

     if (doit) {
	  char  *note, *enlisted;
	  List  *results;

	  results = HAM_update_hazel_cat(get_var_as_string(DICT_CONFIG, "CAT_DIR"), FALSE);
	  enlisted = HAM_HTML_enlist_values(results);
	  note = dupsprintf("<p>Here are the results of the attempt to download a fresh hazel-cat:</p><tt>\n\n%s\n\n</tt>\n\n", enlisted);

	  output = HAM_build_form_proceed("HAM Download Results", note,
					  "Action_Install_Download_Doc");

	  my_free(note);
	  my_free(enlisted);
	  free_list(results);
     } else if (allgood) {
	  HAM_action_install_download_doc();
     } else {
	  char  *note = NULL;

	  note = dupsprintf("<p>Now that we know where everything goes, we need to download \"everything\" and install it on your server.  The first of three bits of \"everything\" is the contents of hazel-cat: a default products file, rules, and templates for your Hazel catalog.</p>\n<p>HAM can fetch the latest hazel-cat from Netsville's %s web site for you.  Alternatively, you can choose not to download those fresh files and instead download and/or copy your own hazel-cat files into your <span class=\"keyname\">CAT_DIR</span> (%s.)</p>\n\n", HAM_UPDATE_REQUEST_HOST, get_var_as_string(DICT_CONFIG, "CAT_DIR"));
	  output = HAM_build_form_install_download_cat(note);
	  my_free(note);
     }

     if (output) {
	  HAM_printf("%s", output);
	  my_free(output);
     }
}

/*
 * Confirm download of latest hazel-cat from Hazel's website.
 */
char *HAM_build_form_install_download_cat(const char *note)
{
     char    *tmp = NULL;
     Stream  *html = NULL;

     html = new_stream(MY_MAX_STRING);

     tmp = HAM_HTML_head("HAM Install: Download Hazel-cat", NULL);
     stream_puts(html, tmp);
     my_free(tmp);

     if (note)
	  stream_puts(html, note);

     stream_printf(html, "<form method=\"GET\" action=\"%s\">\n",
		   HAM_HTML_form_action_url());

     stream_printf(html, "<p>Do you want to fetch the latest hazel-cat catalog setup from %s?</p>\n", HAM_UPDATE_REQUEST_HOST);
     stream_puts(html, "<select name=\"CONFIRM_DOWNLOAD_CAT\">\n");
     stream_puts(html, "<option value=\"YES\">Yes\n");
     stream_puts(html, "<option value=\"NO\">No\n");
     stream_puts(html, "</select>\n\n");

     stream_puts(html, "<p><input type=\"submit\" name=\"Action_Install_Download_Cat\" value=\"Next\"></p>\n");
     stream_puts(html, "<p>Click the button above to proceed.</p>\n\n");
     stream_puts(html, "</form>\n");

     tmp = HAM_HTML_foot();
     stream_puts(html, tmp);
     my_free(tmp);

     return empty_stream(html);
}


void HAM_action_install_download_doc(void)
{
     Var     *fetched = NULL;
     char    *output = NULL;
     bool_t   allgood = TRUE, doit = FALSE;

     fetched = get_var(DICT_INPUT, "CONFIRM_DOWNLOAD_DOC");
     if (!fetched)
	  allgood = FALSE; /* not even passed */
     else if (strsame(var_as_string(fetched), "YES"))
	  doit = TRUE;
     else if (strsame(var_as_string(fetched), "NO"))
	  doit = FALSE;
     else
	  allgood = FALSE;

     if (doit) {
	  char  *note = NULL, *enlisted = NULL;
	  List  *results = NULL;

	  results = HAM_update_distro(get_var_as_string(DICT_CONFIG, "DOC_DIR"), 
		HAM_UPDATE_REQUEST_BASE_DOC, FALSE);
	  enlisted = HAM_HTML_enlist_values(results);
	  note = dupsprintf("<p>Here are the results of the attempt to \
download a fresh hazel-doc:</p><tt>\n\n%s\n\n</tt>\n\n", enlisted);

	  output = HAM_build_form_proceed("HAM Download Results", note,
					  "Action_Install_Download_CGI");

	  my_free(note);
	  my_free(enlisted);
	  free_list(results);
     } else if (allgood) {
 	  HAM_action_install_download_cgi("hazel");
     } else {
	  char  *note;

	  note = dupsprintf("<p>The second downloadable package is hazel-doc: \
the default set of HTML files and sample images for your Hazel catalog. \
This is not a required download, but will greatly aid the beginner Hazel \
shopkeeper in designing their own HTML pages to be served by Hazel.</p>\n\
<p>HAM can fetch the latest hazel-doc from Netsville's %s web site for you. \
Alternatively, you can choose not to download those fresh files and instead \
download and/or copy your own hazel-doc files into your \
<span class=\"keyname\">DOC_DIR</span> (%s.)</p>\n\n", 
		HAM_UPDATE_REQUEST_HOST, get_var_as_string(DICT_CONFIG, "DOC_DIR"));
	  output = HAM_build_form_install_download_doc(note);
	  my_free(note);
     }

     if (output) {
	  HAM_printf("%s", output);
	  my_free(output);
     }
}

/*
 * Confirm download of latest hazel-doc from Hazel's website.
 */
char *HAM_build_form_install_download_doc(const char *note)
{
     char    *tmp = NULL;
     Stream  *html = NULL;

     html = new_stream(MY_MAX_STRING);

     tmp = HAM_HTML_head("HAM Install: Download Hazel-doc", NULL);
     stream_puts(html, tmp);
     my_free(tmp);

     if (note)
	  stream_puts(html, note);

     stream_printf(html, "<form method=\"GET\" action=\"%s\">\n",
		   HAM_HTML_form_action_url());

     stream_printf(html, "<p>Do you want to fetch the latest hazel-doc catalog setup from %s?</p>\n", HAM_UPDATE_REQUEST_HOST);
     stream_puts(html, "<select name=\"CONFIRM_DOWNLOAD_DOC\">\n");
     stream_puts(html, "<option value=\"YES\">Yes\n");
     stream_puts(html, "<option value=\"NO\">No\n");
     stream_puts(html, "</select>\n\n");

     stream_puts(html, "<p><input type=\"submit\" name=\"Action_Install_Download_Doc\" value=\"Next\"></p>\n");
     stream_puts(html, "<p>Click the button above to proceed.</p>\n\n");
     stream_puts(html, "</form>\n");

     tmp = HAM_HTML_foot();
     stream_puts(html, tmp);
     my_free(tmp);

     return empty_stream(html);
}

/*
 * Download the correct hazel.cgi, ham.cgi file 
 * (or hazel.exe, ham.exe file on Windows) for the
 * platform the user is using, fill out a list of 
 * actions that display what happened.
 */
void HAM_action_install_download_cgi(const char *cgi)
{
     Var *fetched;
     char *output = NULL;
     unsigned int hazelversion = 0;
     bool_t allgood = TRUE;

     fetched = get_var(DICT_INPUT, "CONFIRM_DOWNLOAD_CGI");
     if (!fetched)
	  allgood = FALSE; /* didn't check confirmation checkbox */
     else if (strsame(var_as_string(fetched), "H7"))
	  hazelversion = 7; /* someday */
     else if (strsame(var_as_string(fetched), "H6"))
	  hazelversion = 6; /* someday */
     else if (strsame(var_as_string(fetched), "H5"))
	  hazelversion = 5; /* someday */
     else if (strsame(var_as_string(fetched), "H4"))
	  hazelversion = 4;
     else if (strsame(var_as_string(fetched), "H3"))
	  hazelversion = 3;
     else if (strsame(var_as_string(fetched), "NO"))
	  ;
     else
	  allgood = FALSE;

     if (hazelversion > 0) {
	  char  *note, *enlisted;
	  List  *results;

	  results = HAM_update_cgi(cgi, hazelversion, FALSE);
	  enlisted = HAM_HTML_enlist_values(results);
	  note = dupsprintf("<p>Here are the results of the attempt to \
download and install the %s:</p><tt>\n\n%s\n\n</tt>\n\n", cgi, enlisted);

	  output = HAM_build_form_proceed("HAM Download Results", note,
		"Action_Install_HAM_Config");

	  my_free(note);
	  my_free(enlisted);
	  free_list(results);
     } else if (allgood) {
 	  HAM_action_install_HAM_config();
     } else {
	  char  *note;

	  note = dupsprintf("<p>The last download is the actual Hazel program \
herself. The HAM will attempt to fetch the right one for your system. \
You can skip this part if you like, but you will need to grab a \
Hazel CGI from Netsville.</p>\n\n");
	  output = HAM_build_form_install_download_cgi(note);
	  my_free(note);
     }

     if (output) {
	  HAM_printf("%s", output);
	  my_free(output);
     }
}

/*
 * Confirm download of latest hazel-doc from Hazel's website.
 */
char *HAM_build_form_install_download_cgi(const char *note)
{
     char    *tmp = NULL;
     Stream  *html = NULL;
     int      guessed_version = 4;

     html = new_stream(MY_MAX_STRING);

     tmp = HAM_HTML_head("HAM Install: Download Hazel CGI", NULL);
     stream_puts(html, tmp);
     my_free(tmp);

     if (note)
	  stream_puts(html, note);

     if (get_var_as_boolean(DICT_CONFIG, "H4_HARDGOODS_KEY") || get_var_as_boolean(DICT_CONFIG, "H4_HARDGOODS_KEY"))
	  guessed_version = 4;

     stream_printf(html, "<form method=\"GET\" action=\"%s\">\n",
		   HAM_HTML_form_action_url());

     stream_puts(html, "<p>You have a choice of downloading Hazel version 3 or 4. \
This should correspond to the keys you entered earlier, for one of the two \
major versions. Don't worry if you make a mistake here-- you can always \
download and install the CGI yourself.</p>");

     stream_puts(html, "<p><em>You should, however, keep in mind that H4 is \
significantly more expensive than H3, so if expense is a consideration in \
purchasing a registered key in the future, you might want to choose H3 \
now rather than developing with some of H4's advanced features.</em></p>");

     if (guessed_version == 4)
	  stream_puts(html, "<p><em>Because you entered a valid H4 key \
earlier, the default choice is Hazel 4.</em></p>");

     stream_printf(html, "<p>Which Hazel would you like to download?</p>\n", 
	HAM_UPDATE_REQUEST_HOST);
     stream_puts(html, "<select name=\"CONFIRM_DOWNLOAD_CGI\">\n");
     stream_puts(html, "<option value=\"H3\">Hazel 3\n");
     stream_printf(html, "<option value=\"H4\" %s>Hazel 4\n",
		   guessed_version == 4 ? "SELECTED" : "");
     stream_puts(html, "<option value=\"NO\">Neither\n");
     stream_puts(html, "</select>\n\n");

     stream_puts(html, "<p><input type=\"submit\" \
name=\"Action_Install_Download_CGI\" value=\"Next\"></p>\n");
     stream_puts(html, "<p>Click the button above to proceed.</p>\n\n");
     stream_puts(html, "</form>\n");

     tmp = HAM_HTML_foot();
     stream_puts(html, tmp);
     my_free(tmp);

     return empty_stream(html);
}

void HAM_action_install_HAM_base(void)
{
     Var     *fetched = NULL;
     char    *output = NULL;
     bool_t   allgood = TRUE, doit = FALSE;

     fetched = get_var(DICT_INPUT, "CONFIRM_INSTALL");
     if (!fetched)
	  allgood = FALSE; /* not even passed */
     else if (strsame(var_as_string(fetched), "YES"))
	  doit = TRUE;
     else if (strsame(var_as_string(fetched), "NO"))
	  doit = FALSE; /** if they don't, HAM never knows it's installed **/
     else
	  allgood = FALSE;

     if (doit) {
	  char  *note = NULL, *enlisted = NULL;
	  List  *results = NULL;

	  results = HAM_install_HAM();
	  enlisted = HAM_HTML_enlist_values(results);
	  note = dupsprintf("<p>Here are the results of the attempt to install base HAM files:</p><tt>\n\n%s\n\n</tt><p><em>Please note the password created for you above!  You'll be able to change it if you forget, but it's easier if you just remember it now!</p>\n\n", enlisted);

	  output = HAM_build_form_proceed("HAM Base Install Results", note, "Action_Install_HAM_Finished");

	  my_free(note);
	  my_free(enlisted);
	  free_list(results);
     } else if (allgood) {
	  HAM_action_install_HAM_finished();
     } else {
	  char  *note = NULL;

	  note = dupsprintf("<p>The final step in the install is setting up the base HAM directories and creating a master HAM 'admin' user.  After this is done, one must login as that user before allowed to make any changes to your Hazel catalog via the HAM.</p>\n\n");
	  output = HAM_build_form_install_HAM_base(note);
	  my_free(note);
     }

     if (output) {
	  HAM_printf("%s", output);
	  my_free(output);
     }
}

/*
 * Confirm installation of base HAM files.
 */
char *HAM_build_form_install_HAM_base(const char *note)
{
     char    *tmp = NULL;
     Stream  *html = NULL;

     html = new_stream(MY_MAX_STRING);

     tmp = HAM_HTML_head("HAM Install: HAM Base Files", NULL);
     stream_puts(html, tmp);
     my_free(tmp);

     if (note)
	  stream_puts(html, note);

     stream_printf(html, "<form method=\"GET\" action=\"%s\">\n",
		   HAM_HTML_form_action_url());

     stream_puts(html, "<p>If you don't install the HAM base files, HAM will never know it's installed, and thus you'll never be able to truly accomplish anything.  So, we're forcing you to install it.  Click!</p>\n");
     stream_puts(html, "<input type=\"hidden\" name=\"CONFIRM_INSTALL\" value=\"YES\" />\n");

     /*stream_puts(html, "<select name=\"CONFIRM_INSTALL\">\n");*/
     /*stream_puts(html, "<option value=\"YES\">Yes\n");*/
     /*stream_puts(html, "<option value=\"NO\">No\n");*/
     /*stream_puts(html, "</select>\n\n");*/

     stream_puts(html, "<p><input type=\"submit\" name=\"Action_Install_HAM_Base\" value=\"Next\"></p>\n");
     stream_puts(html, "<p>Click the button above to proceed.</p>\n\n");
     stream_puts(html, "</form>\n");

     tmp = HAM_HTML_foot();
     stream_puts(html, tmp);
     my_free(tmp);

     return empty_stream(html);
}


void HAM_action_install_HAM_config(void)
{
     char    *fieldnames[] = {"HAM_ADMIN_EMAIL", "HAM_ADMIN_NAME", ""};
     char    *fieldname = NULL, *fetchname = NULL;
     int      idx = 0;
     Var     *fetched = NULL, *updated = NULL;
     char    *tmp = NULL, *output = NULL;
     bool_t   allgood = TRUE;
     List    *errs = NULL;
     Stream  *errstream = NULL;

     updated = new_var(NULL);
     errs = new_list(1);

     for (idx = 0; *(fieldname = fieldnames[idx]); idx++) {
	  fetchname = dupsprintf("HAM_CONFIG_%s", fieldname);

	  fetched = get_var(DICT_INPUT, fetchname);
	  if (!fetched) {
	       /*hzdebug("failed fetch of %s;", fieldname);*/
	       allgood = FALSE; /* not even passed */
	  } else if (*(tmp = var_as_string(fetched))) {
	       /*hzdebug("updating %s as %s;", fieldname, tmp);*/
	       set_var(updated, fieldname, TYPE_STR, my_strdup(tmp));
	  } else {
	       /*hzdebug("var_as_string(%s) = \"%s\";", fieldname, var_as_string(fetched));*/
	       list_append(errs, create_value(TYPE_STR, dupsprintf("You didn't enter your %s.", fieldname)));
	  }
     
	  my_free(fetchname);
     }

     errstream = HAM_HTML_enlist_errors_input(errs);
     if (errstream) {
	  char  *emptied = NULL;

	  emptied = empty_stream(errstream);
	  output = HAM_build_form_install_HAM_config(emptied);
	  my_free(emptied);
	  errstream = NULL;
     } else {
	  tmp = NULL;
	  HAM_update_config(updated, &tmp);
	  nuke_var(updated);

	  if (tmp) {
	       output = HAM_build_form_install_HAM_config(tmp);
	       my_free(tmp);
	  }
	  else if (allgood)
	       HAM_action_install_HAM_base();
	  else
	       output = HAM_build_form_install_HAM_config("<p>Before proceeding into your installed HAM, we need some basic info on <em>you</em>, the person who will be primarily administering the catalog.</p>\n\n");
     }

     if (output) {
	  HAM_printf("%s", output);
	  my_free(output);
     }

     if (errs) { free_list(errs); }
}

/*
 * Ask for basic store information.
 */
char *HAM_build_form_install_HAM_config(const char *note)
{
     char    *guess = NULL, *tmp = NULL;
     Stream  *html = NULL;

     html = new_stream(MY_MAX_STRING);

     tmp = HAM_HTML_head("HAM Install: HAM Admin Info", NULL);
     stream_puts(html, tmp);
     my_free(tmp);

     if (note)
	  stream_puts(html, note);

     stream_printf(html, "<form method=\"POST\" action=\"%s\">\n",
	  HAM_HTML_form_action_url());

     guess = HAM_config_guess_anything("HAM_ADMIN_EMAIL", get_var_as_string(DICT_CONFIG, "STORE_EMAIL"));
     stream_puts(html, "<p>First we need an email to which info such as password changes will be sent. <span class=\"keyname\">HAM_ADMIN_EMAIL</span> defaults to your <span class=\"keyname\">STORE_EMAIL</span>.  If you want to change it to some other address, enter that email here.</p>\n");
     stream_printf(html, "<input type=\"text\" size=\"40\" name=\"HAM_CONFIG_HAM_ADMIN_EMAIL\" value=\"%s\">\n\n", guess);
     my_free(guess);

     guess = HAM_config_guess_anything("HAM_ADMIN_NAME", "");
     stream_puts(html, "<p>Next, enter a name below by which those also working on the catalog will know you.  This <span class=\"keyname\">HAM_ADMIN_NAME</span> will be used solely as a friendly reference for those who might want to contact the administrator of the catalog with problems.  Your first name is fine.</p>\n");
     stream_puts(html, "<p>As a security precaution, you'll be required to enter this name (and the email above) if you've forgotten your admin password and would like it emailed to you, <em>so remember it.</em></p>\n");
     stream_printf(html, "<input type=\"text\" size=\"40\" name=\"HAM_CONFIG_HAM_ADMIN_NAME\" value=\"%s\">\n\n", guess);
     my_free(guess);

     stream_puts(html, "<p><input type=\"submit\" name=\"Action_Install_HAM_Config\" value=\"Next\"></p>\n");
     stream_puts(html, "<p>Click the button above to proceed.</p>\n\n");
     stream_puts(html, "</form>\n");

     tmp = HAM_HTML_foot();
     stream_puts(html, tmp);
     my_free(tmp);

     return empty_stream(html);
}

void HAM_action_install_HAM_finished(void)
{
     char    *output = NULL, *tmp = NULL;
     Stream  *html = NULL;

     /* Finished, point to HAM. */

     fn_delete(HAM_INSTALL_LOCKFILE);

     html = new_stream(MY_MAX_STRING);

     tmp = HAM_HTML_head("HAM Install: Finished!", NULL);
     stream_puts(html, tmp);
     my_free(tmp);


     stream_printf(html, "<form method=\"POST\" action=\"%s\">\n", HAM_HTML_form_action_url());

     stream_puts(html, "<p>We're done! To continue, click the button below. \
You'll be presented with the HAM login screen. Enter your \"admin\" username \
with the password given when you installed the HAM base files. The first \
thing you'll probably want to do is change that password!</p>\n");

     stream_puts(html, "<p><input type=\"submit\" name=\"Action_Home\" value=\"Next\"></p>\n");
     stream_puts(html, "<p>Click the button above to enter your HAM!</p>\n\n");
     stream_puts(html, "</form>\n");

     tmp = HAM_HTML_foot();
     stream_puts(html, tmp);
     my_free(tmp);

     output = empty_stream(html);
     HAM_printf("%s", output);
     my_free(output);
}
