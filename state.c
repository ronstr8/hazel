
#include "state.h"

/*******************************************************************/
/***** Private definitions. ****************************************/
/*******************************************************************/

#define MAX_REJECTED_LEN         (MAX_CLIENT_ID_LEN*8+16)

#define HZST03_CHUNKDIGITS 7
#define HZST03_CHUNKSEP '.'

typedef struct statetracker statetracker;

struct statetracker {
	char     rejected[MAX_REJECTED_LEN+1];
	char	*prospective;
	bool_t   good;
};

bool_t   is_allowed_referer(void);

char    *find_returning_cookie_client(statetracker *st);
char    *find_returning_cmdline_client(statetracker *st);
char    *find_returning_path_info_client(statetracker *st);
char    *find_returning_query_client(statetracker *st);

bool_t   client_forgot_cookie(char *client, Var *shopperdict);
bool_t   is_infantile_client(char *client, Var *shopperdict);

char    *returning_client_invalid(char *client);

void     init_statetracker(statetracker *st);
bool_t   statetracker_nominate(statetracker *st, const char *client);
char    *statetracker_approve(statetracker *st);
char    *statetracker_reject(statetracker *st);

char    *inspect_cookie_client(statetracker *st, char *client);

char    *Hazel_extract_path_info_client(void);
char    *Hazel_encapsulate_client_id(void);
char    *Hazel_extract_encapsulated_client_id(const char *enc);
int      Hazel_client_id_encapsulation_version(const char *enc);
char    *Hazel_cookie_domain(const char *uri);


/*******************************************************************/
/***** Statetracker Members ****************************************/
/*******************************************************************/

void init_statetracker(statetracker *st)
{
	st->rejected[0]    = 0;
	st->prospective    = NULL;
	st->good           = FALSE;
}

bool_t statetracker_nominate(statetracker *st, const char *client)
{
	st->prospective = NULL;

	if (!client || !*client)
		return FALSE;
	
	if (striword(st->rejected, client)) {
	     hzdebugst("reject nomination of %s in %s",
		       client, st->rejected);
	     return FALSE;
	}

	st->prospective = (char *)client;
	return TRUE;
}

char *statetracker_approve(statetracker *st)
{
	st->good = FALSE;

	if (!st->prospective || !*st->prospective)
		return NULL;

	if (striword(st->rejected, st->prospective))
		return NULL;

	st->good = TRUE;
	return st->prospective;
}

char *statetracker_reject(statetracker *st)
{
	st->good = FALSE;

	strncat(st->rejected, ";", MAX_REJECTED_LEN);
	strncat(st->rejected, st->prospective, MAX_REJECTED_LEN);

	return NULL;
}

/*******************************************************************/
/***** Primary state-tracking mechanism. ***************************/
/*******************************************************************/

char *find_passed_client(void)
{
     char         *client = NULL;
     statetracker  st;

     /** Try all our various ways of discovering if this session is
	 controlled by a returning user.
     */

     init_statetracker(&st);

     if ((client = find_returning_cmdline_client(&st))) {
	  hzdebugst("found %s; returning cmdline client", client);
     } else if ((client = find_returning_cookie_client(&st))) {
	  set_var(DICT_HAZEL, "_HTTP_COOKIE_USED", TYPE_INT, 1);
	  hzdebugst("found %s; returning cookie client", client);
     } else if (get_var_as_boolean(DICT_CONFIG, "REQUIRE_COOKIES")) {
	  char  *switchtok;

	  switchtok = get_var_as_string(DICT_INPUT, "STORED_COOKIE");

	  if (!*switchtok || !strisame(switchtok, SECURE_COOKIE_SWITCH_TOKEN)) {

	       client = NULL;
	       hzdebugst("found failed; REQUIRE_COOKIES");
	  } else {
	       /** If STORED_COOKIE is SECURE_COOKIE_SWITCH_TOKEN, **/
	       /** then the Hazel-generated redirection URL should **/
	       /** contain a valid client, which we should use!    **/

	       client = get_var_as_string(DICT_INPUT, "CLIENT");
	       hzdebugst("found %s; SECURE_COOKIE_SWITCH_TOKEN", client);
	  }
     } else if ((client = find_returning_path_info_client(&st))) {
	  hzdebugst("found %s; returning path client", client);
     } else if ((client = find_returning_query_client(&st))) {
	  hzdebugst("found %s; returning query client", client);
     } else {
	  hzdebugst("found failed; all attempts failed");
	  client = NULL;
     }

     if (client)
	  set_dict_shopper_safe("CLIENT", TYPE_STR, my_strdup(client));

     return client;
}


/*******************************************************************/
/***** COOKIES *****************************************************/
/*******************************************************************/

/* 
 * Gets Hazel standard cookie's name. Default is defined in state.h
 *
 * Returns the name of the standard Hazel cookie.
 */
char *get_hazel_cookie_name(void)
{
     char *name = NULL;

     /** One can override the name of Hazel's state-tracking cookie **/
     /** by setting HAZEL_COOKIE_NAME in hazel.config.Hazel will use that **/
     /** name instead of the default 'hazelcookie'. Be aware that this **/
     /** will cause all cookies previously set (with a different name) **/
     /** to be ignored by Hazel. **/

     name = get_var_as_string(DICT_CONFIG, "HAZEL_COOKIE_NAME");
     if (!*name) /* check "COOKIE_NAME" for backwards compat */
          name = get_var_as_string(DICT_CONFIG, "COOKIE_NAME");
     if (!*name)
          set_var(DICT_CONFIG, "HAZEL_COOKIE_NAME", TYPE_STR, my_strdup(HAZEL_COOKIE_NAME));

     /* JFS 20091105 always lowercase cookie name and don't create new memory. */
     name = lowercase(get_var_as_string(DICT_CONFIG, "HAZEL_COOKIE_NAME"));

     return name;
}

/*
 * Return the name of the standard cart cookie. Default is defined in state.h
 * 
 * Returns the standard cart cookie name.
 */
char *get_hazel_cart_cookie_name(void)
{
     char *tmp = NULL;
     char *name = NULL;

     /** One can override the name of Hazel's cart cookie **/
     /** by setting CART_COOKIE_NAME in hazel.config.  Hazel will use that **/
     /** name instead of the default 'hazelcart'.  Be aware that this **/
     /** will cause all cookies previously set (with a different name) **/
     /** to be ignored by Hazel. **/

     tmp = get_var_as_string(DICT_CONFIG, "CART_COOKIE_NAME");
     if (*tmp)
	  name = lowercase(my_strdup(tmp));
     else
	  name = my_strdup(CART_COOKIE_NAME); /* hazelcart */

     return name;
}

