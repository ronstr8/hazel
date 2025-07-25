/*******************************************************************/
/***** HAM Credit Type Routines ************************************/
/*******************************************************************/

#include "ham_credit_types.h"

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
 * Read in the hazel-cat/loops/credit_types.txt file into a Hazel 
 * Variable %HZH_CREDIT_TYPES_FILE. 
 *
 * Return an error message or NULL
 */
char *HAM_credit_types_read_credit_types_file(void)
{
	FILE    *fp = NULL;
	char    *fn = NULL;
	char    *err = NULL, *buffer = NULL, *output = NULL;
	Stream  *s = NULL;

	fn = get_credit_types_file_pathname();

	buffer = stralloc(MAX_CREDIT_TYPE_FILE_LINE_LEN);
	if (!buffer)
		err = my_strdup("there was a problem reading the credit types file, ran out of memory.");
	else if (!(fp = fopen(fn, "r")))
		err = dupsprintf("failed to open %s for reading.", fn);
	my_free(fn);

	if (err)
		goto error;

        s = new_stream(MY_MAX_STRING);
	while (my_fgets(buffer, MAX_CREDIT_TYPE_FILE_LINE_LEN, fp)) {
	        stream_puts(s, buffer);
        }

	fclose(fp);
	
	output = empty_stream(s);

	set_var(DICT_HAZEL, "CREDIT_TYPES_FILE", TYPE_STR, 
	        html_special_chars_encode(output));

	my_free(buffer);
	my_free(output);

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
* Write the contents of the %CREDIT_TYPES_FILE Hazel variable 
* into the credit_types.txt file. Make a backup file first.
*
* Return an error message or NULL if all goes well.
*/
char *HAM_credit_types_write_credit_types_file(void)
{
	char *fn = NULL, *fn_new = NULL, *fn_bak = NULL;
	char *err = NULL, *textarea = NULL;

	fn = get_credit_types_file_pathname();
	fn_new = dupsprintf("%s.new", fn);
	fn_bak = HAM_generate_backup_filename(fn);

	textarea = html_special_chars_decode(get_var_as_string(DICT_INPUT, 
	        "CREDIT_TYPES_FILE_TEXTAREA"));
	if (write_file_from_textarea(fn_new, textarea)) {
		err = dupsprintf("failed to open temporary credit types file %s for writing.%s", 
		        fn_new, MY_EOL);
		hzdebug(err);
	} else if (fn_rename(fn, fn_bak)) {
		err = dupsprintf("failed to rename old credit types file %s to backup file %s%s", 
		        fn, fn_bak, MY_EOL);
		hzdebug(err);
		fn_delete(fn_new);
		fn_delete(fn_bak);
	} else if (fn_rename(fn_new, fn)) {
		err = dupsprintf("failed to rename new credit types file %s to %s%s", 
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
* Add, modify, or delete a credit type.
*
* On success return a List of messages.
* On failure set the result pointer to an 
* error message and return NULL.
*/
List *HAM_credit_types_update(Var *credit_type, char **result, bool_t delete)
{
	FILE *fp = NULL, *fp_new = NULL, *fp_bak = NULL;
	char *fn = NULL, *fn_new = NULL, *fn_bak = NULL, *err = NULL;
	char buffer[MAX_CREDIT_TYPE_FILE_LINE_LEN + 1];
	char *untouched = NULL, *line = NULL;
	char *code = NULL, *new_code = NULL, *desc = NULL;
	bool_t is_diabled = FALSE;
	bool_t changed = FALSE, added = FALSE;
	List *updated = NULL;
	ColonBlow f;

	fn = get_credit_types_file_pathname();
	fn_new = dupsprintf("%s.new", fn);
	fn_bak = HAM_generate_backup_filename(fn);

	if (!(fp = fopen(fn, "r"))) {
		err = dupsprintf("failed to open credit types file %s for reading.", fn);
	} else if (!(fp_new = fopen(fn_new, "w"))) {
		err = dupsprintf("failed to open temporary credit types file %s for writing.", fn_new);
		fclose(fp);
	} else if (!(fp_bak = fopen(fn_bak, "w"))) {
		err = dupsprintf("failed to open backup credit types file %s for writing.", fn_bak);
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

	code = squeeze_nl(get_var_as_string(credit_type, "OLDCODE"));
	new_code = squeeze_nl(get_var_as_string(credit_type, "CODE"));
	desc = squeeze_nl(get_var_as_string(credit_type, "DESC"));
	if (!delete && (!*new_code || !*desc)) {
		err = my_strdup("you must enter a credit type code and a description.");
		my_free(fn);
		my_free(fn_new);
		my_free(fn_bak);

		*result = err;
		return NULL;
	}

	if (!delete)
		added = TRUE; /* set added to true initially if not deleting */

	while (my_fgets(buffer, MAX_CREDIT_TYPE_FILE_LINE_LEN, fp)) {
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
				list_append(updated, create_value(TYPE_STR, dupsprintf("credit type %s deleted", code)));
			} else if (!strisame(new_code, f.key) || !strisame(desc, f.val)) {
				changed = TRUE;
				if (f.comment)
					fprintf(fp_new, "%s;%s #%s%s", UPPERCASE(new_code), desc, f.comment, MY_EOL);
				else
					fprintf(fp_new, "%s;%s%s", UPPERCASE(new_code), desc, MY_EOL);
				list_append(updated, create_value(TYPE_STR, dupsprintf("credit type %s updated", new_code)));
			} else {
				fputs(untouched, fp_new);
			}
		} else {
			fputs(untouched, fp_new);
		}

		my_free(untouched);
	}

	if (!delete && added) {
		fprintf(fp_new, "%s;%s%s", UPPERCASE(new_code), desc, MY_EOL);
		list_append(updated, create_value(TYPE_STR, dupsprintf("credit type %s added", new_code)));
	}

	fclose(fp);
	fclose(fp_new);
	fclose(fp_bak);

	if (added && (err = HAM_challenge_user("credit_types:a", FALSE))) {
		my_free(err);
		err = dupsprintf("user does not have permission to add credit types");

		fn_delete(fn_new);
		fn_delete(fn_bak);
	} else if (!changed && !added) {
		fn_delete(fn_new);
		fn_delete(fn_bak);
	} else if (fn_rename(fn_new, fn)) {
		err = dupsprintf("failed to rename new credit types file %s to old credit types file %s", fn_new, fn);
	}

	my_free(fn);
	my_free(fn_new);
	my_free(fn_bak);

	*result = err;
	return updated;
}
