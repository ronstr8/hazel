/*******************************************************************/
/***** HAM Rules Routines ******************************************/
/*******************************************************************/

#include "ham_rules.h"

/*******************************************************************/
/***** Defines *****************************************************/
/*******************************************************************/

/*******************************************************************/
/***** Declarations ************************************************/
/*******************************************************************/

/*******************************************************************/
/***** Code ********************************************************/
/*******************************************************************/

/*
 * read the rules file into a var
 *
 * return an error or NULL if good
 */
char *HAM_rules_read_rules_file(const char *subdir, const char *rules_file)
{
        FILE    *fp = NULL;
        char    *fn = NULL;
	char    *err = NULL, *buffer = NULL, *output = NULL;
	Stream  *s = NULL;

	if (subdir == NULL || *subdir == '\0')
		subdir = "rules";

	if (rules_file == NULL || *rules_file == '\0')
	        return my_strdup("bad rules filename");

	set_var(DICT_HAZEL, "SUBDIR", TYPE_STR, my_strdup(subdir));
	set_var(DICT_HAZEL, "RULES_FILE", TYPE_STR, my_strdup(rules_file));

	fn = get_themed_pathname_or_default(subdir, rules_file);

	buffer = stralloc(MAX_RULES_FILE_LINE_LEN);
	if (!buffer)
		err = dupsprintf("there was a problem reading %s, ran out of memory.", rules_file);
	else if (!(fp = fopen(fn, "r")))
		err = dupsprintf("failed to open %s for reading.", rules_file);

	my_free(fn);

	if (err) {
		if (buffer) { my_free(buffer); }
        	if (fp) { fclose(fp); }

        	return err;
	}

	s = new_stream(MY_MAX_STRING);
	while (my_fgets(buffer, MAX_RULES_FILE_LINE_LEN, fp)) {
	        stream_puts(s, buffer);
        }
	fclose(fp);

    output = empty_stream(s);
	set_var(DICT_HAZEL, "TEXTAREA_DATA", TYPE_STR, 
		html_special_chars_encode(output));

	my_free(buffer);
	my_free(output);

	return err;
}

/*
 * write the rules file back to disk
 *
 * return a pointer to an error message or a NULL pointer if all went well
 */
char *HAM_rules_write_rules_file(const char *subdir, const char *rules_file)
{
        char    *fn = NULL, *fn_new = NULL;
        char    *err = NULL, *textarea = NULL;

	if (!rules_file || !*rules_file)
	        return my_strdup("bad rules filename");

	if (!subdir || !*subdir)
        	fn = get_themed_pathname_or_default("rules", rules_file);
	else
		fn = get_themed_pathname_or_default(subdir, rules_file);
	fn_new = dupsprintf("%s.new", fn);

        textarea = html_special_chars_decode(get_var_as_string(DICT_INPUT, 
                "RULES_FILE_TEXTAREA"));
	if (write_file_from_textarea(fn_new, textarea))
	        err = dupsprintf("failed to open temp file %s for writing.", fn_new);

	if (fn_rename(fn_new, fn)) {
		err = dupsprintf("failed to rename new rules file %s to %s", fn_new, fn);
		fn_delete(fn_new);
	}

	my_free(fn);
	my_free(fn_new);
	my_free(textarea);

	return err;
}