/* Return the cart cookie delimiter. Default is defined in state.h */
char get_hazel_cart_cookie_delimiter(void)
{
     char        *tmp = NULL;
     static char  delimiter = '\0';
     
     /** One can override the delimiter of Hazel's cart cookie **/
     /** by setting CART_COOKIE_DELIMITER in hazel.config. **/
     /** Hazel will use that name instead of the default '|'. **/
     /** Be aware that this will cause all cookies previously
     /** set (with a different name) to be ignored by Hazel. **/
     
     if (delimiter != '\0')
	  return delimiter;

     tmp = get_var_as_string(DICT_CONFIG, "CART_COOKIE_DELIMITER");
     if (*tmp && strlen(tmp) == 1)
	  delimiter = *tmp;
     else
	  delimiter = CART_COOKIE_DELIMITER;

     return get_hazel_cart_cookie_delimiter();
}

/* Return the cart cookie quantity delimiter. Default is defined in state.h */
char get_hazel_cart_cookie_quantity_delimiter(void)
{
     char        *tmp = NULL;
     static char  delimiter = '\0';
     
     /** One can override the delimiter of Hazel's cart cookie quantity **/
     /** by setting CART_COOKIE_QUANTITY_DELIMITER in hazel.config.  Hazel will use that **/
     /** name instead of the default '^'.  Be aware that this **/
     /** will cause all cookies previously set (with a different name) **/
     /** to be ignored by Hazel. **/

     if (delimiter != '\0')
	  return delimiter;

     tmp = get_var_as_string(DICT_CONFIG, "CART_COOKIE_QUANTITY_DELIMITER");
     if (*tmp && strlen(tmp) == 1)
	  delimiter = *tmp;
     else
	  delimiter = CART_COOKIE_QUANTITY_DELIMITER;

     return get_hazel_cart_cookie_quantity_delimiter();
}

char *find_returning_cookie_client(statetracker *st)
{
     int cartqty = 0;
     char *client = NULL, *cart = NULL, *cartsku = NULL;
     char *rs = NULL, *qpos = NULL, *result = NULL;
     Text *cartwords;
     TextString *cts;
     Var *p;

     /** If cookies are enabled, see if a hazelcookie was passed.  If so,
	 read in any extra encoded userfile data it contains.  If a user
	 file exists for the cookie-client passed, accept its client-id
	 and all other userfile data passed with it.
     */

     if (get_var_as_boolean(DICT_CONFIG, "DISABLE_COOKIES"))
	  return NULL;

     digest_cookies();

     /* cart cookie -
      * Process cart cookie if cart cookies are enabled.
      * Put found selected products into DICT_SELECTED
      * only if DICT_SELECTED hasn't already been modified!
      * fill_query() happens earlier which can add/remove
      * products from cart.
      */
     p = DICT_SELECTED->next;
     if (!p && get_var_as_boolean(DICT_CONFIG, "CART_COOKIE_ENABLED")) {
	  /* cookie names should be stored in the browser lowercase but
	   * stored in DICT_COOKIES uppercase */
	  cart = get_var_as_string(DICT_COOKIES, 
	       UPPERCASE(get_hazel_cart_cookie_name()));

	  if (!cart || !*cart) {
	       hzdebugst("cart cookies enabled; no cart cookie sent");
	  } else {
	       /* check to see if there is an uppercase version of the cart cookie
		* and if so, move the contents over to the proper lower case version.
		* This will ensure that there is just one lowercase version of the 
		* cart cookie presend. Versions of Hazel < 4.146 use an uppercase
		* cart cookie, version of Hazel >= 4.146 use a lower case cart cookie.
		*/
	       rs = strchr(cart, MY_RS);
	       if (*rs)
		    rs = NULL;
	       cartwords = to_words(cart, get_hazel_cart_cookie_delimiter());
	       for (cts = cartwords->first; cts; cts = cts->next) {
		    if (!cts->v)
			 continue;
		    qpos = strchr(cts->v, 
		    	 get_hazel_cart_cookie_quantity_delimiter());
		    if (!qpos)
			 continue;
		    *qpos = 0;
		    cartsku = UPPERCASE(my_strdup(cts->v));
		    cartqty = atoi(qpos + 1);
		    set_selected_quantity(cartsku, cartqty);
		    my_free(cartsku);
	       }
           /* Experimental fix for handling the processing of cart items via custom cookies.
            * We need to tally the order up after running set_selected_quantity() in order
            * to have access to TOTALS (DICT_TOTALS) like HZT_QUANTITY.  This will allow for
            * the display of items in the cart even if we don't have a user file yet. 
            *
            * If EXPERIMENTAL_TALLY_ORDER:1 is set in hazel.config, we force tally_order() */
           if (get_var_as_boolean(DICT_CONFIG, "EXPERIMENTAL_TALLY_ORDER")) {
                fill_products(DICT_SELECTED);
                tally_order(TRUE);
           }
	  }
     }

     /* cookie names should be stored lowercase in the browser but
      * stored uppercase in DICT_COOKIES */
     client = get_var_as_string(DICT_COOKIES, UPPERCASE(get_hazel_cookie_name()));
     if (!client || !*client) {
 	  hzdebugst("no cookie was sent");
	  return NULL;
     }

     /* multiple cookies are bad, they are never comming back, 
      * removed the commented code (that used to be here)*/

     result = inspect_cookie_client(st, client);
     if (result)
          return client;

     return NULL;
}

char *inspect_cookie_client(statetracker *st, char *cookieclient)
{
     char *error = NULL;

     /* This will reject the session if we got a NULL cookieclient passed in. */
     if (!statetracker_nominate(st, cookieclient))
	  return NULL;

     /* Make sure cookieclient doesn't already exist and looks like a valid cookie */
     if ((error = returning_client_invalid(cookieclient))) {
	  hzdebugst("reject cookie client %s: %s", cookieclient, error);
	  return statetracker_reject(st);
     }

     /* If userfiles are NOT disabled, preread the client information 
     * NOTE: In this context, userfiles and the user table are the same so
     *       don't remove this check even if you aren't using user files
     *       anymore. 
     */       
     if (!get_var_as_boolean(DICT_CONFIG, "DISABLE_USERFILES"))
	  preread_client(cookieclient);

     set_dict_shopper_safe("STORED_COOKIE", TYPE_STR, my_strdup(cookieclient));

     /* This returns pointer to the client id */
     return statetracker_approve(st);
}

/* 
 * Called when the order is about to be finished, or at a time 
 * when it should be burned, if appropriate. Do not burn if 
 * KEEP_USER_FILES is true.
 * (20080117 meb) well, if we're keeping the user files then keep 
 * cart cookie too, otherwise burn 'em.
 */
