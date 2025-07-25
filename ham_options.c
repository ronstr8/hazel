/*******************************************************************/
/***** HAM Options Routines ****************************************/
/*******************************************************************/

#include "ham_options.h"

/*******************************************************************/
/***** Defines *****************************************************/
/*******************************************************************/

/*******************************************************************/
/***** Declarations ************************************************/
/*******************************************************************/

bool_t HAM_options_option_group_exists(char *group);

/*******************************************************************/
/***** Code ********************************************************/
/*******************************************************************/

/*
* Read in the options file into a Hazel Variable
* %HZH_OPTIONS_FILE. 
*
* Return an error message or NULL
*/
char *HAM_options_read_options_file(void)
{
	FILE    *fp = NULL;
	char    *fn = NULL, *optionsfn = NULL;
	char    *err = NULL, *buffer = NULL, *output = NULL;
	Stream  *s = NULL;

	fn = get_options_file_pathname();

	optionsfn = get_var_as_string(DICT_CONFIG, "OPTIONS_FILE");
        if (!*optionsfn)
                optionsfn = "options.txt";

	buffer = stralloc(MAX_OPTION_FILE_LINE_LEN);
	if (!buffer)
		err = dupsprintf("there was a problem reading your %s file, ran out of memory.", 
		        optionsfn);
	else if (!(fp = fopen(fn, "r")))
		err = dupsprintf("failed to open %s for reading.", fn);
	my_free(fn);

	if (err)
		goto error;

	s = new_stream(MY_MAX_STRING);
	while (my_fgets(buffer, MAX_OPTION_FILE_LINE_LEN, fp)) {
	        stream_puts(s, buffer);
        }

	fclose(fp);

	output = empty_stream(s);
	set_var(DICT_HAZEL, "TEXTAREA_DATA", TYPE_STR, 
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
* Write the contents of the %HZH_OPTIONS_FILE Hazel variable 
* into the options.txt file. Make a backup file first.
*
* Return an error message or NULL if all goes well.
*/
char *HAM_options_write_options_file(void)
{
	char *fn = NULL, *fn_new = NULL, *fn_bak = NULL;
	char *err = NULL, *html = NULL;

	fn = get_options_file_pathname();
	fn_new = dupsprintf("%s.new", fn);
	fn_bak = HAM_generate_backup_filename(fn);

	html = html_special_chars_decode(get_var_as_string(DICT_INPUT, 
	        "OPTIONS_FILE_TEXTAREA"));
	if (write_file_from_textarea(fn_new, html)) {
		err = dupsprintf("failed to open temp file %s for writing.%s", 
		        fn_new, MY_EOL);
		hzdebug(err);
	} else if (fn_rename(fn, fn_bak)) {
		err = dupsprintf("failed to rename old options file %s to backup file %s%s", 
		        fn, fn_bak, MY_EOL);
		hzdebug(err);
		fn_delete(fn_new);
		fn_delete(fn_bak);
	} else if (fn_rename(fn_new, fn)) {
		err = dupsprintf("failed to rename new options file %s to options file %s%s", 
		        fn_new, fn, MY_EOL);
		hzdebug(err);
		fn_delete(fn_new);
		fn_delete(fn_bak);
	}

	my_free(fn);
	my_free(fn_new);
	my_free(fn_bak);
	my_free(html);

	return err;
}

/*
* Add, modify, or delete an option.
*
* On success return a List of messages.
* On failure set the result pointer to an 
* error message and return NULL.
*/
List *HAM_options_update(Var *option, char **result, bool_t delete)
{
	FILE *fp = NULL, *fp_new = NULL, *fp_bak = NULL;
	char *fn = NULL, *fn_new = NULL, *fn_bak = NULL, *err = NULL;
	char buffer[MAX_OPTION_FILE_LINE_LEN + 1];
	char *untouched = NULL, *gotoption = NULL, *r = NULL;
	char *group = NULL, *new_group = NULL; 
	char *code = NULL, *new_code = NULL; 
	char *weightmod = NULL, *new_weightmod = NULL;
	char *pricemod = NULL, *new_pricemod = NULL;
	char *desc = NULL, *new_desc = NULL;
	char *currentgroup = NULL, *line = NULL;
	bool_t changed = FALSE, added = FALSE, already_added = FALSE;
	List *updated = NULL;
	ColonBlow f;

	fn = get_options_file_pathname();
	fn_new = dupsprintf("%s.new", fn);
	fn_bak = HAM_generate_backup_filename(fn);

	if (!(fp = fopen(fn, "r"))) {
		err = dupsprintf("failed to open options file %s for reading.", fn);
	} else if (!(fp_new = fopen(fn_new, "w"))) {
		err = dupsprintf("failed to open temporary options file %s for writing.", fn_new);
		fclose(fp);
	} else if (!(fp_bak = fopen(fn_bak, "w"))) {
		err = dupsprintf("failed to open backup options file %s for writing.", fn_bak);
		fclose(fp);
		fclose(fp_new);
	}

	new_code = UPPERCASE(squeeze_nl(var_as_string(get_var(option, "CODE"))));
	new_group = UPPERCASE(squeeze_nl(var_as_string(get_var(option, "GROUP"))));
	if (!delete && (strsame(new_code, "") || (strsame(new_group, ""))))
		err = my_strdup("you must enter an option group and an option code.");

	if (err) {
		my_free(fn);
		my_free(fn_new);
		my_free(fn_bak);

		*result = err;
		return NULL;
	}

	updated = new_list(1);

	code = UPPERCASE(squeeze_nl(var_as_string(get_var(option, "OLDCODE"))));
	new_pricemod = squeeze_nl(var_as_string(get_var(option, "PRICEMOD")));
	new_weightmod = squeeze_nl(var_as_string(get_var(option, "WEIGHTMOD")));
	new_desc = squeeze_nl(var_as_string(get_var(option, "DESC")));

	if (!delete && !HAM_options_option_group_exists(new_group)) {
		while (my_fgets(buffer, MAX_OPTION_FILE_LINE_LEN, fp)) {
			untouched = my_strdup(buffer);
			fputs(untouched, fp_bak);
			fputs(untouched, fp_new);
		}
		changed = TRUE;
		added = TRUE;
		fprintf(fp_new, "[%s]%s", new_group, MY_EOL);
		list_append(updated, create_value(TYPE_STR, 
			dupsprintf("new group \"%s\" added", new_group)));
		if (strsame(new_weightmod, "")) {
			fprintf(fp_new, "%s:%s@%s%s", new_code, 
				new_pricemod, new_desc, MY_EOL);
			list_append(updated, create_value(TYPE_STR, 
				dupsprintf("new option \"%s:%s@%s\" added", 
				new_code, new_pricemod, new_desc)));
		} else {
			fprintf(fp_new, "%s:%s;%s@%s%s", new_code, 
				new_pricemod, new_weightmod, new_desc, MY_EOL);
			list_append(updated,
				create_value(TYPE_STR, 
				dupsprintf("new option \"%s:%s;%s@%s\" added", 
				new_code, new_pricemod, new_weightmod, 
				new_desc)));
		}

		fprintf(fp_new, "[/%s]%s", new_group, MY_EOL);
	} else {
		if (!delete && strsame(code, ""))
			added = TRUE;
		while (my_fgets(buffer, MAX_OPTION_FILE_LINE_LEN, fp)) {
			untouched = my_strdup(buffer);
			fputs(untouched, fp_bak);
			explode_colon(":", '#', buffer, &f);
			if (!delete && currentgroup && strsame(currentgroup, new_group)) {
				/* we are in the right group */
				if (!already_added && !strsame(f.key, "") && 
				    (added || strsame(f.key, code))) {
					char *format_string = NULL, *message = NULL;
					/* we got the right code (or new) */
					changed = TRUE;

					if (strsame(new_weightmod, ""))
						if (f.comment)
							format_string = "%s:%s%s@%s #%s%s";
						else
							format_string = "%s:%s%s@%s%s%s";
					else
						if (f.comment)
							format_string = "%s:%s;%s@%s #%s%s";
						else
							format_string = "%s:%s;%s@%s%s%s";

					message = dupsprintf(format_string, 
						new_code, new_pricemod, 
						new_weightmod, new_desc, 
						(f.comment) ? trimr_ws(f.comment) : "", 
						MY_EOL);
					fputs(message, fp_new);
					list_append(updated, create_value(TYPE_STR, 
						dupsprintf("option %s: %s in group %s\"", 
						(added)?"added":"updated", 
						message, new_group)));
					my_free(message);

					if (added) {
						if (!strsame(f.key, new_code)) {
							fputs(untouched, fp_new);
						}
						already_added = TRUE; /* only add once */
					}
				} else {
					fputs(untouched, fp_new);
				}
			} else {
				if (delete && currentgroup && 
				    !strsame(f.key, "") && 
				     strsame(f.key, code)) {
					changed = TRUE;
					list_append(updated, create_value(TYPE_STR, 
						dupsprintf("option %s deleted from group %s", 
						code, currentgroup)));
				} else {
					fputs(untouched, fp_new);
				}

				if ((buffer[0] == '[') && (r = strrchr(buffer, ']')) && (buffer[1] != '/'))
					currentgroup = UPPERCASE(strdupuntil(buffer + 1, r));
			}

			my_free(untouched);
		}
	}

	fclose(fp);
	fclose(fp_new);
	fclose(fp_bak);

	if (added && (err = HAM_challenge_user("options:a", FALSE))) {
		my_free(err);
		err = dupsprintf("user does not have permission to add options");

		fn_delete(fn_new);
		fn_delete(fn_bak);
	} else if (!changed) {
		fn_delete(fn_new);
		fn_delete(fn_bak);
	} else if (fn_rename(fn_new, fn))
		err = dupsprintf("failed to rename new options file %s to old options file %s", fn_new, fn);

	my_free(fn);
	my_free(fn_new);
	my_free(fn_bak);

	*result = err;
	return updated;
}

/* 
 * Update an option group to give it a new name.
 * If the delete flag is set, delete the option group, this will
 * also delete all options contained in said group. 
 *
 * On success return a list of status messages.
 * On failure set an err message and return NULL.
 */
List *HAM_options_update_option_group(Var *optgroup, char **result, bool_t delete)
{
	FILE *fp = NULL, *fp_new = NULL, *fp_bak = NULL;
	char *fn = NULL, *fn_new = NULL, *fn_bak = NULL;
	char buffer[MAX_OPTION_FILE_LINE_LEN + 1];
	char *untouched = NULL, *gotoption = NULL, *err = NULL, *r = NULL;
	char *current_group = NULL, *group = NULL, *new_group = NULL;
	bool_t changed = FALSE, remove_line = FALSE;
	List *updated = NULL;

	fn = get_options_file_pathname();
	fn_new = dupsprintf("%s.new", fn);
	fn_bak = HAM_generate_backup_filename(fn);

	group = UPPERCASE(trim_ws(get_var_as_string(optgroup, "OLDGROUP")));
	new_group = UPPERCASE(trim_ws(get_var_as_string(optgroup, "GROUP")));

	if (!(fp = fopen(fn, "r"))) {
		err = dupsprintf("failed to open options file %s", fn);
	} else if (!(fp_new = fopen(fn_new, "w"))) {
		err = dupsprintf("failed to open temporary options file %s", fn_new);
		fclose(fp);
	} else if (!(fp_bak = fopen(fn_bak, "w"))) {
		err = dupsprintf("failed to open backup options file %s", fn_bak);
		fclose(fp);
		fclose(fp_new);
	} else if (strsame(group, "") || (!delete && strsame(new_group, ""))) {
		err = my_strdup("The option group was not loaded or blank.");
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

	while (my_fgets(buffer, MAX_OPTION_FILE_LINE_LEN, fp)) {
		untouched = my_strdup(buffer);
		fputs(untouched, fp_bak);

		if ((buffer[0] == '[') && (r = strrchr(buffer, ']'))) {
			if (buffer[1] != '/') {
				current_group = UPPERCASE(strdupuntil(buffer + 1, r));
				if (current_group && strsame(group, current_group)) {
					if (delete) {
						remove_line = TRUE;
						changed = TRUE;
						list_append(updated, create_value(TYPE_STR, dupsprintf("group %s deleted", group)));
					} else {
						changed = TRUE;
						fprintf(fp_new, "[%s]%s", new_group, MY_EOL);
						list_append(updated, create_value(TYPE_STR, dupsprintf("%s changed to %s", group, new_group)));
					}
				} else {
					fputs(untouched, fp_new);
				}
			} else {
				remove_line = FALSE;
				current_group = UPPERCASE(strdupuntil(buffer + 2, r));
				if (current_group && strsame(group, current_group)) {
					if (!delete)
						fprintf(fp_new, "[/%s]%s", new_group, MY_EOL);
				} else {
					fputs(untouched, fp_new);
				}
			}
		} else {
			if (remove_line)
				list_append(updated, create_value(TYPE_STR, dupsprintf("option %s deleted", untouched)));
			else
				fputs(untouched, fp_new);
		}

		my_free(untouched);
	}

	fclose(fp);
	fclose(fp_new);
	fclose(fp_bak);

	if (!changed) {
		fn_delete(fn_new);
		fn_delete(fn_bak);
	} else if (fn_rename(fn_new, fn)) {
		err = dupsprintf("failed to rename new options file %s to old options file %s", fn_new, fn);
	}

	my_free(fn);
	my_free(fn_new);
	my_free(fn_bak);

	*result = err;
	return updated;
}

/*
* Take a passed in option group, if it is in the options file
* return true, if not return false.
*/
bool_t HAM_options_option_group_exists(char *group)
{
	FILE *fp = NULL;
	char *fn = NULL, *buffer = NULL, *r = NULL;
	bool_t gotone = FALSE;
	ColonBlow f;

	fn = get_options_file_pathname();

	buffer = stralloc(MAX_OPTION_FILE_LINE_LEN);
	if (!buffer)
		return FALSE; /* ran out of memory */
	else if (!(fp = fopen(fn, "r")))
		return FALSE; /* failed to open options file */

	while (!gotone && my_fgets(buffer, MAX_OPTION_FILE_LINE_LEN, fp)) {
		/* found an options group line */
		if ((buffer[0] == '[') && (r = strrchr(buffer, ']')) && (buffer[1] != '/')) {
			/* check to see if the current option group name is
			 * the same as the passed in option group name */
			gotone = strsame(group, UPPERCASE(strdupuntil(buffer + 1, r)));
		}
	}
	fclose(fp);

	return gotone;
}
