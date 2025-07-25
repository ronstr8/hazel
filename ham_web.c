
/*******************************************************************/
/***** Web Interface Functions for HAM *****************************/
/*******************************************************************/

#include "ham_web.h"

/*******************************************************************/
/***** Local Definitions *******************************************/
/*******************************************************************/

char *HAM_receive_file(char **filename);
char *HAM_canonical_chunk_filename(const char *fn);

/*******************************************************************/
/***** HTML/HTTP Interaction Routines ******************************/
/*******************************************************************/

char *HAM_HTML_enlist_values(List *values)
{
     Value   *v = NULL;
     int      i = 0;
     Stream  *valstream = NULL;

     if (!Hazel_list_length(values))
	  return my_strdup("<ul></ul>");

     valstream = new_stream(MY_MAX_STRING);

     stream_puts(valstream, "<ul>\r\n");

     for (i = 0; (v = list_fetch(values, i)); i++) {
	  if (i > 100) /* can only take 100 lines or so or it cuts off */
		break;
	  stream_printf(valstream, "<li>%s</li>\r\n", value_as_string(v));
     }

     stream_puts(valstream, "</ul>");

     return empty_stream(valstream);
}

Stream *HAM_HTML_enlist_errors_input(List *errs)
{
     Stream  *errstream = NULL;
     char    *enlisted = NULL;

     if (!Hazel_list_length(errs))
	  return NULL;

     errstream = new_stream(MY_MAX_STRING);

     stream_puts(errstream, "<div class=\"errmsg\"><p>There were some errors in your input. Review them below, then re-enter the faulty fields.</p>\r\n\r\n");

     enlisted = HAM_HTML_enlist_values(errs);
     stream_puts(errstream, enlisted);
     my_free(enlisted);

     stream_puts(errstream, "\r\n\r\n</div>\r\n\r\n");

     return errstream;
}

char *HAM_build_default_style(void)
{
     Stream  *css = NULL;

     /** Just a default stylesheet. */

     css = new_stream(MY_MAX_STRING);

     stream_puts(css, "DIV.indented { margin-left: 1cm; margin-right: 1cm; font-family: arial, sans-serif; }\r\n");
     stream_puts(css, "DIV.errmsg { color: red; font-family: monospace; }\r\n");
     stream_puts(css, "DIV.okmsg { color: green; font-family: monospace; }\r\n");
     stream_puts(css, "*.keyname { font-family: monospace; font-weight: bold;}\r\n");
     stream_puts(css, "BODY { background-color: #f2e4c9; }");

     return empty_stream(css);
}

const char *HAM_HTTP_host_url(void)
{
     static char *url = NULL;
     char  *port = NULL, *protocol = NULL, *servername = NULL;

     if (url)
	  return url;

     servername = getenv("SERVER_NAME");
     if (!servername || !*servername || !strchr(servername, '.')) {
	  /* For the case where we have no SERVER_NAME, or it
	   * isn't a fully-qualified domain name. */
	  url = dupsprintf("");
	  return url;
     }

     if (is_secure_request())
	  protocol = "https";
     else
	  protocol = "http";

     port = getenv("SERVER_PORT");
     if (!port || !*port || (atoi(port) == 80) || (atoi(port) == 443))
	  url = dupsprintf("%s://%s", protocol, servername);
     else
	  url = dupsprintf("%s://%s:%s", protocol, servername, port);

     return url;
}

const char *HAM_HTML_form_action_url(void)
{
     char *baseurl = NULL, *url = NULL;

     /* FIXME: This is a quick and sleazy attempt to use the config
      * value for HTTP_CGI_BIN if we can get it. ham.cgi should
      * be overridden by SCRIPT_NAME or something. */

     if (DICT_CONFIG && *(baseurl = get_var_as_string(DICT_CONFIG, "HTTP_CGI_BIN")))
	  url = dupsprintf("%s/%s", baseurl, "ham.cgi");
     else
	  url = dupsprintf("%s%s", HAM_HTTP_host_url(), Hazel_getenv("SCRIPT_NAME"));

     return url;
}