bool_t maybe_burn_cookie(void)
{
      if (!get_var_as_boolean(DICT_CONFIG, "KEEP_USER_FILES")) {
	      burn_cookie();
	      return TRUE;
      }

      return FALSE;
}

/*
 * Burn (get rid of) the current cookie
 * Also burn the hazelcartcookie
 */
void burn_cookie(void)
{
	hazelcookie(BURN_COOKIE);
	hazelcartcookie(BURN_COOKIE);
}

/**********************************************************************/
/***** Cookie Bakers **************************************************/
/**********************************************************************/

/*
 * Parse the passed in uri in the form of https?://domain.com|net|org 
 * and create a string in the form of of .domain.tld
 *
 * returns the .domain.tld string
 */
char *Hazel_cookie_domain(const char *uri)
{
     char *r = NULL, *r2 = NULL, *r3 = NULL;
     char *fulldomain = NULL, *tld = NULL, *domain = NULL, *cookiedomain = NULL;

     r = strstr(uri, "://"); /* point r to the location of uri where :// begins */
     if (r)
	  r += 3; /* advance the pointer to the beginning of the domain name */
     else
	  r = (char *)uri; /* point r to the beginning of uri */

     r2 = strchr(r, '/'); /* point r2 to the location of the first slash after r */
     if (r2)
	  fulldomain = strdupuntil(r, r2); /* beginning of the domain to first slash */
     else
	  fulldomain = my_strdup(r); /* beginning of domain to end of string */

     r3 = strrchr(fulldomain, '.'); /* point r3 to last dot */
     if (!r3) {
	  hzdebugst("%s => <<no dots>> => %s", uri, fulldomain);
	  return fulldomain;
     }

     if (is_numeric(r3)) {
	  return fulldomain;
     }

     *r3 = 0; /* set the last dot to \0 terminating full domain */
     r3++; /* advance the pointer 1 position after the last dot */
     tld = my_strdup(r3); /* tld is from after the last dot to EOL */

/*      hzdebug("tld=\"%s\"; r=\"%s\"; r3=\"%s\"; fulldomain=\"%s\";", tld, r, r3, fulldomain); */

     r3 = strrchr(fulldomain, '.'); /* r3 points to the second to last dot */
     if (r3) {
	  r3++;
	  domain = my_strdup(r3);
     } else {
	  domain = my_strdup(fulldomain);
     }

     cookiedomain = dupsprintf(".%s.%s", domain, tld);

     my_free(tld);
     my_free(domain);
     my_free(fulldomain);

/*      hzdebugst("%s => %s", uri, cookiedomain); */

     return cookiedomain;
}

/*
 * Bake a cookie for the HTTP_CGI_BIN domain and possibly
 * another cookie for the HTTPS_CGI_BIN domain if the
 * HTTPS_CGI_BIN domain exists on a different domain
 * than the HTTP_CGI_BIN domain
 *
 * Return a string containing each of the cookies.
 */
char *bake_multidomain_cookie(const char *name, const char *val, const char *datestr)
{
     Stream     *s;
     char       *nonsecure = NULL;
     char       *secure = NULL;
     char       *extra_cookie_domains = NULL;
     char       *domainvalue = NULL;
     TextString *domain;
     Text       *domains;
     
     /** 20040817: Send a basic "session cookie" in addition to the rest **/
     /** How about sending multiples with the cookiename prefix, but an **/
     /** identifying suffix, and using whichever are sent? **/

     /** 20080118 meb: I don't know why Quinn is sending this additional cookie,
      ** but I'm going to disable it by default because it keeps my cart cookie
      ** around after I no longer need it.  I don't see the point of this other
      ** cookie anyway... **/
     
     /** 20080519 jfs: Let me explain. A session cookie is set for the domain 
      ** specified in the HTTP_CGI_BIN and another one is possibly set for the
      ** HTTPS_CGI_BIN from the hazel.config file. However there was a problem 
      ** if your secure webserver exists on a different domain than your Hazel 
      ** install, so an additional cookie gets set without a domain specified.
      ** This is called a basic session cookie. This works some of the time but
      ** other times the browser refuses to send a domainless cookie so...
      ** a new config file parameter called EXTRA_COOKIE_DOMAINS was added so 
      ** that an extra cookie is created for each additional domain specified 
      ** instead of the domainless basic session cookie. At some point this code
      ** was lost and reverted back to the domainless basic session cookie.
      ** Then in early 2008 meb disabled the domainless cookie unknowingly
      ** breaking Hazel for customers who have webservers on different domains.
      ** Unfortunately, the browser will not accept a cookie from a domain 
      ** different from the one that created it so the EXTRA_COOKIE_DOMAINS 
      ** solution will not work. The solution is to create a cookie
      ** on the webserver and then pass the UID to the web server on the second 
      ** domain and have that webserver create a new cookie with the same UID 
      ** as the original.
      ** 

      ** 20121009 meb: Added Secure (for SSL cxn) and HttpOnly (to help mitigate
      **               XSS attacks) attributes.  Note that nonsecure and secure
      **               are used as variable names, but only refer to the *_CGI_BIN
      **               values, not whether browser is in Secure Mode (SSL).
      **
      ** 20130503 meb: Disabled the Secure cookie flag.  We can't use this because
      **               it's impractical.  We need ONE cookie whether in secure 
      **               mode or not.  Turning on the secure flag means the cookie
      **               will no longer be sent when we drop back to non-secure mode
      **               which would drop your session, items in cart, etc.
      ** **/

     s = new_stream(64);

     nonsecure = Hazel_cookie_domain(get_var_as_string(
          DICT_CONFIG, "HTTP_CGI_BIN"));

     /* non-secure cookie */
     stream_printf(s, "Set-Cookie: %s=%s; domain=%s; path=%s; expires=%s; HttpOnly%s",
          name, val, nonsecure, "/", datestr, MY_EOL);

     /* DEPRECATED basic session cookie DO NOT USE */
     if (get_var_as_boolean(DICT_CONFIG, "BASIC_SESSION_COOKIE")) 
	  stream_printf(s, "Set-Cookie: %s=%s; path=/%s", name, val, MY_EOL);

     /* secure cookie */
     if (get_var_as_boolean(DICT_CONFIG, "HTTPS_ENABLED")) {
	  secure = Hazel_cookie_domain(get_var_as_string(DICT_CONFIG, "HTTPS_CGI_BIN"));
	  if (!strisame(secure, nonsecure))
	       stream_printf(s, "Set-Cookie: %s=%s; domain=%s; path=%s; expires=%s; HttpOnly%s", 
	           name, val, secure, "/", datestr, MY_EOL);
	  my_free(secure);
     }

     /* DEPRECATED extra cookie domains cookies DO NOT USE */
     extra_cookie_domains = get_var_as_string(DICT_CONFIG, "EXTRA_COOKIE_DOMAINS");
     if (extra_cookie_domains) {
          domains = to_words(extra_cookie_domains, ';');
          for (domain = domains->first; domain; domain = domain->next) {
               domainvalue = Hazel_cookie_domain(domain->v);
               stream_printf(s, "Set-Cookie: %s=%s; domain=%s; path=%s; expires=%s%s",
                   name, val, domainvalue, "/", datestr, MY_EOL);
               my_free(domainvalue);
          }
          my_free(domains);
     }

     my_free(nonsecure);

     return empty_stream(s);
}

