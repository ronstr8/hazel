/*******************************************************************/
/***** HAM Template File Routines **********************************/
/*******************************************************************/

#include "ham_templates.h"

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
 * read the template file into TEXTAREA_DATA to display
 *
 * return an error or NULL if good
 */
char *HAM_templates_read_template_file(const char *template)
{
        FILE    *fp = NULL;
        char    *fn = NULL;
	char    *err = NULL, *buffer = NULL, *output = NULL;
	Stream  *s = NULL;

	if (!template || !*template)
	        return my_strdup("bad template filename");

	set_var(DICT_HAZEL, "TEMPLATE", TYPE_STR, my_strdup(template));

	fn = get_template_pathname(template);
	buffer = stralloc(MAX_TEMPLATE_FILE_LINE_LEN);
	if (!buffer)
		err = dupsprintf("there was a problem reading %s, ran out of memory.", template);
	else if (!(fp = fopen(fn, "r")))
		err = dupsprintf("failed to open %s for reading.", template);
        my_free(fn);

	if (err) {
		if (buffer) { my_free(buffer); }
        	if (fp) { fclose(fp); }

        	return err;
	}

	s = new_stream(MAX_TEMPLATE_FILE_LINE_LEN);
	while (my_fgets(buffer, MAX_TEMPLATE_FILE_LINE_LEN, fp)) {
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
 * write the template file back to disk
 *
 * return an error or NULL if good
 */
char *HAM_templates_write_template_file(const char *template)
{
        char    *fn = NULL, *fn_new = NULL;
        char    *err = NULL, *html = NULL;

	if (!template || !*template)
	        return my_strdup("bad template filename");

        fn = get_template_pathname(template);
	fn_new = dupsprintf("%s.new", fn);

        html = html_special_chars_decode(get_var_as_string(DICT_INPUT, 
                "TEMPLATE_FILE_TEXTAREA"));
	if (write_file_from_textarea(fn_new, html))
	        err = dupsprintf("failed to open temp file %s for writing.", fn_new);

	if (fn_rename(fn_new, fn)) {
		err = dupsprintf("failed to rename new template file %s to %s", fn_new, fn);
		fn_delete(fn_new);
	}

	my_free(fn);
	my_free(fn_new);
	my_free(html);

	return err;
}