const char *HAM_HTML_default_style_url(void)
{
     static char *url;

     if (!url)
	  url = dupsprintf("%s/style/", HAM_HTML_form_action_url());

     return url;
}

char *HAM_HTTP_headers(const char *header)
{
     static Stream *headers = NULL;
     char          *finished_headers = NULL, *appended = NULL;

     if (!headers)
	  headers = new_stream(1024);

     if (header) {
	  stream_puts(headers, header);
	  return NULL;
     }

     stream_printf(headers, "Pragma: no-cache%s", MY_EOL);
     stream_printf(headers, "Cache-control: no-cache%s", MY_EOL);

     finished_headers = empty_stream(headers);

     if (!my_stristr(finished_headers, "Content-Type:"))
	  appended = dupsprintf("%s%s%s%s", finished_headers,
				"Content-Type: text/html", MY_EOL, MY_EOL);
     else
	  appended = dupsprintf("%s%s", finished_headers, MY_EOL);

     my_free(finished_headers);

     return appended;
}

char *HAM_HTML_head(const char *title, const char *includefile)
{
     char     *doctype = "<!DOCTYPE HTML PUBLIC \"-//IETF//DTD HTML//EN\">";
     Stream   *text = NULL;

     text = new_stream(MY_MAX_STRING);

     stream_puts(text, doctype);
     stream_puts(text, "\r\n\r\n<html>\r\n\r\n<head>\r\n");
     stream_printf(text, "<title>%s</title>\r\n", title);
     stream_printf(text, "<link rel=\"stylesheet\" href=\"%s\" />\r\n", HAM_HTML_default_style_url());
     /*stream_printf(text, "<link rel=\"Top\" href=\"%s\" title=\"HAM: Home\" />\r\n", HAM_HTML_form_action_url());*/
     /*stream_printf(text, "<link rel=\"Help\" href=\"http://hazel.netsville.com/docs/\" title=\"Hazel Documentation\" />\r\n");*/
     /*stream_printf(text, "<link rel=\"Author\" href=\"http://hazel.netsville.com/\" title=\"Hazel Homepage\" />\r\n");*/

     if (includefile && *includefile) {
	  char  *rn = NULL, *fn = NULL, *renderedstring = NULL;
	  Text  *rendered = NULL;

	  rn = dupsprintf("templates/%s", includefile);
	  fn = HAM_get_system_pathname(rn);
	  my_free(rn);

	  if (accept_template_filename(fn)) {
	       rendered = render_HZML_File(fn);
	       if (rendered) {
		    renderedstring = text_tostring(rendered);
		    stream_puts(text, renderedstring);
		    my_free(renderedstring);
		    free_text(rendered);
	       }
	  }

	  my_free(fn);
     }

     stream_puts(text, "</head>\r\n\r\n<body>\r\n\r\n");
     stream_printf(text, "<h1>%s</h1>\r\n\r\n", title);
     stream_puts(text, "<div class=\"indented\">\r\n\r\n");

     return empty_stream(text);
}

