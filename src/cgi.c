
#include "cgi.h"

/**********************************************************************/
/* Local Definitions **************************************************/
/**********************************************************************/

/* #define HTTP_CRLF "\015\012" */

char   *get_query_string(void);
char   *url_decode(char *encoded);
void    print_HTTP_header(short newstatus);
int     query_hook(char *key, char *val);
char    fromhex(const char *hex);
void    get_mime_rules(void);

#define is_insecure_action(a) (striword("SEARCH|DETAIL|SERVE|RETURN|HOME", (a)) != NULL)

bool_t is_secure_action(const char *action);

/**********************************************************************/
/* Fundamental CGI-Based IO *******************************************/
/**********************************************************************/

void xprintf(char *format, ...)
{
    va_list     ap;
    char       *outbuff;
    static int  disable_output = 0;
    static int  first_output = 1;

    /* Send a NULL format to disable any web-based output. Useful
     * for procedures intended for the command-line. */
    if (format == NULL)
	disable_output = 1;

    if (disable_output)
	return;

    va_start(ap, format);
    outbuff = dupvsprintf(format, ap);
    va_end(ap);

    print_HTTP_header(0);

    if (first_output) {
	first_output = 0;

	printf("%s%s", MY_EOL, outbuff);
    }
    else {
	printf("%s", outbuff);
    }

    my_free(outbuff);
}

/* Special version of xprintf() that prints 404 Not Found header */
void xprintf404(char *format, ...)
{
    va_list     ap;
    char       *outbuff;
    static int  disable_output = 0;
    static int  first_output = 1;

    /* Send a NULL format to disable any web-based output. Useful
     * for procedures intended for the command-line. */
    if (format == NULL)
	disable_output = 1;

    if (disable_output)
	return;

    va_start(ap, format);
    outbuff = dupvsprintf(format, ap);
    va_end(ap);

    print_HTTP_header(404);

    if (first_output) {
	first_output = 0;

	printf("%s%s", MY_EOL, outbuff);
    }
    else {
	printf("%s", outbuff);
    }

    my_free(outbuff);
}

/**********************************************************************/
/* Query Reading and Parsing ******************************************/
/**********************************************************************/

/*
 * Get the query string.
 * 
 * Return the query string or NULL on error.
 */
char *get_query_string(void)
{
    char   *method = NULL;
    char   *get_content = NULL, *post_content = NULL; 
    char   *query_string = NULL, *tmp_str = NULL;
    int     len = 0, i = 0;

    /* if REQUEST_METHOD isn't specified immediately return NULL */
    method = (char *)getenv("REQUEST_METHOD");
    if (!method)
	return NULL;

    /* As of Hazel 3.961, ignore whether or not the request method is GET 
     * or POST and always grab whatever's available from QUERY_STRING. 
     * This is not proper behaviour, but helps support improper 
     * applications. */
    tmp_str = (char *)getenv("QUERY_STRING");
    if (tmp_str)
	 get_content = tmp_str;
    else
	 get_content = NULL;

    tmp_str = (char *)getenv("CONTENT_LENGTH");
    if (!tmp_str) {
	 if (get_content)
	      return my_strdup(get_content);

	 if (strsame(method, "POST"))
	      hzerror("POST content-length missing");
	 return NULL;
    }

    len = atoi(tmp_str);
    if (len < 0) {
	hzerror("POST content-length invalid (%d)", len);
	return get_content ? my_strdup(get_content) : NULL;
    } else if (!len) {
	return get_content ? my_strdup(get_content) : NULL;
    }

    post_content = stralloc(len);
    if (fread(post_content, len, 1, stdin) != 1) {
	 hzerror("POST request incomplete (%d/%d bytes)", i, len);
	 my_free(post_content);
	 return get_content ? my_strdup(get_content) : NULL;
    }

    post_content[len] = 0;

    if (get_content && *get_content) {
	 Stream *tmp = NULL;

	 tmp = new_stream(len);
	 stream_puts(tmp, get_content);
	 stream_putc(tmp, '&');
	 stream_puts(tmp, post_content);

	 my_free(post_content);
	 query_string = empty_stream(tmp);
    }
    else
	 query_string = post_content;

    return query_string;
}

