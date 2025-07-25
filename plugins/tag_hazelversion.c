
#include <stdio.h>

#include "defines.h"
#include "string.h"
#include "variables.h"
#include "store.h"

#include "hzml.h"


extern char *do_HZML_Plugin_Handled(TagDef *tag);

const char *plugin_version(void) {
     return "0.002" " " __DATE__ " " __TIME__ " " __FILE__;

     /** 0.001: first attempt at plugin that defines new tag <Hazel-Version /> that simply returns  **/
     /**        current version of Hazel (20070909 meb).                                            **/
     /** 0.002: changed to actually get the coded version inside the current hazel.cgi instead of   **/
     /**        what got hardcoded inside this plugin (oops!)     -20070918 meb                     **/



}

int plugin_define_tag(Var *parms)
{
    /* All plugin-handled tags register with do_HZML_Plugin_Handled */
    register_HZML_function("HAZEL_VERSION",       do_HZML_Plugin_Handled);

    return PLUGIN_PASS;
}

int plugin_do_hzml_tag(Var *parms)
{
    char *name, *version;
    Text *body;

    name = UPPERCASE(get_var_as_string(parms, "NAME"));

    /* Handle <Hazel_Version /> tag */
    if (strsame(name, "HAZEL_VERSION")) {
	  body = get_var_as_text(parms, "BODY");
	  version = get_var_as_string(DICT_HAZEL, "HAZEL_VERSION");
	  text_addstring(body, my_strdup(version));
	  return PLUGIN_HANDLED;
    }

    /* Didn't handle anything so pass on through */
    return PLUGIN_PASS;
}