char *hazelcookie(int action)
{
    Var     *existing = NULL;
    time_t   expires = 0;
    char    *client = NULL, *cookie = NULL;

    /* If just reading, first try returning an existing cookie. */
    if (action == READ_COOKIE && 
            get_var_as_boolean(DICT_HAZEL, "_HTTP_COOKIE_CACHED"))
        return get_var_as_string(DICT_HAZEL, "_HTTP_COOKIE_CACHED");

    if (action == BURN_COOKIE)
	expires = 1;  /* Make it expire 1 second after the epoch. */
    else if (get_var_as_boolean(DICT_CONFIG, "DISABLE_COOKIES"))
	expires = 0;  /* Don't ever send _any_ cookie header. */
    else if (action == NUKE_COOKIE)
	expires = 0;  /* Don't send _any_ cookie header. */
    else /* Bake a cookie. */
	expires = time(NULL) + get_cookie_expire_period();

    client = (char *)Hazel_encapsulate_client_id();
    cookie = NULL;

    /* If a client id has been assigned, and expires isn't FALSE
     * indicating to send _no_ cookie, then create one. */
    if (*client && expires) {
	 char  *datestr = NULL, *cookievalue = NULL;

	 if (get_var_as_boolean(DICT_CONFIG, "BAKE_USERFILE")) {
	      Text *textclient = NULL;
	      char *strclient = NULL, *encodedclient = NULL;

	      textclient = new_text(NULL);
	      write_client_to_text(textclient, TRUE);
	      strclient = text_tostring(textclient);
	      my_free(textclient);

	      encodedclient = encode_baseXX_string(strclient,
		   COOKIE_USERFILE_BASE);
	      my_free(strclient);

	      cookievalue = dupsprintf("%s~%.4000s", client, encodedclient);
	      my_free(encodedclient);
	 } else {
	      cookievalue = my_strdup(client);
         }

	 datestr = cookie_time(expires);
	 cookie = bake_multidomain_cookie(get_hazel_cookie_name(), cookievalue, datestr);
	 my_free(datestr);
	 my_free(cookievalue);
    }

    /* If cookie isn't blank, cache it. */
    if (cookie && *cookie)
        set_var(DICT_HAZEL, "_HTTP_COOKIE_CACHED", TYPE_STR, cookie);
    else /* Still NULL?  Create a blank cookie. */
        cookie = "";

    return cookie;
}

char *hazelcartcookie(int action)
{
	time_t   expires = 0;
	char    *existing = NULL, *cookie = NULL;

	/* The Cart Cookie:
	 * Every call to this function will cause a lookup of selected products 
	 * (unless cart cookies not enabled or disabled or it's expired).
	 * Selected products and their quantities will be added to the cookie.  
	 */

	/* The Cart Cookie: Special case for EXPIRED cart cookie:
	 * For the cart cookie, only expired cart cookies get cached.  This is
	 * different from the regular session cookie.  This is because we usually
	 * need to walk DICT_SELECTED every time to determine selected products.  
	 * Only time we don't want to do this is when the cart cookie gets expired 
	 * because of no products or a completed order.
	 */
	if (get_var_as_boolean(DICT_CONFIG, "CART_COOKIE_ENABLED")) {
		if (action == READ_COOKIE) {
			if (get_var_as_boolean(DICT_HAZEL, "_HTTP_CART_COOKIE_CACHED")) {
			        existing = my_strdup(get_var_as_string(DICT_HAZEL, 
			                "_HTTP_CART_COOKIE_CACHED"));
				unset_var(DICT_HAZEL, "_HTTP_CART_COOKIE_CACHED");

                                return existing;
			}
		}

		if (action == BURN_COOKIE)
			expires = 1;  /* Make it expire 1 second after the epoch. */
		else if (get_var_as_boolean(DICT_CONFIG, "DISABLE_COOKIES"))
			expires = 0;  /* Don't ever send _any_ cookie header. */
		else if (action == NUKE_COOKIE)
			expires = 0; /* Don't send _any_ cookie header. */
		else /* Bake a cart cookie. */
			expires = time(NULL) + get_cart_cookie_expire_period();

		cookie = NULL;

		/* If 'expires' has some positive value, create a cart cookie */
		if (expires > 0) {
			char        *datestr = NULL, *cookievalue = NULL;
			static char *excepstr = NULL;
			TextString  *excep = NULL;
			Text        *exceps = NULL;
			Var         *p = NULL;
			Var         *root = NULL;
			Stream      *s = NULL;
			char         prodbuf[128];
			long         quantity = 0;
			bool_t       skip = FALSE;

			s = new_stream(2048);		

			/* excepstr is a static *char so we don't have to look up the config file
			 * each time */
			if (!excepstr)
			        excepstr = get_var_as_string(DICT_CONFIG, "CART_COOKIE_EXCEPTIONS");

                        /* remove any products set in the hazel.config file from the cookie */
                        if (*excepstr) {
                                exceps = to_words(excepstr, ';');
                                for (p = DICT_SELECTED->next; p; p = p->next) {
                                        skip = FALSE;
			                for (excep = exceps->first; excep; excep = excep->next) {
		                                if (strisame(excep->v, p->name)) {
		                                        skip = TRUE;
                                                        break;
		                                }
	                                }
	                                if (skip) { continue; }

                                        quantity = var_as_integer(p, 0);
        				if (quantity <= 0) { continue; }

        				memset(prodbuf, 0, sizeof(prodbuf));
        				snprintf(prodbuf, 127, "%s%c%ld%c", 
        				        p->name, 
        				        get_hazel_cart_cookie_quantity_delimiter(), 
        				        quantity, 
        				        get_hazel_cart_cookie_delimiter());
        				stream_add_string(s, prodbuf);
                                }
		        } else {
		                for (p = DICT_SELECTED->next; p; p = p->next) {
	                                quantity = var_as_integer(p, 0);
        				if (quantity <= 0)
        					continue;
					root = get_product_root(p->name);
					/* look for a NOCARTCOOKIE field set to 1 in the products fields 
					 * and if set, do not add the item to the cart cookie 
					 */
					skip = get_var_as_boolean(root, "NOCARTCOOKIE");
					if (!skip) {
	        				memset(prodbuf, 0, sizeof(prodbuf));
	        				snprintf(prodbuf, 127, "%s%c%ld%c", 
	        				        p->name, 
	        				        get_hazel_cart_cookie_quantity_delimiter(), 
	        				        quantity, 
	        				        get_hazel_cart_cookie_delimiter());
	        				stream_add_string(s, prodbuf);
					}
                                }
	                }
			cookievalue = empty_stream(s);

			/* If no products, then remove & expire any existing 
			 * cart cookie instead */
			if (!cookievalue || !*cookievalue) {
				cookievalue = "";
				expires = 1;
			} else {
				trimr(cookievalue, get_hazel_cart_cookie_delimiter());
			}

			datestr = cookie_time(expires);
			cookie = bake_multidomain_cookie(get_hazel_cart_cookie_name(), 
			     cookievalue, datestr);
			my_free(datestr);

            if (*cookievalue)
                my_free(cookievalue);

			/* Only cache expired cart cookies so next READ_COOKIE picks it */
			if (*cookie && (expires == 1))
				set_var(DICT_HAZEL, "_HTTP_CART_COOKIE_CACHED", TYPE_STR, cookie);
		}
	}

	/* Still NULL?  Create a blank cookie. */
	if (!cookie)
		cookie = "";

	return cookie;
}