void fill_query(void)
{
    char   *content, *name, *value, *p, *ntmp, *vtmp, *up_ntmp, *tmp;
    char   *existing_value;
    size_t  klen;

    content = get_query_string();
    if (content == NULL)
	return;

    name = content;
    while ((name != NULL) && (*name)) {
	value = strchr(name, '=');
	if (value == NULL)
	    cgidie("Hazel received a malformed query request (%s) from your browser.  Please try again.", name);

	/* NULL the next equals sign, then increment the value pointer. */
	*value++ = MY_NULL_CHAR;

	/* NULL the next ampersand, if any. */
	p = strchr(value, '&');
	if (p != NULL)
	    *p = MY_NULL_CHAR;

	/* fix frontpage */
	if (stribeg(name, "amp;"))
	    name += 4;

	klen = strlen(name);
	if ((klen > 2) && (*(name + klen - 2) == '.') && strchr("XYxy", *(name + klen - 1)))
	    *(name + klen - 2) = MY_NULL_CHAR;

	ntmp = url_decode(name);
	vtmp = url_decode(value);

	if (get_var_as_boolean(DICT_CONFIG, "MSIE_APOS_FIX")) {
		tmp = strsub(vtmp, "&apos;", "'");
		my_free(vtmp);
		vtmp = tmp;
	}

	/* Write raw data to the INPUT structure, separating multiple */
	/* fields with the record separator (ASCII 30) character. */
	up_ntmp = UPPERCASE(my_strdup(ntmp));
	existing_value = get_var_as_string(DICT_INPUT, up_ntmp);
	if (!*existing_value || strsame(up_ntmp, "CLIENT"))
	    set_var(DICT_INPUT, up_ntmp, TYPE_STR, my_strdup(vtmp));
	else
	    set_var(DICT_INPUT, up_ntmp, TYPE_STR, dupsprintf("%s%c%s", existing_value, (char)MY_RS, vtmp));
	my_free(up_ntmp);

	/* See if Hazel wants it. */
	if (!query_hook(ntmp, vtmp)) {
            ntmp = UPPERCASE(ntmp);
            set_dict_shopper_safe(ntmp, TYPE_STR, my_strdup(vtmp));
	}

	my_free(ntmp);
	my_free(vtmp);

	/* Set the name pointer to just after next ampersand. */
	if (p == NULL)
	    break;
	else
	    name = ++p;
    }

    query_hook(NULL, NULL);

    my_free(content);
}

int query_hook(char *key, char *val)
{
    static Var  *optioned;

    if (optioned == NULL)
	optioned = new_var("[OPTIONED_PRODUCTS]");

    if ((key == NULL) && (val == NULL)) {
	Var   *p = NULL;
	char  *tmp_str = NULL, *oquant_name = NULL;
	int    oquant = 0;

	for (p = optioned->next; p != NULL; p = p->next) {
	    tmp_str = dupsprintf("%s%s", p->name, var_as_string(p));
	    oquant_name = dupsprintf("OPTIONED_QUANTITY_%s", p->name);
	    /*oquant = parse_passed_product_quantity(tmp_str, get_var_as_string(DICT_SHOPPER, oquant_name));*/
	    /*hzdebug("%%HZE_%s = %s (new %s quantity will be %d);", oquant_name, get_var_as_string(DICT_SHOPPER, oquant_name), tmp_str, oquant);*/
	    oquant = get_var_as_integer(DICT_SHOPPER, oquant_name, 1);
	    set_selected_quantity(tmp_str, oquant);

	    my_free(oquant_name);
	    my_free(tmp_str);
	}

	nuke_var(optioned);

	return 1;
    }

    if (stribeg(key, "OPTIONED_")) {
	if (*val) {
	    char  *old_opts = NULL, *new_opts = NULL;

	    UPPERCASE(key+9);
	    if (strbeg(key+9, "QUANTITY_"))
		return 0;

	    UPPERCASE(val);

	    old_opts = get_var_as_string(optioned, key+9);
	    new_opts = dupsprintf("%s%c%s", old_opts, get_option_code_delimiter(), val);

	    set_var(optioned, key+9, TYPE_STR, new_opts);
	}
	/* FIXME: If no value, possibly bitch about incomplete submission? */

	return 1;
    }

    if (stribeg(key, "SUBMIT_ACTION_")) {
	char *dup = NULL, *c = NULL;

	/* Push key up past the initial SUBMIT_ACTION_ bit */
	dup = my_strdup(key+14);

	/* The submit VALUE is always disregarded with SUBMIT_ACTIONS. */

	/* Derive a real value for ACTION from the text after the first
	 * underscore following the SUBMIT_ACTION_FOO, if any. */
	c = strchr(dup, '_');
	if (c) {
	     *c  = '\0';
	     val = ++c;
	} else {
	     val = "";
        }
        
        UPPERCASE(dup);

        if (strstr("SERVE|RETURN|ADD|DETAIL|SEARCH", dup)) {
	     set_dict_shopper_safe("ACTION", TYPE_STR, my_strdup(dup));
	     set_dict_shopper_safe("ITEM", TYPE_STR, url_decode(val));
	} else {
	     /* I don't know why we use key here instead of `dup'.
	      * If you figure it out, add a comment.
	      * jfs 20081126 - using dup now, no idea why key was used
	      * in fact key and val should really be const chars */
   	     set_dict_shopper_safe("ACTION", TYPE_STR, my_strdup(dup));
   	     set_dict_shopper_safe("ITEM", TYPE_NULL, NULL);
	}

	my_free(dup);

	return 1;
    }

    /* 970303-1418: PRODUCT field for drop-down product selection.  Always
     * selects quantity of 1, which will override any quantities
     * later read from the user file. */

    if (strisame(key, "PRODUCT")) {
	if (*val)
	    set_selected_quantity(UPPERCASE(val), 1);

	return 1;
    }

    if (stribeg(key, "ACTION") && get_var(DICT_SHOPPER, "ACTION")) {
	 return 1; /* We already have an action, so return handled. */
    }

    /* prevent these from being saved into the shopper namespace */
    if (stribeg(key, "BATCH_PRODUCT_") || stribeg(key, "BATCH_QUANTITY_"))
	return 1;

    if (stribeg(key, "PRODUCT_")) {
	/* The BLANK_QUANTITY won't work because the config file hasn't been 
	 * loaded yet. */

	/* 2007-12-04 meb: BLANK_QUANTITY will work now because config file 
	 * is read */

	if (*val)
	    set_selected_quantity(UPPERCASE(key+8), atoi(val));
	else if (my_stristr(get_var_as_string(DICT_CONFIG, "BLANK_QUANTITY"), "remove"))
	    set_selected_quantity(UPPERCASE(key+8), 0);

	return 1;
    }

    if (stribeg(key, "ARGH_")) {
	set_var(DICT_ARGS, UPPERCASE(key+5), TYPE_STR, my_strdup(val));
	return 1;
    } else if (stribeg(key, "ARG_")) {
	set_var(DICT_ARGS, UPPERCASE(key+4), TYPE_STR, my_strdup(val));
	return 1;
    }

    if (stribeg(key, "CHECKED_")) {
	int   q = 0;

	q = atoi(val);
	set_selected_quantity(UPPERCASE(key+8), (q < 1) ? 1 : q);
	return 1;
    }

    if (strisame(key, "ORDER_ID")) /* 19980424: never save a passed order-id! */
	return 1;

    return 0;
}