char *HAM_HTML_foot(void)
{
     char     *footer = NULL, *output = NULL, *current_theme = NULL;
     Stream   *text = NULL;
     int       uid = 0;

     text = new_stream(MY_MAX_STRING);

     stream_printf(text, "\r\n</div>\r\n\r\n<hr>");

     uid = get_var_as_integer(DICT_HAZEL, "HAM_UID", -1);
     if (uid >= 0)
	  stream_printf(text, "%s", "\r\n<em>You are connected %HZH_HAM_LOGIN_METHOD as %HZH_HAM_USERNAME &lt;uid %HZH_HAM_UID&gt;.  Be sure to <a href=\"%HZU_HAM?action=logout\">logout</a> when finished.</em>\r\n\r\n");
     else if (uid != HAM_UID_INSTALL)
	  stream_printf(text, "\r\n<em>You are not connected.  Click the \"security\" option below if you have forgotten your password.</em>\r\n\r\n");

     current_theme = (char *)get_theme();

     if (HAM_has_been_installed()) {
	  char   *themetext, *themelink;

	  if (*current_theme) {
	       themetext = dupsprintf("[<a href=\"%%HZU_HAM?action=select_theme\">%s</a>]", current_theme);
	       themelink = dupsprintf("&theme=%s", current_theme);
	  } else {
	       themetext = my_strdup("");
	       themelink = my_strdup("");
	  }

	  stream_printf(text, "<br />HAM %s :: <a href=\"%%HZU_HAM?action=home\">Home</a> :: <a href=\"%%HZU_HAM?action=products\">Products</a> :: <a href=\"%%HZU_HAM?action=orders\">Orders</a> :: <a href=\"%%HZU_HAM?action=logout\">Logout</a> &nbsp; // &nbsp; Hazel %s :: <a href=\"%%HZU_ACTION=home%s\">Home</a> :: <a href=\"%%HZU_ACTION=test%s\">TestOrder</a> :: <a href=\"%%HZU_ACTION=showreg\">ShowReg</a> :: <a href=\"%%HZU_ACTION=cleanup\">Cleanup</a>\r\n", themetext, themetext, themelink, themelink);

	  my_free(themetext);
	  my_free(themelink);
     } else {
	  stream_printf(text, "%s", "Install :: <a href=\"%HZU_HAM?action=install_home\">Restart</a> :: <a href=\"%HZU_HAM?action=install_ham_config\">HAM</a>\r\n");
	  /*stream_printf(text, "%s", "Install [ <a href=\"%HZU_HAM?action=install_register_trial\">Register</a> :: <a href=\"%HZU_HAM?action=install_config_keys\">Keys</a> :: <a href=\"%HZU_HAM?action=install_config_dirs\">Paths</a> :: <a href=\"%HZU_HAM?action=install_config_http\">URL</a> :: <a href=\"%HZU_HAM?action=install_config_mail\">Mail</a> :: <a href=\"%HZU_HAM?action=install_config_info\">Info</a> :: <a href=\"%HZU_HAM?action=install_download_cat\">Hazel-Cat</a> :: <a href=\"%HZU_HAM?action=install_download_doc\">Hazel-Doc</a> :: <a href=\"%HZU_HAM?action=install_download_cgi\">Hazel-CGI</a> :: <a href=\"%HZU_HAM?action=install_ham_base\">HAM Base</a> :: <a href=\"%HZU_HAM?action=install_ham_config\">Finish</a> ]\r\n");*/
     }

     stream_printf(text, "<br>\r\n</body>\r\n\r\n</html>\r\n\r\n");

     footer = empty_stream(text);
     output = hzmlsub(footer);
     my_free(footer);

     return output;
}



void HAM_printf(char *format, ...)
{
     va_list     ap;
     char       *outbuff = NULL;
     static int  disable_output = 0;
     static int  first_output = 1;

     /* Send a NULL format to disable any web-based output. Useful
      * for procedures intended for the command-line. */
     if (!format)
	  disable_output = 1;

     if (disable_output)
	  return;

     va_start(ap, format);
     outbuff = dupvsprintf(format, ap);
     va_end(ap);

     if (first_output) {
	  char *headers;

	  headers = HAM_HTTP_headers(NULL);
	  printf("%s", headers);
	  my_free(headers);
     }

     printf("%s", outbuff);

     first_output = 0;
     my_free(outbuff);
}