/*******************************************************************/
/***** COMMAND LINE ************************************************/
/*******************************************************************/

char *find_returning_cmdline_client(statetracker *st)
{
     char *client;

     /** If a client was passed from the command line, we unconditionally
	 accept it, even if a corresponding userfile doesn't exist.

	 Note that a direct CLIENT, as of 3.9BL, is not accepted through
	 any means other than direct cmdline interface.
     */

     client = get_var_as_string(DICT_SHOPPER, "CLIENT");
     if (!*client)
	  return NULL;

     /* We don't particularly care if the client was rejected before, */
     /* since cmdline passage is trusted implicitly. */
     statetracker_nominate(st, client);
    
     if (is_cmdline_action())
	 return statetracker_approve(st);
	
     /* We don't want to outright reject the client here, since it could */
     /* be a legitimately passed query client if not from the cmdline. */
     return NULL;
}

/*******************************************************************/
/***** PATH INFO CLIENT ********************************************/
/*******************************************************************/


char *find_returning_path_info_client(statetracker *st)
{
     char  *encapsulated, *client;
     char  *error;

     encapsulated = Hazel_extract_path_info_client();
     if (!encapsulated)
	  return NULL;

     /** LEAK: This dup'd return value is leaked. **/
     client = Hazel_extract_encapsulated_client_id(encapsulated);
     my_free(encapsulated);

     if (!client)
	  return NULL;

     if (!statetracker_nominate(st, client))
          return NULL;

     if ((error = returning_client_invalid(client))) {
	  hzdebugst("reject path client %s; %s", client, error);
	  return statetracker_reject(st);
     }

     preread_client(client);

     if (client_forgot_cookie(client, DICT_SHOPPER_PR)) {
	  hzdebugst("reject path client %s; forgot cookie",
		  client);

	  delete_preread_client();
	  return statetracker_reject(st);
     }

     if (is_infantile_client(client, DICT_SHOPPER_PR)) {
	  hzdebugst("accept path client %s; infant", client);
	  return statetracker_approve(st);
     }

     if (is_allowed_referer()) {
	  hzdebugst("accept path client %s; allowed referer",
		    client);
	  return statetracker_approve(st);
     }

     if (get_var_as_boolean(DICT_CONFIG, "PARANOID_REFERER_CHECK")) {
	  hzdebugst("reject path client %s; PARANOID_REFERER_CHECK",
		    client);

	  delete_preread_client();
	  return statetracker_reject(st);
     }
     else if (get_var_as_boolean(DICT_CONFIG, "CLIENT_CHECK_DEFAULT")) {
	  hzdebugst("accept path client %s; default", client);
     }
     else {
	  hzdebugst("reject path client %s; default", client);

	  delete_preread_client();
	  return statetracker_reject(st);
     }

     return statetracker_approve(st);
}



/*******************************************************************/
/***** PASSED QUERY CLIENT *****************************************/
/*******************************************************************/

char *find_returning_query_client(statetracker *st)
{
     char  *client;
     char  *error;

     client = get_var_as_string(DICT_INPUT, "CLIENT");
     if (!client || !*client)
	  return NULL;

     if (!statetracker_nominate(st, client))
          return NULL;

     /* 2006-03-27 meb: All clients are "raw" now that we're using MD5 hash 
     if (!get_var_as_boolean(DICT_CONFIG, "ALLOW_RAW_CLIENT")) {
	  hzdebugst("reject query client %s; %s",
		    client, "raw clients forbidden");
	  return statetracker_reject(st);
     }
     */

     if ((error = returning_client_invalid(client))) {
	  hzdebugst("reject query client %s; %s", client, error);
	  return statetracker_reject(st);
     }

     preread_client(client);

     if (client_forgot_cookie(client, DICT_SHOPPER_PR)) {
	  hzdebugst("reject query client %s; forgot cookie",
		  client);

	  delete_preread_client();
	  return statetracker_reject(st);
     }

     if (is_infantile_client(client, DICT_SHOPPER_PR)) {
	  hzdebugst("accept query client %s; infant", client);
	  return statetracker_approve(st);
     }

     if (is_allowed_referer()) {
	  hzdebugst("accept query client %s; allowed referer",
		  client);
	  return statetracker_approve(st);
     }

     if (get_var_as_boolean(DICT_CONFIG, "PARANOID_REFERER_CHECK")) {
	  hzdebugst("reject query client %s; PARANOID_REFERER_CHECK",
		  client);

	  delete_preread_client();
	  return statetracker_reject(st);
     }
     else if (get_var_as_boolean(DICT_CONFIG, "CLIENT_CHECK_DEFAULT")) {
	  hzdebugst("accept query client %s; default", client);
     }
     else {
	  hzdebugst("reject query client %s; default", client);

	  delete_preread_client();
	  return statetracker_reject(st);
     }

     return statetracker_approve(st);
}




/*******************************************************************/
/***** Client-ID State-Track Encoding ******************************/
/*******************************************************************/