/*
 * First put the unmodified key and value into DICT_SHOPPER_RAW, then if the 
 * type is a string, html entify and escape the string and then put the 
 * result into DICT_SHOPPER. If not a string just stick it into DICT_SHOPPER 
 * unmodified.
 *
 * Return the resulting Var
 */
Var *set_dict_shopper_safe(char *key, var_t type, ...)
{
    Value    *val = NULL;
    va_list   ap;

    /* Create a value */
    val = new_value();
    va_start(ap, type);
    value_vset(val, type, ap);
    va_end(ap);

    set_var_as_value(DICT_SHOPPER_RAW, key, val);

    if (type == TYPE_STR)
	return set_var(DICT_SHOPPER, key, type, 
	     html_special_chars_encode(my_strdup(value_as_string(val))));
    else
        return set_var_as_value(DICT_SHOPPER, key, val);
}

/* Return the quantity modification to the given SKUID for the
 * value passed (usually through a PRODUCT_FOO field.
 * 
 * If blank, remove it if %HZM_BLANK_QUANTITY.  Else, return -1,
 * indicating to ignore the field.  Since the hazel.config has
 * not been loaded at this point, %HZM_BLANK_QUANTITY is never
 * true.  Need to do something about that...
 * 
 * If +X or -X, add or remove X to quantity,  else, return the 
 * integer value.
 */
int parse_passed_product_quantity(const char *skuid, const char *val)
{
    if (!*val) {
        if (my_stristr(get_var_as_string(DICT_CONFIG, "BLANK_QUANTITY"), "remove"))
            return 0;
        return -1;
    } else if (*val == '+') {
        return get_selected_quantity(skuid) + 1;
    } else if (*val == '-') {
        return max(get_selected_quantity(skuid) - 1, 0);
    }

    return atoi(val);
}

char  *url_decode(char *encoded)
{
    char *dup = NULL, *enc = NULL, *dec = NULL;

    dup = stralloc(strlen(encoded));

    for (enc = encoded, dec = dup; *enc; enc++, dec++) {
	if (*enc == '%') {
	    enc++;
	    *dec = fromhex(enc);
	    enc++;
	} else if (*enc == '+') {
	    *dec = ' ';
	} else {
	    *dec = *enc;
	}
    }

    *dec = MY_NULL_CHAR;

    dec = my_strdup(dup);
    my_free(dup);

    return dec;
}

char  *Hazel_url_encode(const char *clear)
{
     Stream  *encoded = NULL;
     char    *p = NULL;

     encoded = new_stream(strlen(clear));

     for (p = (char *)clear; *p; p++) {
	  if (*p == ' ')
	       stream_putc(encoded, '+');
	  else if (isalnum(*p) || (*p == '_') || (*p == '-'))
	       stream_putc(encoded, *p);
	  else
	       stream_printf(encoded, "%%%2.2X", *p);
     }

     return empty_stream(encoded);
}