char *HAM_build_form_proceed(const char *title, const char *note, const char *action)
{
     char    *tmp = NULL;
     Stream  *html = NULL;

     /** Just a simple informative click-to-continue form. */

     html = new_stream(MY_MAX_STRING);

     tmp = HAM_HTML_head(title, NULL);
     stream_puts(html, tmp);
     my_free(tmp);

     if (note)
	  stream_puts(html, note);

     stream_printf(html, "<form method=\"POST\" action=\"%s\">\r\n",
		   HAM_HTML_form_action_url());
     stream_printf(html, "<p><input type=\"submit\" name=\"%s\" value=\"Next\"></p>\r\n", action);
     stream_puts(html, "<p>Click the button above to proceed.</p>\r\n\r\n");
     stream_puts(html, "</form>\r\n");

     tmp = HAM_HTML_foot();
     stream_puts(html, tmp);
     my_free(tmp);

     return empty_stream(html);
}

void HAM_die(char *format, ...)
{
     va_list        ap;
     char          *fn = NULL;
     static char   *outbuff = NULL;

     if (outbuff) {
	  cgidie("%s", outbuff);
	  my_exit(1);
     }

     va_start(ap, format);
     outbuff = dupvsprintf(format, ap);
     va_end(ap);

     set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, outbuff);

     fn = HAM_get_system_pathname("templates/error.html");
     if (!fn_exists(fn, "r"))
	  HAM_die("%s", outbuff);

     HAM_print_template(fn);

     my_free(fn);
     my_exit(1);
}


/*******************************************************************/
/***** multipart/form-data MIME Handlers ***************************/
/*******************************************************************/

HAM_Multipart_Chunk *new_HAM_Multipart_Chunk(const char *boundary)
{
     HAM_Multipart_Chunk  *chunk = NULL;

     chunk = my_malloc(sizeof(HAM_Multipart_Chunk));

     chunk->fieldname = NULL;
     chunk->filename  = NULL;
     chunk->content   = NULL;

     chunk->boundary  = my_strdup(boundary);

     chunk->scanning = FALSE;

     return chunk;
}

void reset_HAM_Multipart_Chunk(HAM_Multipart_Chunk *chunk)
{
     if (chunk->fieldname)
	  my_free(chunk->fieldname);
     chunk->fieldname = NULL;

     if (chunk->filename)
	  my_free(chunk->filename);
     chunk->filename = NULL;

     if (chunk->content)
	  free_ByteStream(chunk->content);
     chunk->content = NULL;

     chunk->scanning = FALSE;

     return;
}

void free_HAM_Multipart_Chunk(HAM_Multipart_Chunk *chunk)
{
     reset_HAM_Multipart_Chunk(chunk);
     my_free(chunk->boundary);
     my_free(chunk);

     return;
}

/*
 * If no file is incoming, return false.
 * If a file was incoming and successfully received, return true.
 * If incoming, but failed, hzerror and return false.
 * 
 * Only the POST method is supported.
 * See HAM_receive_file for possible side-effects.
 */
bool_t HAM_maybe_receive_multipart(void)
{
     char  *request_method = NULL, *content_type = NULL, *error = NULL;

     request_method = getenv("REQUEST_METHOD");
     if (!request_method || !strisame(request_method, "POST"))
	   return FALSE;

     content_type = getenv("CONTENT_TYPE");
     if (!content_type || !stribeg(content_type, "multipart/form-data"))
	   return FALSE;

     error = HAM_receive_multipart();
     if (error) {
	   hzerror("%s", error);
	   my_free(error);

	   return FALSE;
     }

     return TRUE;
}

/*
 * On success, return NULL.  Incoming files are placed in ${HAM}/import.
 * On failure, return a (freeable) string describing failure.
 * 
 * In any case, DICT_INPUT may be modified to contain the actual form
 * data sent.
 * 
 * Request method is assumed to be POST, with input from stdin.
 */
