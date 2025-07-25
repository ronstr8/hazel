
#include <stdio.h>

#include "defines.h"
#include "string.h"
#include "variables.h"
#include "store.h"

extern Var *DICT_SHOPPER;

extern char **environ;

const char *plugin_version(void) { return "0.002" " " __DATE__ " " __TIME__ " " __FILE__; }

int plugin_pre_action(Var *parms)
{
/*    hzdebug("testplugin::plugin_pre_action called.");  */

    if (!strisame(get_var_as_string(DICT_SHOPPER, "ACTION"), "PLUGIN"))
	return PLUGIN_PASS;

    cgimsg("Your action has been intercepted by a plugin.");
    return PLUGIN_HANDLED;
}

int plugin_pre_validate(void)
{
     char   *host;
     char  **each;

     host = getenv("REMOTE_HOST");

/*     hzdebugst("%s: proxy? %s", host, is_proxied_session() ? "Yes" : "No"); */

     if ((host && striword(host, "aol"))) {
	  for (each = environ; *each; each++) {
	       if (strbeg(*each, "HTTP_") || strbeg(*each, "REMOTE_"))
		    hzdebugst("%s", *each);
	  }
     }

     return PLUGIN_PASS;
}