char fromhex(const char *hex)
{
    register char digit;

    if ((!my_ishex(hex[0])) || (!my_ishex(hex[1])))
	cgidie("Invalid escape sequence in CGI query.");

    if (hex[0] >= 'A')
	digit = ((hex[0] & 0xdf) - 'A') + 10;
    else
	digit = hex[0] - '0';

    digit *= 16;

    if (hex[1] >= 'A')
	digit += ((hex[1] & 0xdf) - 'A') + 10;
    else
	digit += hex[1] - '0';

    return digit;
}

void  rewrite_multiple_input_values(void)
{
    Var   *p = NULL;
    char  *r = NULL, *sep = NULL, *oldval = NULL, *dupval = NULL;

    /* Loop through all INPUT fields, saving multiple values to
     * back to the SHOPPER structure with the same name. */
    for (p = DICT_INPUT->next; p; p = p->next) {
	oldval = var_as_string(p);
	if (!(r = strrchr(oldval, MY_RS)))
	    continue;

	/* f no entry for this field name, we assume input was properly
	 * collected during fill_query, and skip it. */
	sep = get_var_as_string(DICT_MIVS, var_name(p));
	if (!*sep)
	     continue;

	dupval = my_strdup(oldval);
	chrsub(dupval, MY_RS, *sep);

	set_dict_shopper_safe(p->name, TYPE_STR, dupval);
    }

    return;
}

void scrub_query(void)
{
     char       *forbidden_fields = NULL;
     Text       *words = NULL;
     TextString *ts = NULL;

     forbidden_fields = get_var_as_string(DICT_CONFIG,
	  "FORBIDDEN_QUERY_FIELDS");

     if (!*forbidden_fields)
	  return;

     words = to_words(forbidden_fields, ';');

     for (ts = words->first; ts; ts = ts->next) {
	  UPPERCASE(ts->v);
	  unset_var(DICT_SHOPPER, ts->v);
	  unset_var(DICT_SHOPPER_RAW, ts->v);
	  unset_var(DICT_INPUT, ts->v);
     }

     free_text(words);

     return;
}

/**********************************************************************/
/* HTTP Header Functions **********************************************/
/**********************************************************************/

char *cookie_time(time_t seconds) {
    return new_rfc1123_date(&seconds);
}

/* digest_cookies classic */
int digest_cookies(void)
{
   char *oldcookie = NULL, *dupcookie = NULL;

   oldcookie = getenv("HTTP_COOKIE");
   if (!oldcookie)
       return 0;

   dupcookie = my_strdup(oldcookie);
   chrsub(dupcookie, ';', ' ');

   /* hzdebug("digest_cookies: [%s]", dupcookie); */

   to_fields(dupcookie, DICT_COOKIES, TRUE, MY_RS);

   my_free(dupcookie);

   return 1;
}

void print_HTTP_header(short newstatus)
{
    char          *tmp = NULL, *fn = NULL;
    static short   printed_status = 0, printed_target = 0;
    static short   printed_content_type = 0, printed_cookie = 0, printed_cart_cookie = 0;
    static short   printed_expire = 0, printed_lastmod = 0, printed_custom = 0;

    if (!printed_status && (tmp = status_line(newstatus, NULL))) {
	printf("%s", tmp);

	if (strstr(tmp, "204")) /* crazy fucked-up way of finding status */
	    printed_status = 204;
	else if (strstr(tmp, "301"))
	    printed_status = 301;
    	else if (strstr(tmp, "404"))
	    printed_status = 404;
	else
	    printed_status = 1;
    }

    if ((printed_status == 301) || (printed_status == 204))
	goto maybe_print_content_type;

    if (!printed_target && (tmp = window_target(NULL))) {
	printf("%s", tmp);
	printed_target = 1;
    }

    if (!printed_cookie && (tmp = hazelcookie(READ_COOKIE))) {
	printf("%s", tmp);
	printed_cookie = 1;
    }

    if (!printed_cart_cookie && (tmp = hazelcartcookie(READ_COOKIE))) {
	printf("%s", tmp);
	printed_cart_cookie = 1;
    }

    if (!printed_lastmod && get_var_as_boolean(DICT_CONFIG, "HTTP_LASTMOD")) {
	int  seconds;

	fn = get_var_as_string(DICT_HAZEL, "TOP_DOC");
	if (*fn && ((seconds = fn_lastmod(fn)) > 0)) {
	    tmp = new_rfc1123_date((time_t *)&seconds);
	    printf("Last-Modified: %s%s", tmp, MY_EOL);
	    my_free(tmp);
	}

	printed_lastmod = 1;
    }

    if (!printed_expire) {
	int    seconds;
	char  *rightnow;

	seconds = get_var_as_integer(DICT_CONFIG, "HTTP_EXPIRES", 0);
	if (!seconds) {
	    printf("Pragma: no-cache%s", MY_EOL);
	    printf("Cache-Control: no-Cache%s", MY_EOL);
	}

	if (seconds >= 0) {
	     rightnow = cookie_time(time(NULL) + seconds);
	     printf("Expires: %s%s", rightnow, MY_EOL);
	     my_free(rightnow);
	}

	printed_expire = 1;
    }

    if (!printed_custom) {
	 char       *fn;
	 Text       *custom;

	 fn = get_rules_pathname("header.rules");
	 custom = get_possibly_HZMLified_Rules(fn, TRUE);
	 my_free(fn);

	 if (custom) {
	      TextString  *ts;
	      ColonBlow    f;

	      for (ts = custom->first; ts != NULL; ts = ts->next) {
		   if (strwhite(ts->v))
			continue;

		   if (explode_colon(":", '#', ts->v, &f))
			continue;

		   printf("%s: %s%s", f.key, f.val, MY_EOL);
	      }

	      free_text(custom);
	 }

	 printed_custom = 1;
    }

    /* GOTO */
    maybe_print_content_type:

    if (!printed_content_type) {
	char *ct = NULL;

	ct = get_var_as_string(DICT_CONFIG, "HTTP_CONTENT_TYPE");
	if (!(((printed_status == 204) && !strword(ct, "204")) || ((printed_status == 301) && !strword(ct, "301"))))
	    printf("Content-type: text/html%s", MY_EOL);

	printed_content_type = 1;
    }
}