char *HAM_receive_multipart(void)
{
     char   *request_method = NULL, *content_type = NULL;
     char   *boundary = NULL, *tmpstr = NULL;
     int     content_length = 0;
     char   *error = NULL, *all_bytes = NULL, *initial_boundary = NULL;
     char   *buffer = NULL, *original_buffer = NULL, *end_of_buffer = NULL;
     size_t  buflen = 0, members_read = 0, null_index = 0;
     HAM_Multipart_Chunk *chunk = NULL;

     /* FIXME: need a purge_imports() function called after every HAM hit,
      * to delete uploaded files. */
 
     request_method = getenv("REQUEST_METHOD");
     if (!request_method || !strisame(request_method, "POST"))
	 return my_strdup("HAM_receive_multipart: Not a POST");

     content_type = getenv("CONTENT_TYPE");
     if (!content_type || !stribeg(content_type, "multipart/form-data"))
	 return my_strdup("HAM_receive_multipart: Not multipart/form-data");

     tmpstr = getenv("CONTENT_LENGTH");
     if (!tmpstr || !*tmpstr)
	  return my_strdup("HAM_receive_multipart: No Content-Length");
     content_length = atoi(tmpstr);

     error = Hazel_regex_comp(content_type, "boundary= *\"?(.+)\"?$");
     if (error) {
	  my_free(error);
	  return my_strdup("HAM_receive_multipart: malformed multipart; no boundary given");
     }

     boundary = hzmlsub("%HZV_RE1");
     chunk = new_HAM_Multipart_Chunk(boundary);
     /*hzdebug("HAM_receive_multipart: boundary = \"%s\";", boundary);*/
     my_free(boundary);

     buflen     = content_length;
     all_bytes  = stralloc(buflen);

     members_read = fread(all_bytes, buflen, 1, stdin);
     buffer = original_buffer = end_of_buffer = all_bytes;
     end_of_buffer += buflen;

     initial_boundary = strword(buffer, chunk->boundary);
     if (initial_boundary) {
	  buffer  = initial_boundary;
	  buffer += strlen(chunk->boundary);
	  /*buffer++;*/
	  buffer = triml_nl(buffer);
	  /*hzdebug("starting buffer = \"%s\"", buffer);*/
	  null_index = strlen(buffer) + 1;

	  while (1) {
	       /*hzdebug("HAM_receive_multipart: NEW LOOP NEW LOOP NEW LOOP");*/
	       /*hzdebug("HAM_receive_multipart: null_index=%d;", null_index);*/

	       buffer = HAM_receive_multipart_chunk(buffer, chunk);
	       if (buffer < end_of_buffer) {
	       	    /*hzdebug("HAM_receive_multipart: buffer true; continue");*/
		    continue;
	       } else {
		    break;
	       }
	  }
     } else {
	  hzerror("HAM_receive_multipart: malformed multipart; no boundary found");
     }

     if (chunk->content)
	  HAM_close_multipart_chunk(chunk);

     free_HAM_Multipart_Chunk(chunk);
     my_free(original_buffer);

     return NULL;
}

char *HAM_receive_multipart_chunk(char *buffer, HAM_Multipart_Chunk *chunk)
{
     char  *bb = NULL;

     if (!chunk->content)
	  return HAM_next_multipart_chunk(buffer, chunk);

     bb = striword(buffer, chunk->boundary);
     if (!bb) {
	  ByteStream_append(chunk->content, buffer, strlen(buffer)+1);

	  buffer += strlen(buffer);
	  buffer++;
	  return buffer;
     }

     /*hzdebug("HAM_receive_multipart_chunk: got boundary; closing chunk");*/

     /** The -4 trims two dashes and a CRLF from the buffer. **/
     /** Otherwise, we get extra characters in our chunk content. **/
     /** Why does it work?  Will 64-bit systems choke? **/
     /** I'm wary of using this, but it works. **/

     /** Save the pre-boundary portion of the buffer to the chunk. **/
     ByteStream_append(chunk->content, buffer, (bb-buffer)-4);

     /** Close and reset the chunk. **/
     HAM_close_multipart_chunk(chunk);
     reset_HAM_Multipart_Chunk(chunk);

     /** Grab any newlines after the boundary. **/
     /** XXX: Maybe this should only grab a single CRLF pair? **/
     /** XXX: Or maybe it shouldn't do any trimming. **/
     for (bb += strlen(chunk->boundary); my_iseol(*bb); bb++)
	  ;

     /** ...and return the rest for further processing. **/
     return bb;
}


