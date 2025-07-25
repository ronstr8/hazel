
/*******************************************************************/
/***** HAM Products File Routines **********************************/
/*******************************************************************/

#include "ham_products.h"
#include "csvparser.h"

/*******************************************************************/
/***** Definitions *************************************************/
/*******************************************************************/

/*******************************************************************/
/***** Declarations ************************************************/
/*******************************************************************/

List *HAM_products_import_line_tab(const char *buffer);
List *HAM_products_import_line_csv(const char *buffer);
int   HAM_products_check_valid(const char *file, const char *format);

/*******************************************************************/
/***** Code ********************************************************/
/*******************************************************************/

/*
* Read in the products file into a Hazel Variable
* %HZH_PRODUCTS_FILE. 
*
* Return an error message or NULL
*/
char *HAM_products_read_products_file(void)
{
	FILE *fp = NULL;
	char *fn = NULL, *productsfn = NULL;
	char *err = NULL, *buffer = NULL, *output = NULL;
	Stream  *s = NULL;

	fn = get_products_file_pathname();

	productsfn = get_var_as_string(DICT_CONFIG, "PRODUCTS_FILE");
        if (!*productsfn)
                productsfn = "products.txt";

	buffer = stralloc(MAX_PRODUCT_FILE_LINE_LEN);
	if (!buffer)
		err = dupsprintf("there was a problem reading your %s file, ran out of memory.", 
		        productsfn);
	else if (!(fp = fopen(fn, "r")))
		err = dupsprintf("failed to open %s for reading.", fn);
	my_free(fn);

	if (err)
		goto error;

	s = new_stream(MY_MAX_STRING);
	while (my_fgets(buffer, MAX_PRODUCT_FILE_LINE_LEN, fp)) {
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
* Write the contents of the %HZH_PRODUCTS_FILE Hazel variable 
* into the products.txt file. Make a backup file first.
*
* Return an error message or NULL if all goes well.
*/
char *HAM_products_write_products_file(void)
{
	char *fn = NULL, *fn_new = NULL, *fn_bak = NULL;
	char *err = NULL, *html = NULL;

	fn = get_products_file_pathname();
	fn_new = dupsprintf("%s.new", fn);
	fn_bak = HAM_generate_backup_filename(fn);

	html = html_special_chars_decode(get_var_as_string(DICT_INPUT, 
	        "PRODUCTS_FILE_TEXTAREA"));
	if (write_file_from_textarea(fn_new, html)) {
		err = dupsprintf("failed to open temp file %s for writing.%s", fn_new, MY_EOL);
		hzdebug(err);
	} else if (fn_rename(fn, fn_bak)) {
		err = dupsprintf("failed to rename old products file %s to backup file %s%s", fn, fn_bak, MY_EOL);
		hzdebug(err);
		fn_delete(fn_new);
		fn_delete(fn_bak);
	} else if (fn_rename(fn_new, fn)) {
		err = dupsprintf("failed to rename new products file %s to products file %s%s", fn_new, fn, MY_EOL);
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
 * Insert any hitherto unset product fields into the products
 * file at the given FP point.
 * 
 * If the new product field is an empty string, do /not/ add
 * its field:value pair.
 * 
 * If you want an empty field added, insert a space for the field
 * value.  (It will be eaten up when Hazel pulls in product data.)
 */
int HAM_products_insert_fp(FILE *fp_new, Var *newproduct, Var *setpairs, List *updated)
{
     Var   *v = NULL;
     char  *sdate = NULL, *newskuid = NULL, *newvalue = NULL;
     int    i = 0;

     newskuid = get_var_as_string(newproduct, "SKUID");
     sdate = my_strdatetime(NULL);

     for (v = newproduct->next; v; v = v->next) {
	  if (var_exists(setpairs, var_name(v)))
	       continue; /** already set **/

	  newvalue = var_as_string(v);
	  if (!*newvalue)
	       continue; /** no value, so don't bother adding one **/

	  i++;
	  fprintf(fp_new, "%s:%s%s", squeeze_nl(var_name(v)), squeeze_nl(newvalue), MY_EOL);

	  if (updated)
	       list_append(updated, create_value(TYPE_STR, 
	            dupsprintf("%s: %s added with value \"%s\"", newskuid, 
	            var_name(v), var_as_string(v))));
     }

     return i;
}

/*
 * Update the products file to add, modify or delete the passed in product.
 * Delete if the delete parameter is set to true.
 * 
 * Return a list of messages on success or fill out the result with an
 * error message and return NULL on error. 
 */
List *HAM_products_update(Var *newproduct, char **result, bool_t delete)
{
     FILE       *fp = NULL, *fp_new = NULL, *fp_bak = NULL;
     char       *fn = NULL, *fn_new = NULL, *fn_bak = NULL;
     char        buffer[MAX_PRODUCT_FILE_LINE_LEN+1];
     char       *untouched = NULL, *gotproduct = NULL, *newskuid = NULL;
     bool_t      changed = FALSE, added = FALSE;
     Var        *newval = NULL, *setpairs = NULL;
     List       *updated = NULL;
     ColonBlow   f;

     *result = NULL;
     newskuid = get_var_as_string(newproduct, "SKUID");
     if (!*newskuid) {
	  *result = my_strdup("no SKUID for new product");
          return NULL;
     } else if (!delete && !is_valid_skuid(newskuid)) {
	  *result = my_strdup("invalid SKUID");
          return NULL;
     }

     UPPERCASE(newskuid);

     /** FIXME: need a HAM_scrub_product routine to strsub newlines, etc. **/
     fn     = get_products_file_pathname();
     fn_new = dupsprintf("%s.new", fn);
     fn_bak = HAM_generate_backup_filename(fn);

     if (!(fp = fopen_delayed(fn, "r", 50))) {
	  *result = dupsprintf("failed to open products file %s", fn);
     } else if (!(fp_new = fopen(fn_new, "w"))) {
	  *result = dupsprintf("failed to open temporary products file %s", fn_new);
	  fclose(fp);
     } else if (!(fp_bak = fopen(fn_bak, "w"))) {
	  *result = dupsprintf("failed to open backup products file %s", fn_bak);
	  fclose(fp);
	  fclose(fp_new);
     }

     if (*result) {
	  my_free(fn);
	  my_free(fn_new);
	  my_free(fn_bak);

	  return NULL;
     }

     setpairs = new_var(NULL);
     updated = new_list(1);

     while (my_fgets(buffer, MAX_PRODUCT_FILE_LINE_LEN, fp)) {
	  untouched = my_strdup(buffer);
	  fputs(untouched, fp_bak);

          if (explode_colon(":", '#', buffer, &f)) {
	       fputs(untouched, fp_new);
	  } else if (strsame(f.key, "SKUID")) {
	       if (gotproduct) {
		    if (delete) {
			 list_append(updated, create_value(TYPE_STR, 
			      dupsprintf("%s: removed", newskuid)));
		    } else {
			 HAM_products_insert_fp(fp_new, newproduct, setpairs, 
			      updated);
		    }

                    changed = TRUE;
		    gotproduct = NULL;
		    fputs(untouched, fp_new);
	       } else if (strsame(UPPERCASE(f.val), newskuid)) {
		    set_var(setpairs, "SKUID", TYPE_NULL);
		    gotproduct = newskuid;
		    if (!delete)
			 fputs(untouched, fp_new);
	       } else {
		    fputs(untouched, fp_new);
	       }
	  } else if (gotproduct && delete) {
	       hzdebug("gotproduct && delete: doing nothing");
	       changed = TRUE;
	       ;  /** do nothing **/
	  } else if (gotproduct && (newval = get_var(newproduct, f.key))) {
	       /** squish any possible newlines into spaces **/
	       squeeze_nl(var_as_string(newval));

	       if (!strsame(var_as_string(newval), f.val)) {
		    if (f.comment) {
			 fprintf(fp_new, "%s:%s #%s%s",
			       f.key, var_as_string(newval), 
			       trimr_ws(f.comment), MY_EOL);
		    } else {
			 fprintf(fp_new, "%s:%s%s", f.key, 
			       var_as_string(newval), MY_EOL);
		    }

		    changed = TRUE;

		    list_append(updated, create_value(TYPE_STR, 
		          dupsprintf("%s: %s changed from \"%s\" to \"%s\"", 
		          newskuid, f.key, f.val, var_as_string(newval))));
	       } else {
		    fputs(untouched, fp_new);
	       }

	       set_var(setpairs, f.key, TYPE_NULL);
	  } else {
	       fputs(untouched, fp_new);
          }

	  my_free(untouched);
     }

     if (gotproduct) {
	  /** If gotproduct is true, then we were editing a product, **/
	  /** so we either have to tell the caller that we deleted **/
	  /** it, or we have to add any new fields. **/

	  if (delete) {
	       list_append(updated, 
	            create_value(TYPE_STR, dupsprintf("%s: removed", newskuid)));
	  } else if (HAM_products_insert_fp(fp_new, newproduct, setpairs, updated)) {
	       ;  /** do nothing **/
	  }

	  changed = TRUE;
     }

     /** If no existing product was found, append the new one. **/
     if (!setpairs->next && !delete) {
	  HAM_products_insert_fp(fp_new, newproduct, setpairs, updated);
	  changed = TRUE;
	  added = TRUE;
     }

     fclose(fp);
     fclose(fp_new);
     fclose(fp_bak);

     nuke_var(setpairs);

     if (added && (*result = HAM_challenge_user("products:a", FALSE))) {
	  fn_delete(fn_new);
	  fn_delete(fn_bak);
     } else if (!changed) {
	  fn_delete(fn_new);
	  fn_delete(fn_bak);
     } else if (fn_rename(fn_new, fn)) {
	  *result = dupsprintf("failed to rename new products file %s to old \
	       products file %s", fn_new, fn);
     }

     my_free(fn);
     my_free(fn_new);
     my_free(fn_bak);

     return updated;
}

/*
 * check to see if a passed in products file is valid, 
 *
 * return 1 if valid, 0 if not valid. 
 */
int HAM_products_check_valid(const char *file, const char *format)
{
	FILE	*fp = NULL;
	int	 returnval = 1, i = 0, j = 0;
	char	*buffer = NULL;
	List	*fieldnames = NULL, *fieldvalues = NULL;
	List    *(*HAM_products_import_line)(const char *buffer);
	int	 skuid = 0, name = 0, price = 0, desc = 0;
	Value	*v = NULL;

	if (!strsame(my_strend(file, format), format))
		return 0;

	if (strisame(format, "csv"))
		HAM_products_import_line = HAM_products_import_line_csv;
	else if (strisame(format, "tab"))
		HAM_products_import_line = HAM_products_import_line_tab;
	else
		return 0;

        fp = fopen_delayed(file, "r", 50);
        if (!fp)
            returnval = 0;

	buffer = stralloc(MAX_PRODUCT_FILE_LINE_LEN);
	if (!buffer)
		returnval = 0;
        else if (!my_fgets(buffer, MAX_PRODUCT_FILE_LINE_LEN, fp))
		returnval = 0;
	else if (!(fieldnames = HAM_products_import_line(buffer)))
		returnval = 0;
	
	for (i=0; (v = list_fetch(fieldnames, i)); i++) {
	        // the first field must be SKUID
	        if (i == 0 && !strsame(value_as_string(v), "SKUID"))
	                returnval = 0;
		if (strsame(value_as_string(v), "SKUID"))
			skuid = 1;
		if (strsame(value_as_string(v), "NAME"))
			name = 1;
		if (strsame(value_as_string(v), "PRICE"))
			price = 1;
		if (strsame(value_as_string(v), "DESC"))
			desc = 1;
	}
	if (!skuid || !name || !price || !desc) // Minimum 4 product fields: SKUID, NAME, PRICE, DESC
		returnval = 0;
	
	/* import the first data line */
	if (!(fieldvalues = HAM_products_import_line(buffer)))
		returnval = 0;
	
	/* import the remaining data lines */
	for (j=0; (v = list_fetch(fieldvalues, j)); j++) {
		; /* do some per fieldvalue checks here if neccessary */
	}
	
	/* if there are a different number of header values than field values
	   then there is an error */
	if (i != j)
		returnval = 0;
	
        fclose(fp);

	if (fieldnames)
		free_list(fieldnames);
	if (fieldvalues)
		free_list(fieldvalues);
	my_free(buffer);

        return returnval;
}

/*
 * Check to see if a tab delimited file is valid.
 *
 * return 1 if valid, 0 if not valid.
 */
int HAM_products_check_valid_tab(const char *file)
{
     return HAM_products_check_valid(file, "tab");
}

/*
 * Check to see if a csv file is valid.
 *
 * return 1 if valid, 0 if not valid.
 */
int HAM_products_check_valid_csv(const char *file)
{
     return HAM_products_check_valid(file, "csv");
}

/*******************************************************************/
/***** Product Image Import to HAM *********************************/
/*******************************************************************/

char *HAM_products_image_import(const char *fn)
{
     char *result = NULL, *dest_dir = NULL, *prod_img_dir = NULL;
     char extension[5];

     if (!*fn)
          return NULL; /* do nothing and return */
     else if (!strchr(fn, '.'))
          return "filename must contain a dot (.) and extension";
     memset(extension, 0, 5); /* zero out the array */
     strcpy(extension, strchr(fn, '.')+1); /* copy the extension */
     if (!(strsame(extension, "jpg") || 
           strsame(extension, "jpeg") || 
           strsame(extension, "gif") || 
           strsame(extension, "png"))) {
          return "valid image types are jpg, gif, and png";
     }

     prod_img_dir = get_var_as_string(DICT_CONFIG, "PRODUCT_IMAGES_DIR");
     if (*prod_img_dir)
          dest_dir = dupsprintf("%s/%s", 
               get_var_as_string(DICT_CONFIG, "DOC_DIR"), prod_img_dir);
     else
          dest_dir = dupsprintf("%s/%s", 
               get_var_as_string(DICT_CONFIG, "DOC_DIR"), "/images/products");

     result = fn_copy(fn, dest_dir);

     if (!result)
          fn_delete(fn);

     return result;
}

/*******************************************************************/
/***** Products Import to HAM **************************************/
/*******************************************************************/

/*
 * Take in an import filename and a format (CSV or TAB) and
 * iterate through it. The first line is assumed to be 
 * the field names. The remaining lines are assumed to be data.
 * Build a products.txt file in Hazel's products file format 
 * from the fields. On success, replace the existing
 * products.txt file with the newly created file. 
 * 
 * Return an error message if something goes wrong, otherwise
 * return NULL. 
 */
char *HAM_products_import(const char *fn, const char *format, bool_t overwrite)
{
     FILE       *fp = NULL, *fp_new = NULL;
     char       *fn_old = NULL, *fn_new = NULL, *fn_bak = NULL;
     char	*result = NULL, c = '\0';
     char       *buffer = NULL, *outval = NULL, *field = NULL;
     List       *fieldnames = NULL, *fieldvalues = NULL;
     int         fieldcount = 0, i = 0, skuidindex = -1, maxline = 0;
     Value      *value = NULL, *name = NULL;
     List       *(*HAM_products_import_line)(const char *buffer);

     if (strisame(format, "CSV"))
	  HAM_products_import_line = HAM_products_import_line_csv;
     else if (strisame(format, "TAB"))
	  HAM_products_import_line = HAM_products_import_line_tab;
     else /* FIXME: Default is TAB delimited */
	  HAM_products_import_line = HAM_products_import_line_tab;

     fn_old = get_products_file_pathname();
     fn_new = dupsprintf("%s.new", fn_old);

     maxline = MAX_PRODUCT_FILE_LINE_LEN;
     buffer = stralloc(maxline);
     if (!buffer)
	  result = my_strdup("there was a problem parsing the input file, \
	       ran out of memory.");
     else if (!(fp = fopen_delayed(fn, "r", 50)))
	  result = dupsprintf("failed to open import file %s.", fn);
     else if (!(fp_new = fopen(fn_new, "w")))
	  result = dupsprintf("failed to open imported products file %s.", fn_new);
     else if (!my_fgets(buffer, MAX_PRODUCT_FILE_LINE_LEN, fp)) 
	  /* handle first line special we'll handle the rest later */
	  result = dupsprintf("import file %s is empty", fn);
     else if (strchr(buffer, '\r') != NULL && strchr(buffer, '\n') == NULL)
	  result = my_strdup("This file appears to be Macintosh (\\r) formatted. Resave as either a DOS-formatted (\\r\\n) or Unix-formatted (\\n) file and reimport.");
     else if (!(fieldnames = HAM_products_import_line(buffer)))
	  result = dupsprintf("failed to parse index line of imported file.");
     else if (HAM_products_import_line == NULL) 
	  result = my_strdup("there was a problem parsing the input file, ran out of memory.");
     else if (!strisame(format, "CSV") && !strisame(format, "TAB"))
	  result = my_strdup("The file you are trying to import is not a CSV or TAB delimited file.");
     else if (strisame(format, "CSV") && !HAM_products_check_valid_csv(fn))
          result = my_strdup("The file you are trying to import is not a valid CSV delimited file.");
     else if (strisame(format, "TAB") && HAM_products_check_valid_tab(fn))
	  result = my_strdup("The file you are trying to import is not a valid TAB delimited file.");

     if (result) {
	  goto error;
     }

     fieldcount = Hazel_list_length(fieldnames);

     for (i = 0; i < fieldcount; i++) {
	  name = list_fetch(fieldnames, i);
	  if (name == NULL) {
	       result = my_strdup("One of the field names is NULL");
	       goto error;
	  }
	  field = UPPERCASE(value_as_string(name));
	  /*hzdebug("i = %d; n = [%s];", i, field);*/

	  if (strsame(field, "SKUID"))
	       skuidindex = i;
     }

     if (skuidindex < 0) {
          result = my_strdup("The first line of the imported file must start with the field names i.e. SKUID,DESC,IMAGE etc");
	  goto error;
     }
     
     while (my_fgets(buffer, MAX_PRODUCT_FILE_LINE_LEN, fp)) {
	  trimr_ws(buffer);
	  fieldvalues = HAM_products_import_line(buffer);

          /* SKUID has to be the first field in the products file */
	  value = list_fetch(fieldvalues, skuidindex);
          if (value == NULL) {
	        result = my_strdup("one of the field values is null");
		goto error;
	  }
	  fprintf(fp_new, "SKUID: %s%s", UPPERCASE(value_as_string(value)), MY_EOL);

	  for (i = 0; i < fieldcount; i++) {
		name = list_fetch(fieldnames, i);
		if (name == NULL) {
			result = my_strdup("One of the field names is NULL");
		        goto error;
		}
		value = list_fetch(fieldvalues, i);
		if (value == NULL) {
			result = my_strdup("one of the field values is NULL");
			goto error;
		}
		if (i != skuidindex) {
			fprintf(fp_new, "%s: %s%s", 
			    UPPERCASE(value_as_string(name)), 
			    value_as_string(value), MY_EOL);
		}
	  }
	  fputs(MY_EOL, fp_new);
	  fflush(fp_new);
	  free_list(fieldvalues);
     }

     fclose(fp);
     fclose(fp_new);

     fn_bak = HAM_generate_backup_filename(fn_old);

     if (fn_rename(fn_old, fn_bak))
	  result = dupsprintf("failed to rename old products file %s to backup file %s", fn, fn_bak);
     else if (fn_rename(fn_new, fn_old))
	  result = dupsprintf("failed to rename new products file %s to products file %s", fn_new, fn);

     my_free(fn_old);
     my_free(fn_new);
     my_free(fn_bak);

     return result;

     error:
     hzdebug("error in HAM_products_import");
     if (fp)
          fclose(fp);
     if (fp_new)
          fclose(fp_new);
     if (fn_old)
          my_free(fn_old);
     if (fn_new)
          my_free(fn_new);
     if (fn_bak)
          my_free(fn_bak);
     if (buffer)
          my_free(buffer);
     return result;
}

/*
 * Take a line from an imported TAB file and break
 * it into fields, iterate through each field and add
 * them to a new list. 
 *
 * Return List of fields
 */
List *HAM_products_import_line_tab(const char *buffer)
{
     trimr_nl((char *)buffer);

     return Hazel_explode_into_list(buffer, '\t', FALSE);
}

/*
* Take a line from an imported CSV file and break
* it into fields, iterate through each field and add
* them to a new list. 
*
* Return List of fields or NULL on error
*/
List *HAM_products_import_line_csv(const char *buffer)
{
	List   *wordslist = NULL;
	int     i = 0;
	int    *numfields = (int *)malloc(sizeof(int));
	int     n = 0;
	char  **csvlist = NULL;
	char    fieldsep[] = ",";

	/*hzdebug("buffer: [%s]", trimr_nl((char *)buffer));*/
	trimr_nl((char *)buffer);

	wordslist = new_list(1);

	csvlist = csvgetlist(buffer, numfields, fieldsep);
	n = *numfields;
	for (i = 0; i < n; i++)
		list_append(wordslist, create_value(TYPE_STR, 
		     my_strdup(csvfield(csvlist, n, i))));

	return wordslist;
}

/*
 * Gets the products fields and returns them as a semi-colon
 * delimited list of fields i.e. SKUID;NAME;PRICE;DESC;SALE_PRICE
 * Uses the HAM_products_find_all_fields() function to do its work.
 *
 * If %HZM_HAM_PRODUCT_FIELDS is set, it just returns the existing
 * product field list, otherwise it sets the %HZM_HAM_PRODUCT_FIELDS 
 * variable and returns the value. 
 *
 * Returns a semi-colon delimited list of product fields.
 */
char *HAM_products_get_product_fields(void)
{
	char *fields = NULL;
	List *fieldlist = NULL;

	/* only grab fields if %HZM_HAM_PRODUCT_FIELDS isn't set */
	if (get_var_as_boolean(DICT_CONFIG, "HAM_PRODUCT_FIELDS")) {
		fields = get_var_as_string(DICT_CONFIG, 
			"HAM_PRODUCT_FIELDS");
	} else {
		fieldlist = HAM_products_find_all_fields();
		if (fieldlist == NULL) {
			/* set %HZM_HAM_PRODUCT_FIELDS to default */
			fields = "SKUID;NAME;PRICE;DESC";
			set_var(DICT_CONFIG, "HAM_PRODUCT_FIELDS", TYPE_STR, 
				fields);
		} else {
			fields = list_serialize(fieldlist, ';');
			set_var(DICT_CONFIG, "HAM_PRODUCT_FIELDS", TYPE_STR, 
				fields);
		}
	}

	return fields;
}

/*
 * Grabs a List of all your product fields. 
 * This is an expensive function if you have a large products file, 
 * however it is cheap if you have the MySQL plugin installed.
 * 
 * Returns a List of product fields or NULL if error
 */
List *HAM_products_find_all_fields(void)
{
     char       *fn = NULL;
     FILE       *fp = NULL;
     Var        *fieldhash = NULL;
     List       *fieldnames = NULL;
     char        buffer[MAX_PRODUCT_FILE_LINE_LEN+1];
     ColonBlow   f;

     fn = get_products_file_pathname();
     if (!(fp = fopen_delayed(fn, "r", 50))) {
	  hzdebug("failed to open products file %s", fn);
	  my_free(fn);

	  return NULL;
     }
     my_free(fn);

     fieldhash = new_var(NULL);

     while (my_fgets(buffer, MAX_PRODUCT_FILE_LINE_LEN, fp))
          if (explode_colon(":", '#', buffer, &f))
	       continue;
	  else
	       set_var(fieldhash, f.key, TYPE_STR, my_strdup(f.val));

     fieldnames = var_list_keys(fieldhash);
     nuke_var(fieldhash);

     return fieldnames;
}

/*******************************************************************/
/***** Products Export from HAM ************************************/
/*******************************************************************/

char *HAM_products_export(const char *fn_new, const char *format)
{
     FILE       *fp = NULL, *fp_new = NULL;
     char       *fn = NULL, *result = NULL;
     char        buffer[MAX_PRODUCT_FILE_LINE_LEN+1];
     char       *outline = NULL;
     List       *fieldnames = NULL;
     Var        *gotproduct = NULL;
     ColonBlow   f;
     char       *(*HAM_products_export_line)(List *fieldnames, Var *product);

     if (strisame(format, "CSV"))
	  HAM_products_export_line = HAM_export_line_csv;
     else
	  HAM_products_export_line = HAM_export_line_tab;

     fn = get_products_file_pathname();

     if (!(fp = fopen_delayed(fn, "r", 50))) {
	  result = dupsprintf("failed to open products file %s", fn);
     } else if (!(fp_new = fopen(fn_new, "w"))) {
	  result = dupsprintf("failed to open export products file %s", fn_new);
	  fclose(fp);
     }

     if (result) {
	  if (fp)
	       fclose(fp);
	  my_free(fn);
	  return result;
     }

     /** Re-opening the file shouldn't be a problem here. **/
     fieldnames = HAM_products_find_all_fields();

     fseek(fp, 0, SEEK_SET);

     /** gotproduct is NULL right now, so this will just write the first **/
     /** line to the output file, with all field names **/
     outline = HAM_products_export_line(fieldnames, gotproduct);
     fprintf(fp_new, "%s%s", outline, MY_EOL);
     my_free(outline);

     /** now the major loop, reading each product entry into a Var, then **/
     /** serializing that info as a line to the output file **/

     while (my_fgets(buffer, MAX_PRODUCT_FILE_LINE_LEN, fp)) {
          if (explode_colon(":", '#', buffer, &f))
	       continue;

	  if (strsame(f.key, "SKUID")) {
	       if (gotproduct) {
		    outline = HAM_products_export_line(fieldnames, gotproduct);
		    fprintf(fp_new, "%s%s", outline, MY_EOL);
		    my_free(outline);

		    nuke_var(gotproduct);
		    gotproduct = NULL;
	       }

	       gotproduct = new_var(f.val);
	       set_var(gotproduct, "SKUID", TYPE_STR, my_strdup(f.val));
	  } else if (gotproduct) {
	       set_var(gotproduct, f.key, TYPE_STR, my_strdup(f.val));
	  }
     }

     if (gotproduct) {
	  outline = HAM_products_export_line(fieldnames, gotproduct);
	  fprintf(fp_new, "%s%s", outline, MY_EOL);
	  my_free(outline);
     }


     fclose(fp);
     fclose(fp_new);

     if (gotproduct)
	  nuke_var(gotproduct);

     free_list(fieldnames);

     my_free(fn);

     return result;
}