char *window_target(const char *frame)
{
    static char *target;

    if (target != NULL)
	return target;

    if (frame == NULL) {
	if (target == NULL)
	    target = my_strdup("");

	return target;
    }

    if (get_var_as_boolean(DICT_CONFIG, "DISABLE_TARGETS")) {
	target = my_strdup("");
    } else if (strsame(frame, "HZ_CHECKOUT")) {
	char  *custom_frame = NULL;

	custom_frame = get_var_as_string(DICT_CONFIG, "CHECKOUT_TARGET");
	if (*custom_frame) {
	    if (strisame(custom_frame, "DISABLE"))
		target = my_strdup("");
	    else
		target = dupsprintf("Window-target: %s%s", custom_frame, MY_EOL);
	} else {
	    target = dupsprintf("Window-target: _top%s", MY_EOL);
	}
    } else if (strsame(frame, "HZ_VIEW")) {
	char  *custom_frame = NULL;

	custom_frame = get_var_as_string(DICT_CONFIG, "ADD_TARGET");
	if (*custom_frame) {
	    if (strisame(custom_frame, "DISABLE"))
		target = my_strdup("");
	    else
		target = dupsprintf("Window-target: %s%s", custom_frame, MY_EOL);
	} else {
	    target = dupsprintf("Window-target: HZ_VIEW%s", MY_EOL);
	}
    } else if (strsame(frame, "HZ_FRAMESET")) {
	char  *custom_frame;

	custom_frame = get_var_as_string(DICT_CONFIG, "FRAMESET_TARGET");
	if (*custom_frame) {
	    if (strisame(custom_frame, "DISABLE"))
		target = my_strdup("");
	    else
		target = dupsprintf("Window-target: %s%s", custom_frame, MY_EOL);
	} else {
	    target = dupsprintf("Window-target: _top%s", MY_EOL);
	}
    } else {
	target = dupsprintf("Window-target: %s%s", frame, MY_EOL);
    }

    return target;
}

char  *status_line(int code, const char *arg)
{
    static char *status = NULL;
    char        *tmp_str;
    int          full = 0, tmp_int = 0, head = 1;

    /* status_line(code[, "Location"])
     * Valid codes are 200 (OK), 204 (No Content) and 301 (Redirect), 404 (Not Found) */

    if (status)
	return status;

    full = get_var_as_boolean(DICT_CONFIG, "PROVIDE_HEADERS");

    tmp_str = get_var_as_string(DICT_CONFIG, "HTTP_STATUS");
    if (*tmp_str && (abs(code) < 1000)) {
	char code_str[64];

	sprintf(code_str, "%d", code ? code : 200);
	/*hzdebug("code = %d; strword(\"%s\", \"%s\");", code, tmp_str, code_str);*/
	head = strword(tmp_str, code_str) ? 1 : 0;
    } else {
	head = 1;
    }

    switch (code) {
    case 204:
	if (full)
	    status = dupsprintf("HTTP/1.0 204 No Content%s", MY_EOL);
	else if (head)
	    status = dupsprintf("Status: 204 No Content%s", MY_EOL);
	else
	    status = my_strdup("");
	break;
    case 301:
	if (arg == NULL)  /* this should never happen */
	    arg = "";

	tmp_int = get_var_as_integer(DICT_CONFIG, "REDIRECT_STATUS", 301);

	if (full)
	    status = dupsprintf("HTTP/1.0 %d Moved Permanently%sLocation: %s%s", tmp_int, MY_EOL, arg, MY_EOL);
	else if (head)
	    status = dupsprintf("Status: %d Moved Permanently%sLocation: %s%s", tmp_int, MY_EOL, arg, MY_EOL);
	else
	    status = my_strdup("");
	break;
    case 404:
	if (full)
	    status = dupsprintf("HTTP/1.0 404 Not Found%s", MY_EOL);
	else if (head)
	    status = dupsprintf("Status: 404 Not Found%s", MY_EOL);
	else
	    status = my_strdup("");
    	break;
    default:
	if (full)
	    status = dupsprintf("HTTP/1.0 200 OK%s", MY_EOL);
	else if (head)
	    status = dupsprintf("Status: 200 OK%s", MY_EOL);
	else
	    status = my_strdup("");
    }

    return status;
}

