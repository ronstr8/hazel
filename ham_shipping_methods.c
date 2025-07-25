/*******************************************************************/
/***** HAM Shipping Method Routines ********************************/
/*******************************************************************/

#include "ham_shipping_methods.h"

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
 * Read in the hazel-cat/loops/ship_methods.txt file into a Hazel 
 * Variable %HZH_SHIPPING_METHODS_FILE. 
 *
 * Return an error message or NULL
 */
char *HAM_shipping_methods_read_shipping_methods_file(void)
{
	FILE *fp = NULL;
	char *fn = NULL;
	char *err = NULL, *buffer = NULL;
	char *output = NULL;

	fn = get_shipping_methods_file_pathname();

	buffer = stralloc(MAX_SHIPPING_METHOD_FILE_LINE_LEN);
	if (!buffer)
		err = my_strdup("there was a problem reading the shipping methods file, ran out of memory.");
	else if (!(fp = fopen(fn, "r")))
		err = dupsprintf("failed to open %s for reading.", fn);

	if (err)
		goto error;

	output = stralloc(MAX_SHIPPING_METHOD_FILE_LINE_LEN);

	while (my_fgets(buffer, MAX_SHIPPING_METHOD_FILE_LINE_LEN, fp)) {
		strcat(output, buffer);
		output = realloc(output, MAX_SHIPPING_METHOD_FILE_LINE_LEN * 2);
	}
	fclose(fp);

	if (!output) {
		err = my_strdup("there was a problem reading the shipping methods file, buffering error.");
		goto error;
	}

	set_var(DICT_HAZEL, "SHIPPING_METHODS_FILE", TYPE_STR, 
	        html_special_chars_encode(output));
	if (buffer) { my_free(buffer); }
	if (output) { my_free(output); }
	if (fn) { my_free(fn); }

	return err;

	error:
	if (buffer)
		my_free(buffer);
	if (output)
		my_free(output);
	if (fp)
		fclose(fp);

	return err;
}

/*
* Write the contents of the %SHIPPING_METHODS_FILE Hazel variable 
* into the ship_methods.txt file. Make a backup file first.
*
* Return an error message or NULL if all goes well.
*/
char *HAM_shipping_methods_write_shipping_methods_file(void)
{
	char *fn = NULL, *fn_new = NULL, *fn_bak = NULL;
	char *err = NULL, *textarea = NULL;

	fn = get_shipping_methods_file_pathname();
	fn_new = dupsprintf("%s.new", fn);
	fn_bak = HAM_generate_backup_filename(fn);

	textarea = html_special_chars_decode(get_var_as_string(DICT_INPUT, 
	        "SHIPPING_METHODS_FILE_TEXTAREA"));
	if (write_file_from_textarea(fn_new, textarea)) {
		err = dupsprintf("failed to open temporary shipping methods file %s for writing.%s", 
		        fn_new, MY_EOL);
		hzdebug(err);
	} else if (fn_rename(fn, fn_bak)) {
		err = dupsprintf("failed to rename old shipping methods file %s to backup file %s%s", 
		        fn, fn_bak, MY_EOL);
		hzdebug(err);
		fn_delete(fn_new);
		fn_delete(fn_bak);
	} else if (fn_rename(fn_new, fn)) {
		err = dupsprintf("failed to rename new shipping methods file %s to %s%s", 
		        fn_new, fn, MY_EOL);
		hzdebug(err);
		fn_delete(fn_new);
		fn_delete(fn_bak);
	}

	my_free(fn);
	my_free(fn_new);
	my_free(fn_bak);
	my_free(textarea);

	return err;
}