/** The base encoding for the client-id encapsulation routines. **/
#define HAZEL_CLIENT_BASEXX_0      50

/** A PATH_INFO environment value begins with this string if it **/
/** contains encapsulated client-id info. **/
/** Its length is indicated in the next macro. **/
#define HAZEL_CLIENT_HZPI_PREFIX     "/hzpi/u/"
#define HAZEL_CLIENT_HZPI_PREFIX_LEN 8

/** This string precedes encoded encapsulated client-id info. **/
/** If changed, change its length in the next macro. **/
#define HAZEL_CLIENT_ENCAP_PREFIX     "HzSt"
#define HAZEL_CLIENT_ENCAP_PREFIX_LEN 4

/** HAZEL_ENCAP_VERSION_LEN is the max string length of ENCAP_VERSION, **/
/** which should be 1-99. **/
#define HAZEL_CLIENT_ENCAP_VERSION     1
#define HAZEL_CLIENT_ENCAP_VERSION_LEN 2

int Hazel_client_id_encapsulation_version(const char *enc)
{
     char  *v, *d;
     int    i;

     /** If the given string appears to be an encapsulated **/
     /** client-id package, return its version.  Else, 0/FALSE. **/

     if (!enc || !*enc || !strbeg(enc, HAZEL_CLIENT_ENCAP_PREFIX))
	  return 0;

     v = (char *)enc;
     v+= HAZEL_CLIENT_ENCAP_PREFIX_LEN;

     d = my_strdup(v);
     d[HAZEL_CLIENT_ENCAP_VERSION_LEN] = 0;
     i = atoi(d);
     my_free(d);

     return i;
}

char *Hazel_extract_path_info_client(void)
{
     char  *pathinfo, *r, *dupinfo;

     pathinfo = getenv("PATH_INFO");
     if (!pathinfo || !*pathinfo)
	  return NULL;

/*      hzdebug("pathinfo = %s;", pathinfo); */

     if (!strbeg(pathinfo, HAZEL_CLIENT_HZPI_PREFIX))
	  return NULL;

     pathinfo += HAZEL_CLIENT_HZPI_PREFIX_LEN;
     dupinfo = my_strdup(pathinfo);

     r = strchr(dupinfo, '/');
     if (r)
	  *r = 0;

     return dupinfo;
}

int Hazel_default_client_encap_version(void)
{
     return get_var_as_integer(DICT_CONFIG, "HZST_VERSION",
			       HAZEL_CLIENT_ENCAP_VERSION);
}

char  *Hazel_encapsulate_client_id(void)
{
     int    encver;
     char  *encoded, *versioned;
     char  *clientid;
     int    expseconds;

     clientid = (char *)get_client_id_string();
     expseconds = time(NULL) + get_user_reap_threshold();

     encver = Hazel_default_client_encap_version();

/*      hzdebug("default encapsulation version is %d", encver); */

     if (encver == 3) {
	  char   *duped, *nptr, *based;
	  char    yoink;
	  Stream *built;

	  /** Assumes client-id is a string of integers. **/
	  /** Leads in with the expiration, then breaks  **/
	  /** the client-id into groups of eight digits  **/
	  /** separated by colons. **/

	  duped = my_strdup(clientid);
	  built = new_stream(128);

	  based = Hazel_tobaseXX(expseconds, 62);
	  stream_printf(built, "%s", based);

	  for (nptr = duped; strlen(nptr) >= HZST03_CHUNKDIGITS; ) {
	       yoink = nptr[HZST03_CHUNKDIGITS];
	       nptr[HZST03_CHUNKDIGITS] = 0;

	       based = Hazel_tobaseXX(atoi(nptr), 62);
	       stream_putc(built, HZST03_CHUNKSEP);
	       stream_printf(built, "%s", based);
	       my_free(based);

	       nptr[HZST03_CHUNKDIGITS] = yoink;
	       nptr += HZST03_CHUNKDIGITS;
	  }

	  if (*nptr) {
	       based = Hazel_tobaseXX(atoi(nptr), 62);
	       stream_putc(built, HZST03_CHUNKSEP);
	       stream_printf(built, "%s", based);
	       my_free(based);
	  }

	  encoded = empty_stream(built);
	  chrsub(encoded, ' ', '0');

	  my_free(duped);

     }
     else if (encver == 2) {
	  char *basedcid, *basedexp;

	  /** Assumes client-id is an 8-digit integer. **/

	  basedcid = Hazel_tobaseXX(atoi(clientid), 62);
	  basedexp = Hazel_tobaseXX(expseconds, 62);

	  encoded = dupsprintf("%6s%6s", basedcid, basedexp);
	  chrsub(encoded, ' ', '0');

	  my_free(basedcid);
	  my_free(basedexp);
     }
     else {

	  /* Client-id may be any string. */

          /* 2006-03-27 meb: don't encode a raw clientid.  This will be our unique MD5 hash */
          return clientid;

          /* 2006-03-27 meb: commented 
          **********************************************
	  char  *raw;

	  raw = dupsprintf("%s%c%10.10d", clientid, MY_RS, expseconds);
	  encoded = encode_baseXX_string(raw, HAZEL_CLIENT_BASEXX_0);
	  my_free(raw);
          ********************************************** 
          */
     }

     versioned = dupsprintf("%s%0*d%s", HAZEL_CLIENT_ENCAP_PREFIX,
			    HAZEL_CLIENT_ENCAP_VERSION_LEN, encver, encoded);
     my_free(encoded);
     return versioned;
}