void print_no_content(void)
{
    char  *fn = NULL, *msg = NULL;

    status_line(204, NULL);

    if (!get_var_as_boolean(DICT_CONFIG, "NO_CONTENT_BODY")) {
	/*hzdebug("prodding xprintf with empty string and returning");*/
	xprintf("");
	return;
    }

    fn = get_template_pathname("e204");
    if (fn_exists(fn, "r")) {
	print_template(fn);
	my_free(fn);

	return;
    }

    msg = dupsprintf("Your request was processed.");
    set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, msg);

    fn = get_template_pathname("message");
    print_template(fn);
    my_free(fn);
}

void print_redirection(const char *url)
{
    char  *fn = NULL, *msg = NULL;

    status_line(301, url);

    if (!get_var_as_boolean(DICT_CONFIG, "REDIRECT_BODY")) {
	xprintf("");
	return;
    }

    msg = dupsprintf("Either your browser or this web server does not support automatic redirection.  Please click <A HREF=\"%s\">here</A> to continue.", url);
    set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, msg);

    fn = get_template_pathname("message");
    print_template(fn);
    my_free(fn);
}

char *get_mime_type(const char *fn)
{
    char    *r = NULL, *ext = NULL, *mt = NULL;
    Var     *tmp_var = NULL;
    char    *NOEXT_MIME_TYPE   = "text/plain";
    char    *DEFAULT_MIME_TYPE = "application/octet-stream";

    r = strrchr(fn, '.');
    if (r == NULL)
	return NOEXT_MIME_TYPE;

    ext = my_strdup(r + 1);

    UPPERCASE(ext);

    get_mime_rules();

    if ((tmp_var = get_var(DICT_MIMETYPES, ext)) != NULL)
	mt = var_as_string(tmp_var);
    else if (strbeg(ext, "HTM"))
	mt = "text/html";
    else if (strsame(ext, "TXT"))
	mt = "text/plain";
    else if (strsame(ext, "TAB"))
	mt = "text/plain";
    else if (strsame(ext, "CSV"))
	mt = "text/plain";
    else if (strsame(ext, "GIF"))
	mt = "image/gif";
    else if (strsame(ext, "JPG") || strbeg(ext, "JPE"))
	mt = "image/jpeg";
    else if (strsame(ext, "EXE"))
	mt = "application/octet-stream";
    else if (strsame(ext, "ZIP"))
	mt = "application/zip";
    else if (strsame(ext, "GZ"))
	mt = "application/x-gzip";
    else if (strsame(ext, "TAR"))
	mt = "application/x-tar";
    else if (strsame(ext, "HQX"))
	mt = "application/mac-binhex40";
    else if (strsame(ext, "AU") || strsame(ext, "SND"))
	mt = "audio/basic";
    else if (strsame(ext, "WAV"))
	mt = "audio/x-wav";
    else if (strsame(ext, "AVI"))
	mt = "audio/x-msvideo";
    else if (strbeg(ext, "MPEG") || strsame(ext, "MPG"))
	mt = "video/mpeg";
    else if (strsame(ext, "MOV") || strsame(ext, "QT"))
	mt = "video/quicktime";
    else
	mt = DEFAULT_MIME_TYPE;

    my_free(ext);

    return mt;
}

void get_mime_rules(void)
{
    FILE          *fp = NULL;
    char           buffer[MAX_MIME_RULES_LINELEN+1];
    char          *tmp_str = NULL;
    ColonBlow      f;
    static bool_t  loaded = FALSE;

    if (loaded)
	return;

    tmp_str = get_rules_pathname("mime.rules");
    fp = fopen(tmp_str, "r");

    my_free(tmp_str);

    loaded = TRUE;

    if (fp == NULL)
	return;

    while (my_fgets(buffer, MAX_MIME_RULES_LINELEN, fp)) {
	if (explode_colon(":", '#', buffer, &f))
	    continue;

	set_var(DICT_MIMETYPES, f.key, TYPE_STR, my_strdup(f.val));
    }

    fclose(fp);
}