char *HAM_next_multipart_chunk(char *buffer, HAM_Multipart_Chunk *chunk)
{
     char  *the_eol = NULL, *buffedup = NULL;

     /** We only care about processing logical lines here. **/
     the_eol = strchr(buffer, '\n');
     if (!the_eol) {
	  /*hzdebug("HAM_next_multipart_chunk: no EOL (%s); advancing buffer", buffer); */

	  buffer += strlen(buffer);
	  buffer++;
	  return buffer;
     }

     buffedup = strdupuntil(buffer, the_eol);
     trimr_nl(buffedup);

     if (!*buffedup || strwhite(buffedup)) {
	  chunk->content  = new_ByteStream(0);
	  /*hzdebug("HAM_next_multipart_chunk: got blank (%d); initialized chunk", strlen(buffedup));*/
     } else if (stribeg(buffedup, "Content-Disposition: ")) {
	  Var  *fields = NULL;

	  fields = new_var(NULL);
	  to_fields(buffedup, fields, TRUE, FALSE);
	  chunk->fieldname = my_strdup(get_var_as_string(fields, "NAME"));
	  chunk->filename = HAM_canonical_chunk_filename(
	       get_var_as_string(fields, "FILENAME"));
	  nuke_var(fields);

 	  hzdebug("HAM_next_multipart_chunk: name=\"%s\";%s%s%s", chunk->fieldname, *chunk->filename ? " filename=\"" : "", chunk->filename, *chunk->filename ? "\";" : "");
     }

     my_free(buffedup);

     /** Return whatever was after the EOL. **/
     the_eol++;

     return the_eol;
}

void HAM_close_multipart_chunk(HAM_Multipart_Chunk *chunk)
{
     char *rfn = NULL, *ffn = NULL, *fieldname = NULL;

     fieldname = chunk->fieldname;
     if (chunk->filename && *chunk->filename) {
	  rfn = dupsprintf("import/%s", chunk->filename);
	  ffn = HAM_get_system_pathname(rfn);
	  my_free(rfn);

	  if (fieldname)
	       set_var(DICT_INPUT, UPPERCASE(fieldname), TYPE_STR,
		       my_strdup(ffn));
	  
	  if (!chunk->content) {
 	       hzdebug("HAM_close_multipart_chunk: no content for upload %s", ffn);
	  } else if (ByteStream_to_file(chunk->content, ffn) >= 0) {
 	       hzdebug("HAM_close_multipart_chunk: wrote upload %s", ffn);
	  } else {
	       hzdebug("HAM_close_multipart_chunk: failed to write upload %s", ffn);
	  }

	  my_free(ffn);
     } else if (fieldname) {
	  UPPERCASE(fieldname);

	  if (chunk->content) {
	       Text  *broken;

	       broken = ByteStream_to_broken_text(chunk->content);
	       set_var(DICT_INPUT, fieldname, TYPE_STR,
 		       trimr_ws(text_tostring(broken)));
	       free_text(broken);
	  } else {
	       set_var(DICT_INPUT, fieldname, TYPE_NULL);
	  }

 	  hzdebug("HAM_close_multipart_chunk: \%HZE_%s=\"%s\"",	fieldname, get_var_as_string(DICT_INPUT, fieldname));
     }
}

char *HAM_canonical_chunk_filename(const char *fn)
{
     char  *rs = NULL, *rb = NULL;

     rs = strrchr(fn, '/');
     rb = strrchr(fn, '\\');

     if (rb)
	  return my_strdup(rb+1);
     else if (rs)
	  return my_strdup(rs+1);
     else
	  return my_strdup(fn);
}