char  *Hazel_extract_encapsulated_client_id(const char *enc)
{
     char  *enc2, *decoded, *r, *expstr, *clientid;
     int    encver, expsecs, timeleft;

     encver = Hazel_client_id_encapsulation_version(enc);
     if (!encver) {
	  hzdebugst("encapsulated client-id version unknown");
	  return NULL;
     }

     enc2 = (char *)enc;
     enc2 += HAZEL_CLIENT_ENCAP_PREFIX_LEN;
     enc2 += HAZEL_CLIENT_ENCAP_VERSION_LEN;

/*      hzdebugst("encapsulation encoding version = %d;", encver); */
/*      hzdebugst("encapsulation encoded string = %s;", enc2); */

     if (encver == 3) {
	  Text       *chunks;
	  TextString *ts;
	  Stream     *built;

	  chunks = to_words(enc2, HZST03_CHUNKSEP);
	  if (!chunks) {
	       hzdebugst("encapsulated v3 client-id malformed");
	       return NULL;
	  }

	  ts = chunks->first;
	  expsecs = Hazel_frombaseXX(ts->v, 62);
	  timeleft = expsecs - time(NULL);

	  built = new_stream(128);
	  for (ts = ts->next; ts; ts = ts->next)
	       stream_printf(built, "%d", Hazel_frombaseXX(ts->v, 62));
	  clientid = empty_stream(built);

/* 	  hzdebugst("expsecs=%s(%d); timeleft=%d; clientid=%s;", chunks->first->v, expsecs, timeleft, clientid); */

	  free_text(chunks);

     }
     else if ((encver == 2) && (strlen(enc2) == 12)) {
	  char *clear, *stopper;
	  int   cid;

	  stopper  = enc2;
	  stopper += 6;

	  clear = strdupuntil(enc2, stopper);
	  cid = Hazel_frombaseXX(clear, 62);
	  my_free(clear);

	  if (cid < 0) {
	       hzdebugst("encapsulated v2 client-id failed to decode");
	       return NULL;
	  }

	  clientid = dupsprintf("%08d", cid);

	  expsecs = Hazel_frombaseXX(stopper, 62);
	  timeleft = expsecs - time(NULL);
     }
     else {
	  decoded = decode_baseXX_string(enc2, HAZEL_CLIENT_BASEXX_0);
	  if (!decoded) {
	       hzdebugst("encapsulated v1 client-id failed to decode");
	       return NULL;
	  }

	  r = strchr(decoded, MY_RS);
	  if (!r) {
	       hzdebugst("encapsulated v1 client-id missing MY_RS");
	       return NULL;
	  }

	  expstr = r;
	  expstr++;

	  expsecs  = atoi(expstr);
	  timeleft = expsecs - time(NULL);

	  clientid = strdupuntil(decoded, r);
     }

/*      hzdebugst("encapsulated client-id %s expires in %d seconds", clientid,  timeleft); */
     if (timeleft < 1) {
	  hzdebugst("encapsulated client-id has expired");
	  return NULL;
     }

     return clientid;
}

bool_t Hazel_is_servable_path_info(const char *path_info)
{
     return path_info
	  && *path_info
	  && !strbeg(path_info, HAZEL_CLIENT_HZPI_PREFIX)
	  && strchr(path_info, '.');
}



void maybe_repopulate_url_namespace(void)
{
     bool_t  doit = FALSE;
     char   *theme;

     /** Possibly rewrite Hazel URL to include:
	 (a) encapsulated client-id in PATH_INFO, or
	 (b) subdirs for themes
     **/

     theme = (char *)get_theme();
     if (*theme && get_var_as_boolean(DICT_CONFIG, "DOC_ROOT_FOLLOWS_THEME"))
	  doit = TRUE;
     else if (!strstr(get_var_as_string(DICT_URL, "MAIN"),
		      HAZEL_CLIENT_HZPI_PREFIX))
	  doit = TRUE;

     if (!doit)
	  return;

     populate_url_namespace();
     initialize_action_url();

     /** Changes:
	 20020822: Check get_theme instead of %HZE_THEME.
     **/
}

void populate_url_namespace(void)
{
     char  *HAZEL_NAME;
     char  *doc_secure, *doc_nonsecure, *cgi_secure, *cgi_nonsecure;
     char  *clientid, *pathinfo;

     /* Here we fill Hazel's %HZU namespace with the web locations of */
     /* the Hazel CGI and the merchant's documents (images).  This */
     /* includes the quartet of MAIN, CGI_BIN, DOC_ROOT, and DOC_BASE, */
     /* plus versions for NONSECURE and SECURE. */
     HAZEL_NAME     = get_var_as_string(DICT_CONFIG, "HAZEL_NAME");
     cgi_secure     = get_var_as_string(DICT_CONFIG, "HTTPS_CGI_BIN");
     cgi_nonsecure  = get_var_as_string(DICT_CONFIG, "HTTP_CGI_BIN");

     if (get_var_as_boolean(DICT_CONFIG, "DOC_ROOT_FOLLOWS_THEME")) {
	  doc_secure =
	       dupsprintf("%s/themes/%s",
			  get_var_as_string(DICT_CONFIG, "HTTPS_DOC_ROOT"),
			  get_theme());
	  doc_nonsecure =
	       dupsprintf("%s/themes/%s",
			  get_var_as_string(DICT_CONFIG, "HTTP_DOC_ROOT"),
			  get_theme());
     }
     else {
	  doc_secure = my_strdup(
	       get_var_as_string(DICT_CONFIG, "HTTPS_DOC_ROOT"));
	  doc_nonsecure = my_strdup(
	       get_var_as_string(DICT_CONFIG, "HTTP_DOC_ROOT"));
     }

     // 2006-03-27 meb: RANDOMIZE_URL will now control whether this HZPI stuff shows up in
     //                 PATH_INFO as well.
     pathinfo = my_strdup("");
     if (get_var_as_boolean(DICT_CONFIG, "RANDOMIZE_URL")) {
        clientid = (char *)get_client_id_string();
        if (*clientid)
	     pathinfo = dupsprintf("%s%s/%s", HAZEL_CLIENT_HZPI_PREFIX,
	  			Hazel_encapsulate_client_id(), HAZEL_NAME);
        }

     set_var(DICT_URL, "FORM", TYPE_STR,
	     dupsprintf("%s/%s%s", cgi_nonsecure, HAZEL_NAME, pathinfo));
     set_var(DICT_URL, "CGI_BIN", TYPE_STR,
	     my_strdup(cgi_nonsecure));
     set_var(DICT_URL, "DOC_ROOT",TYPE_STR,
	     my_strdup(doc_nonsecure));
     set_var(DICT_URL, "DOC_BASE",TYPE_STR,
	     dupsprintf("%s/", doc_nonsecure));

     set_var(DICT_URL, "FORM_NONSECURE", TYPE_STR,
	     dupsprintf("%s/%s%s", cgi_nonsecure, HAZEL_NAME, pathinfo));
     set_var(DICT_URL, "CGI_BIN_NONSECURE", TYPE_STR,
	     my_strdup(cgi_nonsecure));
     set_var(DICT_URL, "DOC_ROOT_NONSECURE",TYPE_STR,
	     my_strdup(doc_nonsecure));
     set_var(DICT_URL, "DOC_BASE_NONSECURE",TYPE_STR,
	     dupsprintf("%s/", doc_nonsecure));

     set_var(DICT_URL, "FORM_SECURE", TYPE_STR,
	     dupsprintf("%s/%s%s", cgi_secure, HAZEL_NAME, pathinfo));
     set_var(DICT_URL, "CGI_BIN_SECURE", TYPE_STR,
	     my_strdup(cgi_secure));
     set_var(DICT_URL, "DOC_ROOT_SECURE",TYPE_STR,
	     my_strdup(doc_secure));
     set_var(DICT_URL, "DOC_BASE_SECURE",TYPE_STR,
	     dupsprintf("%s/", doc_secure));

     if (get_var_as_boolean(DICT_HAZEL, "_HTTP_COOKIE_USED")) {
	  my_free(pathinfo);
	  pathinfo = my_strdup("");
     }

     set_var(DICT_URL, "MAIN", TYPE_STR,
	     dupsprintf("%s/%s%s", cgi_nonsecure, HAZEL_NAME, pathinfo));
     set_var(DICT_URL, "MAIN_NONSECURE", TYPE_STR,
	     dupsprintf("%s/%s%s", cgi_nonsecure, HAZEL_NAME, pathinfo));
     set_var(DICT_URL, "MAIN_SECURE", TYPE_STR,
	     dupsprintf("%s/%s%s", cgi_secure, HAZEL_NAME, pathinfo));

     my_free(pathinfo);
     my_free(doc_secure);
     my_free(doc_nonsecure);
}