/**********************************************************************/
/* SSL Miscellany *****************************************************/
/**********************************************************************/

/* 
 * Try to determine if the current request was served through
 * a secure server.
 * 
 * Return 1 for yes, 0 for no, -1 if SSL status could not be determined.
 */
int is_secure_request(void) {
    char  *str = NULL, *lookforme = NULL, *scriptname = NULL;
    int    num = 0;

    /* 20040207: Hack for sf1000.registeredsite.com which doesn't identify
     * itself as secure by the usual methods.  We set the field below to
     * "secure" and check for that string in SCRIPT_NAME... */
    lookforme = get_var_as_string(DICT_CONFIG, "HTTPS_IF_URL_SAYS_SO");
    if (*lookforme) {
	    scriptname = getenv("SCRIPT_NAME");
	    if (scriptname && *scriptname && my_stristr(scriptname, lookforme))
		    return 1;
    }

    str = getenv("HTTPS");
    if (str == NULL)
	;
    else if (strisame(str, "OFF"))
	return 0;
    else if (strisame(str, "ON"))
	return 1;

    /* No use checking these if HTTPS isn't true.
    if (getenv("HTTPS_RANDOM") && getenv("HTTPS_KEYSIZE") && getenv("HTTPS_SECRETKEYSIZE"))
	return 1;
    */

    str = getenv("SERVER_URL");
    if ((str != NULL) && stribeg(str, "https:"))
	return 1;

    str = getenv("SERVER_PORT");
    if (str == NULL)
	;
    else if ((num = atoi(str)) == 80)
	return 0;
    else if (num == 443)
	return 1;

    return -1;
}


bool_t maybe_redirect_to_insecure(void)
{
    char  *action = NULL, *item = NULL, *iurl = NULL, *tmpl = NULL;
    int    is_secure = 0, https_mode = 0;

    /* If not HTTPS_ENABLED, always jump back to nonsecure mode. */
    https_mode = get_var_as_integer(DICT_CONFIG, "HTTPS_ENABLED", 0);
    if (!https_mode) {
	set_dict_shopper_safe("SERVE_SECURE", TYPE_NUM, 0);
	return FALSE;
    }

    /* If the current request is definitely not HTTPS, set SERVE_SECURE
     * to 0 and do nothing else. We're not in secure mode. If HTTPS_FAITH
     * is set in the config file, we cannot rely on the web server to
     * tell us whether or not the request in secure, so don't ever
     * unset secure mode because we "think" the request is insecure. */
    is_secure = is_secure_request();

    if (!is_secure && !get_var_as_boolean(DICT_CONFIG, "HTTPS_FAITH")) {
	/* Science tells us it is insecure, and we have no faith. */
	set_dict_shopper_safe("SERVE_SECURE", TYPE_NUM, 0);
	return FALSE;
    }

    /* If HTTPS_ALWAYS (or HTTPS_ENABLED=2), then the catalog is always
     * served securely, so we should never redirect. */
    if ((https_mode == 2) || get_var_as_boolean(DICT_CONFIG, "HTTPS_ALWAYS"))
	return FALSE;

    /* If the current action isn't in the set of those which are
     * never to  be served securely, then don't switch.  In other
     * words-- if it could possibly be intended as secure, then
     * don't switch it to insecure. */
    action = get_var_as_string(DICT_SHOPPER, "ACTION");
    if (!is_insecure_action(action))
	return FALSE;

    /* Now we know that (a) this may be a secure request, and (b) the
     * requested action probably doesn't need to be served securely.
     * If we're sure this request is secure, then we're going to do it.
     * If we're not sure, we'll only do it if the last action could have
     * possible been secure. */
    if ((is_secure == -1)
	&& !is_insecure_action(get_var_as_string(DICT_SHOPPER, "LAST_ACTION")))
	return FALSE;

    /* We're sure we should redirect. Set SERVE_SECURE false, derive
     * a URL for redirection, set the status to 301, and awaaaaay we go! */
    item = get_var_as_string(DICT_SHOPPER, "ITEM");
    tmpl = get_var_as_string(DICT_INPUT, "TEMPLATE");
    iurl = dupsprintf("%s=%s%s%s%s%s",
		      get_var_as_string(DICT_URL, "ACTION_NONSECURE"), action,
		      *item ? "&item=" : "", *item ? item : "",
		      *tmpl ? "&template=" : "", *tmpl ? tmpl : "");

    /* Unless our redirected URL is /also/ secure, in which case we're
     * just setting the merchant up for CONFUSION.  They should have set
     * HTTPS_ALWAYS in this case, but merchants don't always listen. */
    if (stribeg(get_var_as_string(DICT_URL, "MAIN_NONSECURE"), "https")) {
	hzerror("nudge: HTTP_DOC_ROOT appears secure; set HTTPS_ALWAYS:1", iurl);
	return FALSE;
    }

    set_dict_shopper_safe("SERVE_SECURE", TYPE_NUM, 0);

    print_redirection(iurl);
    my_free(iurl);

    return TRUE;
}

