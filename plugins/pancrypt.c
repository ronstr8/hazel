
#include <stdio.h>

#include "defines.h"
#include "string.h"
#include "variables.h"
#include "store.h"

#define PANCRYPT_SEED "e8EmivoV304zP9USIKlY6rJFtOhjnxkHTD15qAgZBQbsucwadNfRyWGC2pX7ML"

const char *plugin_version(void) { return "0.001"  " " __DATE__ " " __TIME__ " " __FILE__; }

char *do_panenc(char *str, char *seed)
{
    char   *new, *cooked;
    size_t  i, j;

    new = my_strdup(str);

    for (i = 0, j = 0; str[i]; i++, j++) {
	if (!seed[j])
	    j = 0;
	new[i] = str[i] ^ (seed[j] + 127);
	if (!new[i])
	    hzdebug("%d=NUL;", i);
    }

    cooked = my_encrypt_string_2(str, PANCRYPT_SEED, 52);
    my_free(new);

    return cooked;
}

char *do_pandec(char *str, char *seed)
{
    char   *new, *cooked;
    size_t  i, j;

    cooked = my_decrypt_string_2(str, PANCRYPT_SEED);
    new = my_strdup(cooked);

    for (i = 0, j = 0; cooked[i]; i++, j++) {
	if (!seed[j])
	    j = 0;
	new[i] = (seed[j] + 127) ^ cooked[i];
	if (!new[i])
	    hzdebug("%d=NUL;", i);
    }

    my_free(new);

    return cooked;
}

int panenc(void)
{
    char *item, *new, *seed;

    if (!is_cmdline_action())
	cgidie("This action cannot be issued from the web.");

    item = get_var_as_string(DICT_SHOPPER, "ITEM");
    if (!*item)
	cgidie("You must supply an item--a string to be encrypted.");

    seed = get_var_as_string(DICT_CONFIG, "PANCRYPT_SEED");
    if (!*seed)
	cgidie("Your hazel.config doesn't contain a PANCRYPT_SEED value.");
		
    new = do_panenc(item, seed);

    xprintf(NULL);  /* disable HTTP headers */
    printf("%s\n", new);
    my_exit(0);

/*     set_var(DICT_HAZEL, "PANENC", TYPE_STR, my_strdup(new)); */
/*     speak_custom_message("PANENC", "message", "%HZH_PANENC", TRUE, NULL); */

    return PLUGIN_HANDLED;
}

int pandec(void)
{
    char *item, *new, *seed;

    if (!is_cmdline_action())
	cgidie("This action cannot be issued from the web.");

    item = get_var_as_string(DICT_SHOPPER, "ITEM");
    if (!*item)
	cgidie("You must supply an item--a string to be decrypted.");

    seed = get_var_as_string(DICT_CONFIG, "PANCRYPT_SEED");
    if (!*seed)
	cgidie("Your hazel.config doesn't contain a PANCRYPT_SEED value.");
		
    new = do_pandec(item, seed);

    xprintf(NULL);  /* disable HTTP headers */
    printf("%s\n", new);
    my_exit(0);

/*     set_var(DICT_HAZEL, "PANDEC", TYPE_STR, my_strdup(new)); */
/*     speak_custom_message("PANDEC", "message", "%HZH_PANDEC", TRUE, NULL); */

    return PLUGIN_HANDLED;
}

int plugin_pre_action(Var *parms)
{
    char  *action;

/*    hzdebug("pancrypt::plugin_pre_action() called.");  */

    action = get_var_as_string(DICT_SHOPPER, "ACTION");

    if (strisame(action, "CL_PANENC"))
	return panenc();
    else if (strisame(action, "CL_PANDEC"))
	return pandec();

    return PLUGIN_PASS;
}