void initialize_action_url(void)
{
     char *fmt, *dupednonsecure;

     /** Set the %HZU_ACTION token, which should contain any ongoing state **/
     /** we want to pass through the URL.  **/

     /** Generally, we do not want to pass anything but a possible **/
     /** `randomizer' value to foil stubborn caches on certain browsers. **/

     /** In earlier Hazel versions, we included the client-id.  Now, any **/
     /** client-related state is included via PATH_INFO in %HZU_MAIN, in **/
     /** the populate_url_namespace function. **/

     if (get_var_as_boolean(DICT_CONFIG, "RANDOMIZE_URL"))
	  fmt = dupsprintf("%s?randomizer=%d&action", "%s", my_random(0));
     else
	  fmt = dupsprintf("%s?action", "%s");

     dupednonsecure = dupsprintf(fmt, get_var_as_string(DICT_URL, "MAIN"));
     set_var(DICT_URL, "ACTION", TYPE_STR, my_strdup(dupednonsecure));
     set_var(DICT_URL, "ACTION_NONSECURE", TYPE_STR, dupednonsecure);
     set_var(DICT_URL, "ACTION_SECURE", TYPE_STR,
	     dupsprintf(fmt, get_var_as_string(DICT_URL, "MAIN_SECURE")));

     my_free(fmt);
}

/*******************************************************************/
/***** Supplemental routines. **************************************/
/*******************************************************************/

bool_t client_forgot_cookie(char *client, Var *shopperdict)
{
     char *stored_cookie = NULL, *passed_cookie = NULL;

     /** Determine if the current shopper has previously sent a cookie
	 yet not sent it with this session. If so, then we should reject
	 him as not having the proper cookie.

	 Because multiple cookies might be sent, all with the proper
	 Hazel cookie name, and because Hazel stores multiple cookies
	 delimited by the MY_RS token, we can't do a straight string
	 comparison of the stored and sent cookie.  Rather than fixing
	 that problem, we simply check whether or not a cookie exists.
     */

     stored_cookie = get_var_as_string(shopperdict, "STORED_COOKIE");
     /* cookie names should be stored in the browser lowercase but
      * stored in DICT_COOKIES uppercase */
     passed_cookie = get_var_as_string(DICT_COOKIES, UPPERCASE(get_hazel_cookie_name()));

     if (*stored_cookie)
           hzdebugst("STORED_COOKIE for %s: %s", client, stored_cookie);

     /* We always want to set the cookie to whatever was passed in. */
     set_dict_shopper_safe("STORED_COOKIE", TYPE_STR, my_strdup(passed_cookie));

     if (!*stored_cookie)
	  return FALSE;

     if (strisame(stored_cookie, SECURE_COOKIE_SWITCH_TOKEN))
	  return FALSE; /* secure-switch pardon */
     else if (!*passed_cookie)
	  return TRUE;  /* stored cookie, but none sent */
     else if (0 && !strisame(stored_cookie, passed_cookie))
	  return TRUE; /* disable this for now */
     else
	  return FALSE;
}

char *returning_client_invalid(char *client)
{
     char  *error = NULL;

     if ((error = is_invalid_client_id(client)))
	  return error;

     if (get_var_as_boolean(DICT_CONFIG, "ALLOW_UNKNOWN_USERS") ||
	 get_var_as_boolean(DICT_CONFIG, "DISABLE_USERFILES"))
	  return NULL;
     else
          error = "userfile disabled";

     if (client_exists(client))
	  return NULL;
     else
          error = "no userfile found";

     return error;
}

bool_t is_infantile_client(char *client, Var *shopperdict)
{
     int     birthdate, age, threshold;

     /** Return true if the client is associated with a userfile which has
	 recently been created and thus not quite reliable yet.
     */

     threshold = get_var_as_integer(DICT_CONFIG, "USER_FILE_INFANCY", 30);
     if (threshold <= 0)
	  return FALSE;

     birthdate = get_var_as_integer(shopperdict,
		     "USERFILE_CREATION_DATE", 0);
     if (birthdate <= 0)
	  return FALSE;

     age = time(NULL) - birthdate;
/*      hzdebugst("user file age = %d; threshold = %d;", age, threshold); */

     return age < threshold;
}

bool_t is_allowed_referer(void)
{
     char        *refraw, *refdom, *allowdom;
     int          i, URI_LEN = 2;
     char        *uri[] = {"HTTP_CGI_BIN", "HTTPS_CGI_BIN"};
     bool_t       OK = FALSE;

     refraw = (char *)getenv("HTTP_REFERER");
     if (!refraw || !*refraw)
	  return FALSE;

     refdom = Hazel_cookie_domain(refraw);
     if (!refdom || !*refdom)
	  return FALSE;

     for (i = 0; i < URI_LEN; i++) {
	  allowdom = Hazel_cookie_domain(get_var_as_string(
					      DICT_CONFIG, uri[i]));
	  OK = strisame(refdom, allowdom);
	  my_free(allowdom);

	  if (OK)
	       break;
     }

     if (!OK) {
	  Text        *words;
	  TextString  *ts;

	  words = to_words(
	       get_var_as_string(DICT_CONFIG, "ALLOWED_REFERERS"), ';');

	  for (ts = words->first; ts; ts = ts->next) {
	       allowdom = Hazel_cookie_domain(ts->v);

	       OK = strisame(refdom, allowdom);
	       my_free(allowdom);

	       if (OK)
		    break;
	  }
     }

     if (!OK) {
	  hzdebugst("rejected refraw = %s;", refraw);
	  hzdebugst("rejected refdom = %s;", refdom);
     }

     my_free(refdom);
     return OK;
}