/*
* Add, modify, or delete a shipping method.
*
* On success return a List of messages.
* On failure set the result pointer to an 
* error message and return NULL.
*/
List *HAM_shipping_methods_update(Var *shipping_method, char **result, bool_t delete)
{
	FILE *fp = NULL, *fp_new = NULL, *fp_bak = NULL;
	char *fn = NULL, *fn_new = NULL, *fn_bak = NULL, *err = NULL;
	char buffer[MAX_SHIPPING_METHOD_FILE_LINE_LEN + 1];
	char *untouched = NULL, *line = NULL;
	char *code = NULL, *new_code = NULL, *desc = NULL;
	bool_t is_diabled = FALSE;
	bool_t changed = FALSE, added = FALSE;
	List *updated = NULL;
	ColonBlow f;

	fn = get_shipping_methods_file_pathname();
	fn_new = dupsprintf("%s.new", fn);
	fn_bak = HAM_generate_backup_filename(fn);

	if (!(fp = fopen(fn, "r"))) {
		err = dupsprintf("failed to open shipping methods file %s for reading.", fn);
	} else if (!(fp_new = fopen(fn_new, "w"))) {
		err = dupsprintf("failed to open temporary shipping methods file %s for writing.", fn_new);
		fclose(fp);
	} else if (!(fp_bak = fopen(fn_bak, "w"))) {
		err = dupsprintf("failed to open backup shipping methods file %s for writing.", fn_bak);
		fclose(fp);
		fclose(fp_new);
	}

	if (err) {
		my_free(fn);
		my_free(fn_new);
		my_free(fn_bak);

		*result = err;
		return NULL;
	}

	updated = new_list(1);

	code = squeeze_nl(get_var_as_string(shipping_method, "OLDCODE"));
	new_code = squeeze_nl(get_var_as_string(shipping_method, "CODE"));
	desc = squeeze_nl(get_var_as_string(shipping_method, "DESC"));
	if (!delete && (!*new_code || !*desc)) {
		err = my_strdup("you must enter a shipping method code and description.");
		my_free(fn);
		my_free(fn_new);
		my_free(fn_bak);

		*result = err;
		return NULL;
	}

	if (!delete)
		added = TRUE; /* set added to true initially if not deleting */

	while (my_fgets(buffer, MAX_SHIPPING_METHOD_FILE_LINE_LEN, fp)) {
		untouched = my_strdup(buffer);
		fputs(untouched, fp_bak);
		if (*buffer == '\n' || *buffer == '#') { /* comment */
			fputs(untouched, fp_new);
			continue;
		}
		if (explode_colon(";", '#', buffer, &f))
			continue;

		if (strisame(f.key, code)) {
			added = FALSE; /* already in the file, not added */
			if (delete) {
				changed = TRUE;
				list_append(updated, create_value(TYPE_STR, dupsprintf("shipping method %s deleted", code)));
			} else if (!strisame(new_code, f.key) || !strisame(desc, f.val)) {
				if (f.comment)
					fprintf(fp_new, "%s;%s #%s%s", lowercase(new_code), desc, f.comment, MY_EOL);
				else
					fprintf(fp_new, "%s;%s%s", lowercase(new_code), desc, MY_EOL);
				changed = TRUE;
				list_append(updated, create_value(TYPE_STR, dupsprintf("shipping method %s updated", new_code)));
			} else {
				fputs(untouched, fp_new);
			}
		} else {
			fputs(untouched, fp_new);
		}

		my_free(untouched);
	}

	/* add a new shipping method */
	if (!delete && added) {
		fprintf(fp_new, "%s;%s%s", lowercase(new_code), desc, MY_EOL);
		list_append(updated, create_value(TYPE_STR, dupsprintf("shipping method %s added", new_code)));
	}

	fclose(fp);
	fclose(fp_new);
	fclose(fp_bak);

	if (added && (err = HAM_challenge_user("shipping_methods:a", FALSE))) {
		my_free(err);
		err = dupsprintf("user does not have permission to add shipping methods");

		fn_delete(fn_new);
		fn_delete(fn_bak);
	} else if (!changed && !added) {
		fn_delete(fn_new);
		fn_delete(fn_bak);
	} else if (fn_rename(fn_new, fn)) {
		err = dupsprintf("failed to rename new shipping methods file %s to old shipping methods file %s", fn_new, fn);
	}

	my_free(fn);
	my_free(fn_new);
	my_free(fn_bak);

	*result = err;
	return updated;
}