bool_t maybe_redirect_to_secure(void)
{
    char  *action = NULL, *item = NULL, *iurl = NULL, *tmpl = NULL;
    int    is_secure = 0, https_mode = 0;

    /* Only do this if HTTPS_AUTO is set true. */
    if (!get_var_as_boolean(DICT_CONFIG, "HTTPS_AUTO"))
	return FALSE;

    /* Don't bother if we're already secure, or the catalog doesn't
     * support secure mode. */
    is_secure  = is_secure_request();
    https_mode = get_var_as_integer(DICT_CONFIG, "HTTPS_ENABLED", 0);
    if ((is_secure == 1) || !https_mode) {
	set_dict_shopper_safe("SERVE_SECURE", TYPE_NUM, 1);
	return FALSE;
    }

    /* If HTTPS_ENABLED is set to '2', then the catalog is always
     * served securely, so we should never redirect. */
    if ((https_mode == 2) || get_var_as_boolean(DICT_CONFIG, "HTTPS_ALWAYS"))
	return FALSE;

    /* Don't redirect if the current action isn't intended to be
     * served securely. */
    action = get_var_as_string(DICT_SHOPPER, "ACTION");
    if (!is_secure_action(action))
	return FALSE;

    /* We're sure we should redirect.  Set SERVE_SECURE true, derive
     * a URL for redirection, set the status to 301, and awaaaaay we go! */
    set_dict_shopper_safe("SERVE_SECURE", TYPE_NUM, 1);

    /* 20031119: Use FORM_SECURE below to ensure we always use the full
     * path-info'd URL to Hazel when switching servers. */
    item = get_var_as_string(DICT_SHOPPER, "ITEM");
    tmpl = get_var_as_string(DICT_INPUT, "TEMPLATE");
    iurl = dupsprintf("%s?action=%s%s%s%s%s%s%s%s%s",
		      get_var_as_string(DICT_URL, "FORM_SECURE"), action,
		      *item ? "&item=" : "", *item ? item : "",
		      *tmpl ? "&template=" : "", *tmpl ? tmpl : "",
		      "&STORED_COOKIE=", SECURE_COOKIE_SWITCH_TOKEN, 
		      "&CLIENT=", get_client_id());

    print_redirection(iurl);
    my_free(iurl);

    return TRUE;
}

bool_t is_secure_action(const char *action)
{
    /* Just hardcode the CHECKOUT and CONFIRM actions for now. 
     * There's no point to redirecting a FINISH request, since 
     * the data will have already been sent insecurely. */
    return striword("CHECKOUT;CONFIRM", action) ? TRUE : FALSE;
}

void maybe_securify_url(void)
{
    static int    needs_securifying = -1;
    int           secure = 0;

    if (needs_securifying >= 0)
	return;

    if (!get_var_as_boolean(DICT_CONFIG, "HTTPS_ENABLED"))
	needs_securifying = 0;
    else if (get_var_as_boolean(DICT_SHOPPER, "SERVE_SECURE"))
	needs_securifying = 1;
    else if (!(secure = is_secure_request()))
	needs_securifying = 0;
    else if (secure == 1)
	needs_securifying = 1;

    if (needs_securifying < 1)
	return;

    needs_securifying = 1;
    set_dict_shopper_safe("SERVE_SECURE", TYPE_NUM, 1);

    set_var(DICT_URL, "MAIN", TYPE_STR,
	my_strdup(get_var_as_string(DICT_URL, "MAIN_SECURE")));
    set_var(DICT_URL, "FORM", TYPE_STR,
	my_strdup(get_var_as_string(DICT_URL, "FORM_SECURE")));
    set_var(DICT_URL, "CGI_BIN", TYPE_STR,
	my_strdup(get_var_as_string(DICT_URL, "CGI_BIN_SECURE")));
    set_var(DICT_URL, "DOC_ROOT", TYPE_STR,
	my_strdup(get_var_as_string(DICT_URL, "DOC_ROOT_SECURE")));
    set_var(DICT_URL, "DOC_BASE", TYPE_STR,
	my_strdup(get_var_as_string(DICT_URL, "DOC_BASE_SECURE")));
    set_var(DICT_URL, "ACTION", TYPE_STR,
	my_strdup(get_var_as_string(DICT_URL, "ACTION_SECURE")));
}
