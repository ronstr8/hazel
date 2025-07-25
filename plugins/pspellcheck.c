
#include <stdio.h>
#include <string.h>
#include <pspell/pspell.h>

#include "hzml.h"
#include "variables.h"

Text *pspellcheck__word_suggestions(const char *word);
char *pspellcheck__do_HZML_Spell(TagDef *tag);


int plugin_init(void)
{

     register_HZML_function("/HAZEL_SPELL", pspellcheck__do_HZML_Spell);
     return PLUGIN_PASS;
}

char *pspellcheck__do_HZML_Spell(TagDef *tag)
{
     Var   *fields;
     char  *word, *val;
     Text  *suggestions, *item;

     /** Hazel-Spell
         Word="word"     (HZML)
     */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     word = get_var_as_string(fields, "WORD");
     if (!*word)
          val = my_strdup("<!-- Hazel-Spell: no word given -->");
     else if ((suggestions = pspellcheck__word_suggestions(word))) {
	  int          i;
	  TextString  *ts;
	  Text        *full;

	  full = new_text(NULL);

	  for (ts = suggestions->first, i = 1; ts; ts = ts->next, i++) {
	       set_var(DICT_HAZEL, "LOOP_COUNT", TYPE_INT, i);
	       set_var(DICT_HAZEL, "WORD", TYPE_STR, my_strdup(ts->v));

	       item = render_HZML_Text(tag->body, FALSE);
	       text_addstring(full, text_tostring(item));
	       free_text(item);
	  }
	  set_var(DICT_HAZEL, "LOOP_TOTAL", TYPE_INT, i);

	  val = text_tostring(full);

	  free_text(suggestions);
	  free_text(full);
     }
     else
	  val = my_strdup("");

     nuke_var(fields);
     return val;
}

Text *pspellcheck__word_suggestions(const char *word)
{
     PspellCanHaveError    *ret;
     PspellManager         *manager;
     PspellConfig          *config;
     PspellWordList        *wl;
     Text                  *suggestions = NULL;

     config = new_pspell_config();
     pspell_config_replace(config, "language-tag", "en");
     ret = new_pspell_manager(config);

     if (pspell_error_number(ret)) {
	  hzdebug("pspellcheck__word_suggestions:: error: %s",
		  pspell_error_message(ret));
	  return NULL;
     }

     manager = to_pspell_manager(ret);

     if (pspell_manager_check(manager, word, -1)) {
	  hzdebug("pspellcheck__word_suggestions:: %s is valid", word);
	  return NULL;  /** word is valid **/
		  }
     else if (wl = pspell_manager_suggest(manager, word, -1)) {
	  PspellStringEmulation *els;
	  const char            *elm;

	  hzdebug("pspellcheck__word_suggestions:: %s invalid", word);

	  suggestions = new_text(NULL);
	  
	  els = pspell_word_list_elements(wl);
	  while ((elm = pspell_string_emulation_next(els)))
	       text_puts(suggestions, my_strdup(elm));

	  delete_pspell_string_emulation(els);
     }

     delete_pspell_manager(manager);
     delete_pspell_config(config);

     return suggestions;
}

const char *plugin_version(void) { return "1.000" " " __DATE__ " " __TIME__ " " __FILE__; 

     /** 1.000: render_HZML_Text(): added suppress_on_hash arg (always FALSE).         **/
     /**        Hashes don't have special meaning here.                                **/

}
