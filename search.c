
#include "search.h"

/**************************************************************************/
/***** Local Definitions **************************************************/
/**************************************************************************/

#define INFINITE_SEARCH_MAXHITS 999999999

typedef struct SearchLine SearchLine;

struct SearchLine
{
     char    *key;
     char    *s;
     double   f;
     value_t  type;
};

#define SEARCH_MODE_NEXT     2
#define SEARCH_MODE_NEW      1
#define SEARCH_MODE_AGAIN    0
#define SEARCH_MODE_PREV    -1
#define SEARCH_MODE_MAX      3

#define AISLE_MODE_NEXT     2
#define AISLE_MODE_NEW      1
#define AISLE_MODE_GOTO     0
#define AISLE_MODE_PREV    -1
#define AISLE_MODE_MAX      3

#define SEARCHLINE_NOMATCH        0 /* no colon, no pair */
#define SEARCHLINE_NOMATCH_EOF   -1 /* EOF, stop reading (no match) */
#define SEARCHLINE_MATCH          2 /* found pair (value may be empty) */
#define SEARCHLINE_MATCH_SKUID    3 /* found SKUID */
#define SEARCHLINE_MATCH_EOF      1 /* EOF, stop reading (got a pair) */

/**************************************************************************/
/***** Local Declarations *************************************************/
/**************************************************************************/

SearchWord  *new_SearchWord(const char *key, char logic, char comp);
void         free_SearchWord(SearchWord *sw);

SearchSpec  *new_SearchSpec(bool_t nonsearch_loop);
void         free_SearchSpec(SearchSpec *ss);
SearchSpec  *create_SearchSpec(const char *specstr, bool_t spellcheck, bool_t nonsearch_loop);

/* bool_t       parand_failed(SearchSpec *ss);  */
void         clear_found_switches(SearchSpec *ss);
/* bool_t       maybe_exclude_match(char *fields, SearchSpec *spec, Var *prodinfo); */

void populate_matches_dictionary(List *skuids, List *ranks, int start, int end);
void Hazel_skuids_and_ranks_into_dict(List *skuids, List *ranks, int start, int end, Var *whereto);

char *preprocess_search_term(const char *word);
Var  *load_search_term_subs(void);
char *canonical_search_spec_string(SearchQuery *query);
char *canonical_search_spec_words_string(SearchQuery *query);

char *get_search_history_fn(void);
int   save_historical_query(List *skuids, List *ranks);
int   load_historical_query(SearchQuery *query, int start);

void reset_search_tokens(void);
void save_search_results(SearchQuery *query, int maxhits, const char *spec, int mode, int page);

int determine_search_mode(const char *custom);

short get_search_line(FILE *fp, SearchLine *data, bool_t word_search);
short match_line(SearchLine *line, SearchSpec *spec, int debug);

char        *get_spec_string(char *def_field, char def_logic, char def_comp);
Text        *get_spec_words(const char *line);

void append_search_word(SearchSpec *ss, SearchWord *sw);

const char *find_common_matches_template(void);

int search_post_process_matching_skuids(SearchQuery *query, int ascending);
int search_sort_matching_skuids(SearchQuery *query, const char *sortfield);


/**************************************************************************/
/***** The SEARCH Action **************************************************/
/**************************************************************************/

void actionSEARCH(void)
{
     char         *fn=NULL, *search_spec=NULL, *tmp_str=NULL, *def_field=NULL;
     int           search_page=0, tmp_num=0, maxhits=0, maxpages=0, file_mark=0;
     char          def_logic = SEARCH_LOGIC_OR;
     char          def_comp = SEARCH_COMP_CONTAINS;
     int           search_mode = SEARCH_MODE_NEW;
     SearchQuery  *query = NULL;

     /******************************************************/
     /***** Reset some stuff *******************************/
     /******************************************************/

     set_var(DICT_HAZEL, "TOTAL_MATCHES", TYPE_INT, 0);
     set_var(DICT_HAZEL, "PAGE_MATCHES", TYPE_INT, 0);

     /******************************************************/
     /***** Determine the search mode **********************/
     /******************************************************/

     search_mode = determine_search_mode(
	  get_var_as_string(DICT_SHOPPER, "ITEM"));
     if ((search_mode != SEARCH_MODE_NEW) && (search_mode != SEARCH_MODE_MAX))
	  set_dict_shopper_safe("ITEM", TYPE_STR, my_strdup(""));

     /******************************************************/
     /***** Get default fields, logic, comp ****************/
     /******************************************************/

     def_field = default_search_fields(
	  get_var_as_string(DICT_SHOPPER, "SEARCH_FIELD"));
     def_logic = default_search_logic(
	  get_var_as_string(DICT_SHOPPER, "SEARCH_LOGIC"));
     def_comp  = default_search_comp(
	  get_var_as_string(DICT_SHOPPER, "SEARCH_COMP"));

     /******************************************************/
     /***** Get maxhits ************************************/
     /******************************************************/

     if (search_mode == SEARCH_MODE_MAX) {
	  maxhits = INFINITE_SEARCH_MAXHITS;
	  search_mode = SEARCH_MODE_NEW;
     }
     else if ((tmp_num = get_var_as_integer(DICT_SHOPPER, "SEARCH_MAXHITS", 0)))
	  maxhits = tmp_num;
     else if ((tmp_num = get_var_as_integer(DICT_CONFIG, "DEFAULT_SEARCH_MAXHITS", 0)))
	  maxhits = tmp_num;
     else
	  maxhits = 5;

     if (maxhits < 1)
	  maxhits = 1;

     if ((tmp_num = get_var_as_integer(DICT_SHOPPER, "SEARCH_MAXPAGES", 0)))
	  maxpages = tmp_num;
     else if ((tmp_num = get_var_as_integer(DICT_CONFIG, "DEFAULT_SEARCH_MAXPAGES", 0)))
	  maxpages = tmp_num;
     else
	  maxpages = DEFAULT_SEARCH_MAXPAGES;

     if (maxpages < 1)
	  maxpages = 1;

     /*******************************************************************/
     /***** Get the actual search results, either from a stored query ***/
     /***** or by performing a new search. ******************************/
     /*******************************************************************/

     if (search_mode == SEARCH_MODE_NEW) {
	  /* New search, reset search-related fields, do the actual search */

	  reset_search_tokens();

	  search_spec = get_spec_string(def_field, def_logic, def_comp);

	  search_page = 0;
	  file_mark   = 0;

	  query = new_SearchQuery(search_spec, -maxhits, TRUE, FALSE);
	  if (!query)
	       croak_custom_message("SEARCH_SPEC_MISSING", "error", "No search specification was given.  Please go back and try again.", TRUE, NULL);

	  doSearch(query, TRUE);

	  query->total_matches = Hazel_list_length(query->skuids);

	  search_post_process_matching_skuids(query, 0);

	  /** search_post_process does sorting by score (the default unless
	      explictly disabled with DISABLE_SEARCH_RANKING); if SEARCH_SORT
	      or DEFAULT_SEARCH_SORT is given, we re-sort the batch **/
	  tmp_str = get_var_as_string(DICT_SHOPPER, "SEARCH_SORT");
	  if (!*tmp_str)
	       tmp_str = get_var_as_string(DICT_CONFIG, "DEFAULT_SEARCH_SORT");
	  if (*tmp_str)
	       search_sort_matching_skuids(query, tmp_str);

	  populate_matches_dictionary(query->skuids, query->rankings,
				      0, maxhits-1);
     }
     else {
	  int   hist_total;
	  char *hist_spec;

	  hist_total  = get_var_as_integer(DICT_SHOPPER, "SEARCH_HISTORY_TOTAL_PAGES", -1);
	  hist_spec   = get_var_as_string(DICT_SHOPPER, "SEARCH_HISTORY_SPEC");
	  search_page = get_var_as_integer(DICT_SHOPPER, "SEARCH_HISTORY_PAGE", -1);

	  search_spec = my_strdup(hist_spec);
	  search_page--;
	  hist_total--;

	  /* %HZE_SEARCH_HISTORY_PAGE is base-1, while internally */
	  /* we use base-0, thus the weird arithmetic below. */

	  if (search_mode == SEARCH_MODE_AGAIN)
	       search_page += 0;
	  else if (search_mode == SEARCH_MODE_PREV)
	       search_page--;
	  else
	       search_page++;

	  if (search_page < 0)
	       search_page = 0;
	  else if (search_page > hist_total)
	       search_page = hist_total;

	  query = new_SearchQuery(search_spec, maxhits, TRUE, FALSE);
	  if (!query)
	       croak_custom_message("SEARCH_SPEC_MISSING", "error", "No search specification was given.  Please go back and try again.", TRUE, NULL);

	  if (!load_historical_query(query, search_page * maxhits))
	       cgidie("This page of matches is empty.");
     }


     /*****************************************************************/
     /***** If there's still no SEARCH_SPEC, build one. ***************/
     /*****************************************************************/

     tmp_str = get_var_as_string(DICT_SHOPPER, "SEARCH_SPEC");
     if (!*tmp_str)
	  set_dict_shopper_safe("SEARCH_SPEC", TYPE_STR, my_strdup(search_spec));

     /** Set the canonically parsed SEARCH_SPEC as %HZH_SEARCH_SPEC. **/
     /** XXX need to account for mutated_search_spec here? **/
     set_var(DICT_HAZEL, "SEARCH_SPEC", TYPE_STR,
	     canonical_search_spec_string(query));
     set_var(DICT_HAZEL, "SEARCH_SPEC_WORDS", TYPE_STR,
	     canonical_search_spec_words_string(query));

     /******************************************************/
     /***** Save search results ****************************/
     /******************************************************/

     save_search_results(query, maxhits, search_spec, search_mode,
			 search_page);

     /******************************************************/
     /***** Print the results ******************************/
     /******************************************************/

     if (query->total_matches > 0) {
	  char  *mtemplate;

	  /* Would be more efficient to fill while searching. */
	  fill_products(DICT_MATCHES);

	  mtemplate = (char *)find_common_matches_template();
	  if (*mtemplate) {
	       char  *id;

	       id = dupsprintf("custom/%s", mtemplate);
	       fn = get_template_pathname(id);
	       my_free(id);
	  }
	  else
	       fn = get_template_pathname("search/matches.html");

	  print_template(fn);
	  my_free(fn);
     }
     else {

	  fn = get_template_pathname("search/failed.html");

	  print_template(fn);
	  my_free(fn);
     }

     /******************************************************/
     /***** Free the query, go home ************************/
     /******************************************************/

     free_SearchQuery(query);
}


char *do_HZML_Search(TagDef *tag)
{
     char         *search_spec=NULL, *tmp_str=NULL, *def_field=NULL;
     int           search_page=0, tmp_num=0, maxhits=0, maxpages=0;
     char          def_logic = SEARCH_LOGIC_OR;
     char          def_comp = SEARCH_COMP_CONTAINS;
     int           search_mode = SEARCH_MODE_NEW;
     SearchQuery  *query = NULL;
     Var          *fields;

     /** Hazel-Search Spec="searchspec"
	 Action="Next|Prev|Again|Goto|Max|New"
	 Field="defaultsearchfield(s)"
	 Comp="defaultcompchar"
	 Logic="defaultlogic"
	 MaxHits="hitsperpage"
	 MaxPages="maxresultpages"
	 Page="newpage" (for GOTO)

     **/

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     /******************************************************/
     /***** Verify the search key **************************/
     /******************************************************/

     if (!verify_search_key(NULL))
	  	  return Hazel_HZML_output_error(
		       "This catalog does not have a valid search key.");

     /******************************************************/
     /***** Reset some stuff *******************************/
     /******************************************************/

     set_var(DICT_HAZEL, "TOTAL_MATCHES", TYPE_INT, 0);
     set_var(DICT_HAZEL, "PAGE_MATCHES", TYPE_INT, 0);

     /******************************************************/
     /***** Determine the search mode **********************/
     /******************************************************/

     search_mode = determine_search_mode(get_var_as_string(fields, "ACTION"));

     /******************************************************/
     /***** Get default fields, logic, comp ****************/
     /******************************************************/

     def_field = default_search_fields(get_var_as_string(fields, "FIELD"));
     def_logic = default_search_logic(get_var_as_string(fields, "LOGIC"));
     def_comp  = default_search_comp(get_var_as_string(fields, "COMP"));

     /******************************************************/
     /***** Get maxhits ************************************/
     /******************************************************/

     if (search_mode == SEARCH_MODE_MAX) {
	  maxhits = INFINITE_SEARCH_MAXHITS;
	  search_mode = SEARCH_MODE_NEW;
     }
     else if ((tmp_num = get_var_as_integer(fields, "MAXHITS", 0)))
	  maxhits = tmp_num;
     else if ((tmp_num =
	       get_var_as_integer(DICT_CONFIG, "DEFAULT_SEARCH_MAXHITS", 0)))
	  maxhits = tmp_num;
     else
	  maxhits = 5;

     if (maxhits < 1)
	  maxhits = 1;

     if ((tmp_num = get_var_as_integer(fields, "MAXPAGES", 0)))
	  maxpages = tmp_num;
     else if ((tmp_num =
	       get_var_as_integer(DICT_CONFIG, "DEFAULT_SEARCH_MAXPAGES", 0)))
	  maxpages = tmp_num;
     else
	  maxpages = DEFAULT_SEARCH_MAXPAGES;

     if (maxpages < 1)
	  maxpages = 1;

     /*******************************************************************/
     /***** Get the actual search results, either from a stored query ***/
     /***** or by performing a new search. ******************************/
     /*******************************************************************/

     if (search_mode == SEARCH_MODE_NEW) {
	  /* New search, reset search-related fields, do the actual search */

	  reset_search_tokens();

	  /* hack hack bad bad XXX */
	  set_dict_shopper_safe("SEARCH_SPEC", TYPE_STR, my_strdup(get_var_as_string(fields, "SPEC")));
	  search_spec = get_spec_string(def_field, def_logic, def_comp);
	  search_page = 0;

	  query = new_SearchQuery(search_spec, -maxhits, TRUE, FALSE);
	  if (query) {
	       doSearch(query, TRUE);

	       query->total_matches = Hazel_list_length(query->skuids);
	       search_post_process_matching_skuids(query, 0);
	       populate_matches_dictionary(query->skuids,
					   query->rankings, 0, maxhits-1);

	       hzdebug("loaded %d matches from query", query->total_matches);
	  }
	  else
	       hzdebug("query is null");
     }
     else {
	  int   hist_total;
	  char *hist_spec;

	  hist_total  = get_var_as_integer(DICT_SHOPPER,
					   "SEARCH_HISTORY_TOTAL_PAGES", -1);
	  hist_spec   = get_var_as_string(DICT_SHOPPER, "SEARCH_HISTORY_SPEC");
	  search_page = get_var_as_integer(fields, "PAGE", -1);

	  search_spec = my_strdup(hist_spec);
	  search_page--;
	  hist_total--;

	  /* %HZE_SEARCH_HISTORY_PAGE is base-1, while internally */
	  /* we use base-0, thus the weird arithmetic below. */

	  if (search_mode == SEARCH_MODE_AGAIN)
	       search_page += 0;
	  else if (search_mode == SEARCH_MODE_PREV)
	       search_page--;
	  else
	       search_page++;

	  if (search_page < 0)
	       search_page = 0;
	  else if (search_page > hist_total)
	       search_page = hist_total;

	  query = new_SearchQuery(search_spec, maxhits, TRUE, FALSE);
	  if (!query)
	       return Hazel_HZML_output_error(
		    "Missing search spec.");
	  else if (!load_historical_query(query, search_page * maxhits))
	       return Hazel_HZML_output_error(
		    "This page of matches is empty.");
     }


     if (query) {
	  /*****************************************************************/
	  /***** If there's still no SEARCH_SPEC, build one. ***************/
	  /*****************************************************************/

	  tmp_str = get_var_as_string(DICT_SHOPPER, "SEARCH_SPEC");
	  if (!*tmp_str)
	       set_dict_shopper_safe("SEARCH_SPEC", TYPE_STR,
		       my_strdup(search_spec));

	  /** Set the canonically parsed SEARCH_SPEC as %HZH_SEARCH_SPEC. **/
	  /** XXX need to account for mutated_search_spec here? **/
	  set_var(DICT_HAZEL, "SEARCH_SPEC", TYPE_STR,
		  canonical_search_spec_string(query));
	  set_var(DICT_HAZEL, "SEARCH_SPEC_WORDS", TYPE_STR,
		  canonical_search_spec_words_string(query));

	  /******************************************************/
	  /***** Save search results ****************************/
	  /******************************************************/

	  save_search_results(query, maxhits, search_spec, search_mode,
			      search_page);

	  /******************************************************/
	  /***** Free the query, go home ************************/
	  /******************************************************/
	  
	  free_SearchQuery(query);
     }

     return my_strdup("");
}

void register_search_HZML_functions(void)
{
     register_HZML_function("HAZEL_SEARCH", do_HZML_Search);
}

/**************************************************************************/
/***** Search Spec/Query Parsers ******************************************/
/**************************************************************************/

char  *get_spec_string(char *def_field, char def_logic, char def_comp)
{
     char            *full_field, *tmp, *r, *searchable_fields;
     char             now_logic = def_logic, now_comp = def_comp;
     Stream          *s;
     Var             *pv;
     int              parand_mode;
     bool_t           found_key = FALSE, use_parand = FALSE;
     char            *specstr, *p, *now_field, *now_subject = NULL;
     Text            *def_field_words, *tmp_field_words;
     TextString      *ws, *ws2;
     static char     *ss = NULL;

     /**
	If KEY_* are given, use those and only those.  Otherwise, try to       
	find a search string in SEARCH_SPEC or ITEM.

	SEARCH_KEY_*        -- Space-delimited search values for field *.    
	SEARCH_SPEC         -- First choice for query string, overrides ITEM.
     */

     if (ss)
	  return ss;

     if ((parand_mode = get_var_as_integer(DICT_SHOPPER, "SEARCH_PARAND", -1)) >= 0)
	  use_parand = parand_mode ? TRUE : FALSE;
     else if ((parand_mode = get_var_as_integer(DICT_CONFIG, "DEFAULT_SEARCH_PARAND", -1)) >= 0)
	  use_parand = parand_mode ? TRUE : FALSE;
     else
	  use_parand = FALSE;

     searchable_fields = get_var_as_string(DICT_CONFIG, "SEARCHABLE_FIELDS");

     s = new_stream(0);

     for (pv = DICT_SHOPPER->next; pv != NULL; pv = pv->next) {
	  if (!strbeg(pv->name, "SEARCH_KEY_"))
	       continue;

	  full_field      = var_as_string(pv);
	  tmp_field_words = get_spec_words(full_field);

	  for (ws = tmp_field_words->first; ws != NULL; ws = ws->next) {
	       tmp = ws->v;

	       if (strchr(SEARCH_LOGIC_CHARS, *tmp) == NULL)
		    now_logic = def_logic;
	       else {
		    now_logic = *tmp;
		    tmp++;
	       }

	       if (found_key)
		    stream_printf(s, " %c%s", now_logic, pv->name + 11);
	       else
		    stream_printf(s, "%c%s", now_logic, pv->name + 11);

	       if (strchr(SEARCH_COMP_CHARS, *tmp) == NULL) {
		    stream_add_char(s, def_comp);
		    stream_add_string(s, tmp);
	       }
	       else {
		    stream_add_string(s, tmp);
	       }

	       found_key = TRUE;
	  }

	  free_text(tmp_field_words);
     }

     /* append the search spec, if any, to the string */

     if (*(tmp = get_var_as_string(DICT_SHOPPER, "SEARCH_SPEC")))
	  specstr = my_strdup(tmp);
     else
	  return empty_stream(s);

     def_field_words = to_words(def_field, ';');

     now_logic = def_logic;
     now_comp  = def_comp;

     tmp_field_words = get_spec_words(specstr);
     for (ws = tmp_field_words->first; ws != NULL; ws = ws->next) {
	  p = ws->v;



	  if ((r = strchr(SEARCH_LOGIC_CHARS, *p)))
	       now_logic = *p++;
	  else
	       now_logic = def_logic;

	  if ((r = strchr(SEARCH_COMP_CHARS, *p))) {
	       now_comp    = *p++;
	       now_field   = def_field;
	       if (use_parand && (now_logic == SEARCH_LOGIC_AND))
		    now_logic = SEARCH_LOGIC_PARAND;
	       now_subject = p;
	  }
	  else {
	       now_field = "";

	       if ((r = strpbrk(p, SEARCH_COMP_CHARS))) {
		    now_comp    = *r;
		    *r          = MY_NULL_CHAR;

		    now_field   = UPPERCASE(p);

		    if (*searchable_fields &&
			!striword(searchable_fields, now_field)) {

			 /* The field given isn't actually a searchable field, */
			 /* so we might have someone wanting to find what we */
			 /* consider a SEARCH_COMP_CHAR in a value... */

			 now_field = "";
			 *r = now_comp;
		    }
		    else {
			 now_subject = r + 1;
		    }

	       }

	       if (!*now_field) {
		    now_comp    = def_comp;
		    now_field   = def_field;
		    if (use_parand && (now_logic == SEARCH_LOGIC_AND))
			 now_logic = SEARCH_LOGIC_PARAND;
		    now_subject = p;
	       }
	  }

	  if (now_field == def_field) {

	       for (ws2 = def_field_words->first; ws2 != NULL; ws2 = ws2->next) {
		    stream_printf(s, "%s%c%s%c%s", found_key ? " " : "", now_logic, ws2->v, now_comp, now_subject);
		    found_key = TRUE;
	       }
	  }
	  else {
	       stream_printf(s, "%s%c%s%c%s", found_key ? " " : "", now_logic, now_field, now_comp, now_subject);
	  }

	  found_key = TRUE;
     }

     free_text(tmp_field_words);
     free_text(def_field_words);

     my_free(specstr);

     return empty_stream(s);
}


Text *get_spec_words(const char *line)
{
     Text  *t;
     char  *tmp, *p, quote = 0;
     int    i = 0;

     t = new_text(NULL);

     if ((line == NULL) || !(*line))
	  return t;

     tmp = stralloc(strlen(line));

     for (p = (char *)line; isspace(*p); p++)
	  ;

     while (*p) {
	  if (quote) {
	       if (*p == quote)
		    quote = 0;
	       else
		    tmp[i++] = isspace(*p) ? '~' : *p;
	       p++;
	  }
	  else if ((*p == '\'')) {
	      /* if we're at the beginning of the string, */
	      /* or the previous character was alphabetic, */
              /* then interpret the quote as a quote */
	       if (!i || !isalpha(tmp[i-1]))
		    quote = *p;
	       /* else, add it literally, as perhaps an apostrophe */
	       else
		    tmp[i++] = *p;
	       p++;
	  }
	  else if ((*p == '\"')) {
		quote = *p;
	        p++;
	  }
	  else if (!isspace(*p)) {
	       tmp[i++] = *p;
	       p++;
	  }
	  else {
	       tmp[i] = 0;
	       text_addstring(t, my_strdup(tmp));

	       while (isspace(*p))
		    p++;

	       i = 0;
	  }
     }

     if (i) {
	  tmp[i] = 0;
	  text_addstring(t, my_strdup(tmp));
     }

     my_free(tmp);

     return t;
}


SearchSpec  *create_SearchSpec(const char *specstr, bool_t spellcheck, bool_t nonsearch_loop)
{
     SearchSpec   *spec;
     SearchWord   *word;
     Text         *pieces;
     TextString   *ws;
     char         *p, *r, now_logic, now_comp, *now_field, *now_subject;
     char         *new_subject = NULL;

     if (!*specstr)
	  return NULL;

     spec = new_SearchSpec(nonsearch_loop);

     pieces = to_words(specstr, ' ');
     for (ws = pieces->first; ws; ws = ws->next) {
	  p = ws->v;

	  now_logic = *p++;

	  r = strpbrk(p, SEARCH_COMP_CHARS);
	  if (!r)
	       cgidie("Hazel encountered a malformed search specification (<TT>\"%s\"; \"%s\" in particular</TT>).  The probable cause is a misconfiguration of a form field on the shopkeeper's part.", specstr, ws->v);

	  now_comp    = *r;
	  *r++        = 0;
	  now_field   = p;
	  now_subject = r;

	  word = new_SearchWord(now_field, now_logic, now_comp);


	  /** XXX: check for depluralization and trim now_subject here? **/
	  if (spellcheck) {
	       new_subject = preprocess_search_term(now_subject);
	       if (!new_subject)
		    ;
	       else if (*new_subject)
		    now_subject = new_subject;
	       else
		    continue; /** If new is empty string, skip this term **/
	  }
	

	  if (strsame(now_field, "SKUID")) {
	       word->type  = TYPE_STR;
	       word->s     = UPPERCASE(my_strdup(now_subject));
	       word->f     = atof(word->s);
	  }
	  else if (is_numeric(now_subject)) {
	       word->type  = TYPE_F;
	       word->s     = my_strdup(now_subject);
	       word->f     = atof(word->s);
	  }
	  else {
	       char  *dup;
	       int    is_word_search;

	       is_word_search = strchr(SEARCH_WORD_COMP_CHARS, now_comp) && 1;

	       dup = stralloc(strlen(now_subject));
	       for (p = dup, r = now_subject; *r; r++) {
		    if (is_word_search) {
			 if (*r == '~')
			      *p++ = ' ';
			 else
			      *p++ = toupper(*r);
		    }
		    else if (isalpha(*r))
			 *p++ = toupper(*r);
		    else if (isdigit(*r) || (*r == '.'))
			 *p++ = *r;
	       }
	       *p = 0;

	       word->type  = TYPE_STR;
	       word->s     = dup;
	       word->f     = atof(word->s);
	  }

	  if (now_logic == SEARCH_LOGIC_PARAND)
	       set_var(spec->parand_words, word->s, TYPE_NULL);

	  /** Free any preprocessed search term. **/
	  if (new_subject)
	       my_free(new_subject);

	  append_search_word(spec, word);
     }

     free_text(pieces);

     return spec;
}

/********************************************************************/
/***** The Search Engine ********************************************/
/********************************************************************/

void Hazel_search_line_from_products_dict(SearchLine *data, Var *p,
					  char *mutableline)
{
     /** Load a SearchLine structure with data from a product
	 record inside DICT_PRODUCTS or like dictionary.

	 mutableline is an alternative to var_as_string(p) which
	 this routine is allowed to mutate into what the search
	 engine routines will expect for string searches, eg.
	 canonically uppercase.
     **/

     data->key = var_name(p);

     switch (var_type(p)) {
     case TYPE_NULL:
	  data->type = TYPE_NULL;
	  data->f = 0;
	  data->s = NULL;
	  break;
     case TYPE_FLOAT:
     case TYPE_INT:
	  data->type = TYPE_FLOAT;
	  data->f = var_as_float(p, 0.00);
	  data->s = mutableline;
	  break;
     default:
	  data->type = TYPE_STR;
	  data->f = 0;
	  UPPERCASE(mutableline);
	  data->s = mutableline;
     }

     return;
}

int Hazel_search_products_dict(Var *prods, SearchQuery *query)
{
     int         total_matches = 0, loop_matched = 0;
     int         matched = 0, debug = 0;
     SearchLine  data;
     char        mutableline[MY_MAX_STRING+1];
     Var        *v, *prodinfo, *p;

     /** This routine assumes products have already been loaded
	 into the DICT_PRODUCTS namespace.  That data could have
	 come from anywhere, eg. a MySQL search. Note that the
	 actual prods dictionary passed does not contain any
	 real product data, which begs the question of why we're
	 using that bulky structure instead of just passing the
	 query with pre-loaded ->skuids, or a simple list.

	 However, fill_products takes a Var, so unless we want
	 to rewrite that and every other damn thing, etc. we
	 just use the damned Var. **/

     if (!prods)
	  return -1;

     for (v = prods->next; v; v = v->next) {

 	  /*hzdebug("inspecting %s", var_name(v));*/

	  if (total_matches >= query->hard_max)
	       break; /* absolute maximum matches--stop now! */
	  else if (query->get_all_matches)
	       ;
	  else if (total_matches >= query->max_matches)
	       break;

	  prodinfo = get_product_root(var_name(v));
 	  /*hzdebug("prodinfo=%p;", prodinfo);*/
	  if (!prodinfo)
	       continue;


	  for (p = prodinfo; p; p = p->next) {
	       strncpy(mutableline, var_as_string(p), MY_MAX_STRING);
	       Hazel_search_line_from_products_dict(&data, p, mutableline);
 	       // hzdebug("data.key=\"%s\"; data.s=\"%s\"; data.f=%.2f;", data.key, data.s, data.f);

	       matched = match_line(&data, query->spec, debug);

 	       /*hzdebug("matched=%d;", matched);*/
	       if (matched == -1) {
		    /** dealbreaker: this product doesn't make it **/
		    loop_matched = 0;
		    break;
	       }

	       loop_matched += matched;
	  }

/* 	  if ((loop_matched > 0) 
	      && !maybe_exclude_match(NULL, query->spec, prodinfo)) {  */

 	  if (loop_matched > 0) {

/* 	       hzdebug("adding %s with score %d", var_name(v), loop_matched); */

	       total_matches++;

	       list_append(query->skuids,
			   create_value(TYPE_STR, my_strdup(var_name(v))));
	       list_append(query->rankings,
			   create_value(TYPE_INT, loop_matched));
	  }

	  loop_matched = 0;
	  clear_found_switches(query->spec);
     }

     /** not sure what's appropriate for file_mark in this case **/
     query->file_mark  = -1;
     query->total_matches = total_matches;

     return total_matches;
}

/* do a search of products based on a search query */
int doSearch(SearchQuery *query, bool_t check_key) {
        int    totalMatches = 0;
        Var   *parms;
        
        /* JFS 2008-06-10 we can't assume that
         * there is a products.txt file in the case
         * that there is a MySQL DB setup. Therefore
         * this function should call doSearch_db() 
         * or doSearch_fp(). */

        parms = create_var(NULL, "QUERY", create_value(TYPE_VOID, query), NULL);
        if (poll_plugins("plugin_search", parms) == PLUGIN_HANDLED)
                totalMatches = doSearch_db(parms, check_key);
        else
                totalMatches = doSearch_fp(query, check_key);

        nuke_var(parms);
        return totalMatches;
}

int doSearch_fp(SearchQuery *query, bool_t check_key)
{
     int         total_matches = 0, found = 0, loop_matched = 0;
     int         matched = 0, fcount = 0, debug = 0;
     size_t      file_mark = 0, last_record = 0, pre_mark = 0;
     SearchLine  data;
     char        currentSKUID[MAX_SKU_LEN+1], *fields=NULL, *fn=NULL;
     FILE       *fp;

     /** H4 always includes the search key, so let's take this chance **/
     /** to eliminate an ugly cgidie **/
/*      if (check_key && !verify_search_key(NULL)) */
/* 	  cgidie("This catalog does not have a valid search key."); */

     if ((fp = fopen_delayed(get_products_file_pathname_readonly(), "r", 50)) == NULL)
          return -1;

     fields    = stralloc(MY_MAX_STRING);
     fields[0] = MY_NULL_CHAR;

/*     debug_search_spec(query->spec); */

     while (1) {
	  if (total_matches >= query->hard_max)
	       break; /* absolute maximum matches--stop now! */
	  else if (query->get_all_matches)
	       ;
	  else if (total_matches >= query->max_matches)
	       break;

	  file_mark = ftell(fp);

	  found = get_search_line(fp, &data, query->word_search);

	  if (!found)
	       continue;

	  if (found == SEARCHLINE_NOMATCH_EOF)
	       break;

	  if (((fcount % 10) == 0) &&
	      (strlen(fields) > (MY_MAX_STRING - (MAX_PRODUCT_KEY_LEN * 2)))){

	       /* +NOSUCHFIELD matches may succeed for this item */
	       hzerror("warning! resetting search field table.");
	       fields[0] = MY_NULL_CHAR;
	       fcount    = 0;
	  }

/* 	debug = strsame(currentSKUID, "VL01_CEN_9224"); */

	  if (*data.key) {
	       fcount++;
	       strcat(fields, data.key);
	       strcat(fields, ";");
	  }

	  if (found == SEARCHLINE_MATCH_SKUID) {
	       /* Here we check to make sure an old SKUID isn't excluded as */
	       /* a match because of missing fields required by the search. */
               /* UPDATE 2006-04-10 meb: No exclude check done anymore.     */
               /*        -- see commented out maybe_exclude_match()         */

  	       /* hzdebug("skuid=%s; loop_matched=%d; fields=%s;", currentSKUID, loop_matched, fields); */

	       if ((loop_matched > 0) && currentSKUID[0]) {
/*		   && !maybe_exclude_match(fields, query->spec, NULL) */

		    total_matches++;

		    list_append(query->skuids,
				create_value(TYPE_STR,
					     my_strdup(currentSKUID)));
		    list_append(query->rankings,
				create_value(TYPE_INT, loop_matched));

		    if (total_matches <= query->max_matches) {
			 Var  *foo;

			 /* Quickly grab the product info so we don't */
			 /* need to re-scan the products file later! */
			 pre_mark = ftell(fp);
			 fseek(fp, last_record, SEEK_SET);
			 foo = get_product_fp(fp);
			 fseek(fp, pre_mark, SEEK_SET);
		    }
	       }

	       loop_matched = matched = 0;
	       last_record  = file_mark;

	       strcpy(fields, "SKUID;");
	       fcount = 0;

	       strncpy(currentSKUID, trim_ws(data.s), MAX_SKU_LEN);
	       clear_found_switches(query->spec);
	  }

	  if (matched != -1) {
	       matched = match_line(&data, query->spec, debug);
               /* hzdebug("(after match_line) skuid=%s; fields=%s; matched=%d", currentSKUID, fields, matched); */
          }

	  if (matched > -1)
	       loop_matched += matched;
	  else
	       loop_matched = 0;

	  if (found == SEARCHLINE_MATCH_EOF)
	       break;
     }

     if ((total_matches < query->max_matches)
	 && (loop_matched > 0)
	 && currentSKUID[0]) {
/*	 && !maybe_exclude_match(fields, query->spec, NULL) */

	  total_matches++;

	  list_append(query->skuids, create_value(TYPE_STR, my_strdup(currentSKUID)));
	  list_append(query->rankings, create_value(TYPE_INT, loop_matched));
     }

     my_free(fields);

     query->file_mark     = file_mark;
     query->total_matches = total_matches;

     fclose(fp);

     return total_matches;
}

/* do a search of the database
 * 
 * return the number of results or -1 if error
 */
int doSearch_db(Var *parms, bool_t check_key)
{
        SearchQuery *query;

        /** H4 always includes the search key, so let's take this chance **/
        /** to eliminate an ugly cgidie **/
        /*if (check_key && !verify_search_key(NULL)) */
        /*       cgidie("This catalog does not have a valid search key."); */

        query = get_var_as_void(parms, "QUERY");
        if (!query)
                return -1;

        if (get_var_as_boolean(DICT_CONFIG, "DB_SEARCH_RESCORE")) {
                Var *tempmatches;

                /** This is a sad, inefficient way of doing it. **/
                /** Re-using the query is probably bad. **/
                hzdebug("rescoring database search");

                tempmatches = new_var(NULL);
                Hazel_skuids_and_ranks_into_dict(query->skuids, query->rankings,
                				0, query->total_matches,
                				tempmatches);
                fill_products(tempmatches);
                Hazel_reset_SearchQuery_results(query);
                Hazel_search_products_dict(tempmatches, query);
                nuke_var(tempmatches);
        }

        return query->total_matches;
}

short get_search_line(FILE *fp, SearchLine *data, bool_t word_search)
{
     register int    c, slashed = 0, notnum = 0;
     static char     key[MAX_PRODUCT_KEY_LEN+1], val[MAX_PRODUCT_VAL_LEN+1];
     char           *ptr = NULL, *gotkey = NULL, *gotval = NULL;
     char           *SKUID_ref = "SKUID", *SKUID;
     size_t          idx = 0;
     short           result = 0;

     /*  get_search_line(*fp, *result, word_search)

     Read a line from an open file (assumed to be the products file),
     ignoring comments (#), stripping all but alphanumerics and periods,
     converting to uppercase, and separating it into a key:val pair.

     (If word_search is true, or if the line describes an SKUID, 
     no characters are stripped.)

     If the value consists entirely of digits and no more than one period,
     then save as an integer, stripping off the decimal part..  Otherwise,
     save it as a string.

     Return values:

     -1 -- EOF, stop reading.  (no match)
     0 -- No colon, no pair.
     1 -- EOF, stop reading.  (match)
     2 -- Found pair, value may be empty.
     3 -- Found SKUID.

     */

     key[0] = val[0] = 0;

     SKUID = SKUID_ref;

     ptr = key;
     idx = 0;

     while ((c = getc(fp)) != EOF) {

	  if (ptr == val) {
	       if (my_iseol(c) || ((c == '#') && !slashed)
		   || (idx >= MAX_PRODUCT_VAL_LEN)) {
		    /* We've either reached the end of the line, hit an */
		    /* unescaped comment character, or exhausted the    */
		    /* allocated value space. */

		    ptr[idx] = 0;
		    gotval   = ptr;
		    result   = 1;

		    break;
	       }
	       else if (isalpha(c)) {
		    /* Catch alphabetical characters, UPPERCASE and add. */
		    ptr[idx++] = toupper(c);

		    /* It isn't alphanumeric, so it isn't a number. */
		    notnum = 1;
	       }
	       else if (isdigit(c) || (c == '.')) {
		    /* Catch digit characters and the period (for possible */
		    /* dollar values. */
		    ptr[idx++] = c;
	       }
	       else if (word_search) {
		    /* In the case of a word search, we want to keep every */
		    /* character (except leading whitespace), just in case */
		    /* its a word delimiter for a string we want. */

		    if (idx || !isspace(c)) {
			      ptr[idx++] = c;
		    }

		    /* It isn't alphanumeric, so it isn't a number. */
		    notnum = 1;
	       }
	       else if (!isspace(c)) {
		    /* It isn't alphanumeric, so it isn't a number. */
		    notnum = 1;
	       }

	       slashed = (c == '\\');
	  }
	  else {
	       if (my_iseol(c) || (c == '#')
		   || (idx >= MAX_PRODUCT_KEY_LEN)) {
		    /* There's nothing more to see on this line. */

		    result = 0;
		    break;
	       }
	       else if (isalnum(c) || (c == '_') || (c == '-')) {
		    /* Only letters, numbers, underscores and dashes are */
		    /* significant in the key. Whitespace and all other */
		    /* characters are ignored */

		    ptr[idx] = toupper(c);

		    if ((ptr[idx] == *SKUID) && (!idx || (SKUID != SKUID_ref))) {
			 /* Possibly increment our internal counter, checking */
			 /* for an SKUID value. */

			 SKUID++;
		    }

		    idx++;
	       }
	       else if (c == ':') {
		    /* We've reached the proper and logical end of the key. */

		    ptr[idx] = 0;
		    gotkey   = ptr;
		    ptr      = val;
		    idx      = 0;

		    /* SKUID values should always be searched verbatim. */
		    if (!*SKUID)
			 word_search = TRUE;
	       }
	  }
     }

     if (result) {
	  data->key = gotkey;

	  /* Set SKUID value (even if it's empty) to avoid an unitialized */
	  /* val.s pointer. The SKUID is always a string. */
	  if (!(*SKUID)) {
	       data->type  = TYPE_STR;
	       data->s     = trimr_ws(gotval);
	       data->f     = atof(data->s);
	  }
	  else if (!*gotval) {
	       data->type  = TYPE_NULL;
	       data->s     = NULL;
	       data->f     = 0;
	  }
	  else if (!notnum && is_numeric(gotval)) {
	       data->type  = TYPE_F;
	       data->s     = trimr_ws(gotval);
	       data->f     = atof(data->s);
	  }
	  else {
	       data->type  = TYPE_STR;
	       data->s     = trimr_ws(gotval);
	       data->f     = 0;
	  }
     }
     else {
	  data->key  = "";
	  data->type = TYPE_NULL;
	  data->s    = NULL;
	  data->f    = 0;
     }

     /* If we didn't reach the end of the line (ie. we hit a comment or */
     /* the maximum allowed value length), then slurp in the rest of the */
     /* line and discard. */
     if ((c != EOF) && !my_iseol(c)) {
	  char   *fgets_test = NULL;
	  char    buffer[MAX_PRODUCT_FILE_LINE_LEN+1];

	  fgets_test = my_fgets(buffer, MAX_PRODUCT_FILE_LINE_LEN, fp);
	  if ((fgets_test == NULL) || feof(fp))
	       c = EOF;
     }

     /* Return the proper result code. */
     if (c == EOF)
	  return result ? SEARCHLINE_MATCH_EOF   : SEARCHLINE_NOMATCH_EOF;
     else if (*SKUID)
	  return result ? SEARCHLINE_MATCH       : SEARCHLINE_NOMATCH;
     else
	  return result ? SEARCHLINE_MATCH_SKUID : SEARCHLINE_NOMATCH;
}


int  search_key_rank_value(const char *key)
{
     char  *confkey;
     int    rank;

     /** This should return a 1+ value for the given products file key,
	 indicating how much a hit on that field is "worth" in a search.
     */

     confkey = dupsprintf("SEARCH_WEIGHT_%s", key);
     rank = get_var_as_integer(DICT_CONFIG, confkey, 1);
     my_free(confkey);

     return rank;
}

/* 2006-04-10 meb -- this function is not used anymore.  SEARCH_LOGIC_PARAND deprecated.
bool_t parand_failed(SearchSpec *ss)
{
     SearchWord   *word;
     Var          *v;

     if (!ss->first || !ss->parand_words->next)
	  return FALSE;

     for (word = ss->first; word; word = word->next) {
	  if (word->logic != SEARCH_LOGIC_PARAND)
	       continue;

	  if (word->found)
	       set_var(ss->parand_words, word->s, TYPE_INT, 1);
     }

     for (v = ss->parand_words->next; v; v = v->next) {
	  if (!var_as_boolean(v))
	       return TRUE;
     }

     return FALSE;
}
**/

void clear_found_switches(SearchSpec *ss)
{
     SearchWord   *word;
     Var          *v;

     if (ss->first)
	  for (word = ss->first; word->next; word = word->next)
	       word->found = 0;

     for (v = ss->parand_words->next; v; v = v->next)
	  var_value_set(v, TYPE_NULL);
}

void append_search_word(SearchSpec *ss, SearchWord *sw)
{
     SearchWord   *word;

     if (ss->first) {
	  for (word = ss->first; word->next; word = word->next)
              ;
	  word->next = sw;
     }
     else
	  ss->first = sw;
}


/* 2006-04-10 meb -- this function is not used anymore.  we never want to exclude an SKUID 
 *                   simply because a match did not occur across ALL SEARCH_SPEC fields.
 *                   match_line() has been rewritten to assume "OR" across fields.  That is,
 *                   we only need to find a match in ONE of the fields for a successful
 *                   match.  Assuming "AND" proved to be too restrictive.
bool_t maybe_exclude_match(char *fields, SearchSpec *spec, Var *prodinfo)
{
     SearchWord *word;

     ** Return true if the product being processed fails some check
	 which would have allowed it to be a match.  This involves either
	 checking the SearchSpec accounting for multiple hits across
	 fields, or that a required key has been encountered.

	 If prodinfo is non-NULL, assume we're searching a product
	 dictionary and not the products file itself.  If prodinfo
	 is NULL, then fields better damned well not be, or you're
	 going to get a segfault.
     **


     if (parand_failed(spec))
	  return TRUE;

     for (word = spec->first; word; word = word->next) {
	  if (word->logic != SEARCH_LOGIC_AND)
	       continue;
	  else if (prodinfo) {
	       if (!var_exists(prodinfo, word->key))
		    return TRUE;
	  }
	  else if (!striword(fields, word->key))
	       return TRUE;
     }

     return FALSE;
}
***/


short match_line(SearchLine *line, SearchSpec *spec, int debug)
{
     SearchWord     *word;
     int             result = 0, matches = 0;

     for (word = spec->first; word; word = word->next, result = 0) {

          word->found = 0;
	
	  if (strcmp(line->key, word->key))
	       continue;

	  switch (word->comp) {

	  case SEARCH_COMP_GT:
	       result = line->f > word->f;
	       break;
	  case SEARCH_COMP_LT:
	       result = line->f < word->f;
	       break;
	  case SEARCH_COMP_EQUALS:
	       if (line->type == TYPE_F)
		    result = line->f == word->f;
	       else
		    result = line->s && word->s && strsame(line->s, word->s) && 1;
	       break;
	  case SEARCH_COMP_CONTAINS:
	       result = line->s && word->s && strstr(line->s,  word->s) && 1;
	       break;
	  case SEARCH_COMP_WORD:
	       result = line->s && word->s && strword(line->s, word->s) && 1;
	       break;
	  case SEARCH_COMP_WORDBEG:
	       result = line->s && word->s && strwordbeg(line->s, word->s) && 1;
	       break;
	  case SEARCH_COMP_WORDEND:
	       result = line->s && word->s && strwordend(line->s, word->s) && 1;
	       break;
	  case SEARCH_COMP_STRBEG:
	       result = line->s && word->s && strbeg(line->s, word->s) && 1;
	       break;
	  case SEARCH_COMP_STREND:
	       result = line->s && word->s && my_strend(line->s, word->s) && 1;
	       break;
	  default:
	       result = 0;

	  }

	  switch (word->logic) {
	  case SEARCH_LOGIC_NOT:
	       if (result)
		    return -1;
	       break;
	  case SEARCH_LOGIC_AND:
	       if (!result) { 
                    if (spec->nonsearch_loop)
                         return -1;     /* 2006-05-11 (meb) returning -1 here will exit the entire search (QUERY_LOOP) */
                    else 
		         break;         /* 2006-05-11 (meb) continue to look for matches within this query (SEARCH engine action)*/
               }

               word->found = 1;
	  case SEARCH_LOGIC_PARAND:
	       if (!result)
		    break;

	       word->found = 1;
	  default:
	       matches += (result * word->rankval);
	  }

     }

     /* this 'for loop'  is for debugging only
     int c = 0;
     for (word = spec->first; word; word = word->next) {

          ++c;
          hzdebug("cnt: [%d] line-key [%s] line-s [%s] ::: word-key [%s]  word-s [%s]  word-found [%d]", c, line->key, line->s,
                  word->key, word->s, word->found);

     }
     */

     /* 2006-04-06 (meb): instead of exiting when SEARCH_LOGIC_AND fails for a particular search term, we now loop
                          through ALL THE SEARCH TERMS to determine if they all matched or not.  If a search term 
                          did not match, we return '0' (instead of -1) because we want to continue searching for our
                          terms on successive fields within the products table

        2006-05-12 (meb): The above now only applies if the SearchSpec is the result of a search engine search.
                          A QUERY_LOOP or other static loop may return with -1 if SEACH_LOGIC_AND fails
                          (determined by nonsearch_loop inside the SearchSpec).
                                                                                                                  */

     for (word = spec->first; word; word = word->next) {

          if (strcmp(line->key, word->key))
               continue;

          if((word->found == 0) && (word->logic == SEARCH_LOGIC_AND))
               return 0;
     }

     return matches;
}

/********************************************************************/
/***** Constructors/Destructors *************************************/
/********************************************************************/

SearchWord *new_SearchWord(const char *key, char logic, char comp)
{
     SearchWord *sw;

     sw = my_malloc(sizeof(SearchWord));

     sw->key     = my_strdup(key);
     sw->rankval = search_key_rank_value(key);

     sw->type = TYPE_NULL;
     sw->s    = NULL;
     sw->f    = 0;

     sw->comp  = comp;
     sw->logic = logic;

     sw->found = 0;

     sw->next = NULL;

     return sw;
}

void free_SearchWord(SearchWord *sw)
{

     my_free(sw->key);

     if (sw->s)
	  my_free(sw->s);

     my_free(sw);
}


SearchSpec *new_SearchSpec(bool_t nonsearch_loop)
{
     SearchSpec  *ss;

     ss = my_malloc(sizeof(SearchSpec));

     ss->first        = NULL;
     ss->parand_words = new_var(NULL);
     ss->nonsearch_loop = nonsearch_loop;

     return ss;
}

void free_SearchSpec(SearchSpec *ss)
{
     SearchWord  *sw, *next_sw;

     nuke_var(ss->parand_words);

     for (sw = ss->first; sw; sw = next_sw) {
	  next_sw = sw->next;
	  free_SearchWord(sw);
     }

     my_free(ss);
}


void Hazel_reset_SearchQuery_results(SearchQuery *sq)
{

     /** Reset the results for this query, priming it for another search. **/

     if (sq->skuids)
	  free_list(sq->skuids);
     sq->skuids = new_list(1);

     if (sq->rankings)
	  free_list(sq->rankings);
     sq->rankings = new_list(1);

     sq->total_matches = 0;
     sq->file_mark     = 0;

     return;
}

SearchQuery *new_SearchQuery(const char *query, int max_matches, bool_t spellcheck, bool_t nonsearch_loop)
{
     SearchQuery   *sq;
     SearchSpec    *ss;

     ss = create_SearchSpec(query, spellcheck, nonsearch_loop);
     if (!ss)
	  return NULL;

     sq = my_malloc(sizeof(SearchQuery));

     sq->spec = ss;

     if (strpbrk(query, SEARCH_WORD_COMP_CHARS)) {
	  sq->word_search = TRUE;
     }
     else
	  sq->word_search = FALSE;


     if (max_matches < 0) {
	  max_matches = -max_matches;
	  sq->get_all_matches = TRUE;
     }
     else {
	  sq->get_all_matches = FALSE;
     }

     sq->max_matches = max_matches ? max_matches : DEFAULT_SEARCH_MAXHITS;
     sq->hard_max    = get_var_as_integer(DICT_CONFIG, "SEARCH_MOST_MATCHES",
					  10000);
     
     sq->skuids = sq->rankings = NULL;
     Hazel_reset_SearchQuery_results(sq);

     return sq;
}


void free_SearchQuery(SearchQuery *query)
{
     if (query->skuids)
	  free_list(query->skuids);
     if (query->rankings)
	  free_list(query->rankings);

     free_SearchSpec(query->spec);

     my_free(query);
}






/**********************************************************************/
/***** Search Term Substitutions **************************************/
/**********************************************************************/

char *preprocess_search_term(const char *word)
{
     Var   *rules, *v;
     char  *failed, *workingword, *search, *replace, *subbed;

     /** Return a version of the given search word after processing
	 it to (eg.) de-pluralize, correct common misspellings, etc.
     **/

     rules = load_search_term_subs();
     if (!rules)
	  return NULL;

     workingword = my_strdup(word);

     for (v = rules->next; v; v = v->next) {
	  failed = Hazel_regex_comp(workingword, var_name(v));
	  if (failed) {
/* 	       hzdebug("\"%s\" doesn't match \"%s\";", */
/* 		       workingword, var_name(v)); */
	       continue;
	  }

	  search  = hzmlsub("%HZV_RE0");
	  replace = hzmlsub(var_as_string(v));

/* 	  hzdebug("replacing \"%s\" with \"%s\" in \"%s\";;", */
/* 		  search, replace, workingword); */

	  subbed = strsub(workingword, search, replace);
	  my_free(workingword);
	  workingword = subbed;
     }

     nuke_var(rules);
     return workingword;
}


Var *load_search_term_subs(void)
{
     FILE      *fp;
     char      *fn, buffer[MY_MAX_STRING + 1];
     char       delimiter, delimistring[3] = "/";
     ColonBlow  f;
     Var       *rules = NULL;

     fn = get_rules_pathname("search_term.rules");
     fp = fopen(fn, "r");
     my_free(fn);

     if (!fp)
	  return NULL;

     rules = new_var("[Search Term Substitution Rules]");

     while (my_fgets(buffer, MY_MAX_STRING, fp)) {
	  if (buffer[0] != 's')
	       continue;

	  delimiter = buffer[1];
	  if (!delimiter)
	       continue;

	  *delimistring = delimiter;

	  if (explode_colon(delimistring, '#', buffer+2, &f))
	       continue;

	  set_var(rules, f.key, TYPE_STR, my_strdup(f.val));
     }

     fclose(fp);

     return rules;
}

char *canonical_search_spec_string(SearchQuery *query)
{
     SearchWord *word;
     Stream     *s;

     /** From the given search query, construct the fully qualified
	 search spec string Hazel used when performing the search.
     **/

     s = new_stream(0);

     for (word = query->spec->first; word; word = word->next)
	  stream_printf(s, "%c%s%c%s ",
			word->logic, word->key, word->comp, word->s);

     return empty_stream(s);
}


char *canonical_search_spec_words_string(SearchQuery *query)
{
     SearchWord *word;
     Stream     *s;
     Var        *words;

     /** From the given search query, construct the fully qualified
	 search spec string Hazel used when performing the search.
     **/

     words = new_var(NULL);
     s = new_stream(0);

     for (word = query->spec->first; word; word = word->next) {
	  if (var_exists(words, word->s))
	       continue;

	  set_var(words, word->s, TYPE_NULL);
	  stream_printf(s, "%s ",word->s);
     }

     nuke_var(words);
     return empty_stream(s);
}

/**********************************************************************/
/***** Result Ranking Routines ****************************************/
/**********************************************************************/

int search_sort_matching_skuids(SearchQuery *query, const char *sortfield)
{
     int   i;
     char *tmp_str, *sfcopy;
     Var  *sortedmatches;
     int   ascending = 0;
     List  *slskuid, *slranks;
     Value *v;
     Var   *each;

     /** Sort the matching products in `query' by their `sortfield'. **/

     tmp_str = (char *)sortfield;
     if (*tmp_str == '+') {
	  ascending = 1;
	  tmp_str++;
     }
     else if (*tmp_str == '-') {
	  ascending = 0;
	  tmp_str++;
     }
     else {
	  ascending = 1;
     }

     if (!*tmp_str)
	  return 0;

     slskuid = query->skuids;
     slranks = query->rankings;

     sortedmatches = new_var(NULL);

     for (i = 0; (v = list_fetch(slskuid, i)); i++)
	  set_var(sortedmatches, value_as_string(v), TYPE_INT,
		  value_as_integer(list_fetch(slranks, i), 0));

     sfcopy = UPPERCASE(my_strdup(tmp_str));
     sort_products(sortedmatches, sfcopy, ascending);
     my_free(sfcopy);

     slskuid = new_list(i);
     slranks = new_list(i);

     for (each = sortedmatches->next; each; each = each->next) {
	  list_append(slskuid, create_value(TYPE_STR,
					    my_strdup(var_name(each))));
	  list_append(slranks, create_value(TYPE_INT,
					    var_as_integer(each, 0)));
     }

     free_list(query->skuids);
     free_list(query->rankings);

     query->skuids = slskuid;
     query->rankings = slranks;

     return 1;
}

int search_post_process_matching_skuids(SearchQuery *query, int ascending)
{
     int         i, j, k;
     size_t      length = 0;
     Value     **varray, **vsorted, *v;
     List       *skuids, *rankings, *new_skuids, *new_rankings;
     int        *array, *sorted;
     char       *vstr;

     skuids = query->skuids;
     rankings = query->rankings;

     if (!get_var_as_boolean(DICT_CONFIG, "DISABLE_SEARCH_RANKING")) {
	  hzdebug("post-process sorting/ranking by score");

	  length = Hazel_list_length(skuids);
	  if (!length)
	       return 0;

	  array  = my_malloc(sizeof(int) * length);
	  varray = my_malloc(sizeof(Value *) * length);

	  sorted  = my_malloc(sizeof(int) * length);
	  vsorted = my_malloc(sizeof(Value *) * length);

	  for (i = 0; (v = list_fetch(rankings, i)); i++) {
	       array[i] = value_as_integer(v, -1);
	       varray[i] = list_fetch(skuids, i);
	       sorted[i] = -1;
	       vsorted[i] = NULL;
	  }


	  for (i = 0; i < length; i++) {
	       for (j = 0; j < length; j++) {
		    if (sorted[j] == -1) {

			 sorted[j] = array[i];
			 vsorted[j] = varray[i];
			 break;
		    }
		    else if (ascending ? (array[i] <= sorted[j]) : (array[i] > sorted[j])) {

			 for (k = length-2; k >= j; k--) {
			      sorted[k+1] = sorted[k];
			      vsorted[k+1] = vsorted[k];
			 }

			 sorted[j] = array[i];
			 vsorted[j] = varray[i];

			 break;
		    }
	       }
	  }

	  new_skuids   = new_list(length);
	  new_rankings = new_list(length);

	  for (i = 0; i < length; i++) {
	       vstr = value_as_string(vsorted[i]);


	       list_append(new_skuids,   create_value(TYPE_STR, my_strdup(vstr)));
	       list_append(new_rankings, create_value(TYPE_INT, sorted[i]));
	  }

	  my_free(array);
	  my_free(varray);
	  my_free(sorted);
	  my_free(vsorted);

	  free_list(query->skuids);
	  free_list(query->rankings);

	  query->skuids = new_skuids;
	  query->rankings = new_rankings;
     }

     return length;
}

void populate_matches_dictionary(List *skuids, List *ranks, int start, int end)
{
     Hazel_skuids_and_ranks_into_dict(skuids, ranks, start, end, DICT_MATCHES);
}

void Hazel_skuids_and_ranks_into_dict(List *skuids, List *ranks, int start, int end, Var *whereto) {
     int      i;
     Value   *v;

     for (i = start; (i <= end) && (v = list_fetch(skuids, i)); i++) {
/* 	  hzdebug("populating %s with score %d", value_as_string(v), value_as_integer(list_fetch(ranks, i), 0)); */
	  set_var(whereto, value_as_string(v), TYPE_INT,
		  value_as_integer(list_fetch(ranks, i), 0));
     }
}

/**************************************************************************/
/***** actionSearch housekeeping ******************************************/
/**************************************************************************/

void reset_search_tokens(void)
{
     set_dict_shopper_safe("SEARCH_HISTORY_SPEC",   TYPE_STR, my_strdup(""));
     set_dict_shopper_safe("SEARCH_HISTORY_SKUIDS", TYPE_STR, my_strdup(""));
     set_dict_shopper_safe("SEARCH_HISTORY_PAGE",   TYPE_INT, 0);

     set_dict_shopper_safe("SEARCH_HISTORY_TOTAL",       TYPE_INT, 0);
     set_dict_shopper_safe("SEARCH_HISTORY_TOTAL_PAGES", TYPE_INT, 0);

     set_var(DICT_HAZEL, "SEARCH_PAGE_MATCHES",  TYPE_INT, 0);
     set_var(DICT_HAZEL, "SEARCH_PAGE_RANGE_LO", TYPE_INT, 0);
     set_var(DICT_HAZEL, "MATCHES_LOOP_COUNT",   TYPE_INT, 0);
     set_var(DICT_HAZEL, "SEARCH_PAGE_RANGE_HI", TYPE_INT, 0);

     set_var(DICT_HAZEL, "SEARCH_MORE",       TYPE_INT, 0);
     set_var(DICT_HAZEL, "SEARCH_MORE_PAGES", TYPE_STR, my_strdup("no more"));

     set_var(DICT_HAZEL, "SEARCH_PREV",       TYPE_INT, 0);
     set_var(DICT_HAZEL, "SEARCH_PREV_PAGES", TYPE_STR, my_strdup("zero"));
}

int determine_search_mode(const char *custom)
{
     char  *tmp_str;
     int    search_mode = SEARCH_MODE_NEW;

     tmp_str = (char *)custom;
     if (*tmp_str) {
	  if (strisame(tmp_str, "NEXT"))
	       search_mode = SEARCH_MODE_NEXT;
	  else if (stribeg(tmp_str, "PREV"))
	       search_mode = SEARCH_MODE_PREV;
	  else if (strisame(tmp_str, "AGAIN"))
	       search_mode = SEARCH_MODE_AGAIN;
	  else if (strisame(tmp_str, "GOTO")) {
	       search_mode = SEARCH_MODE_AGAIN;
	  }
	  else if (strisame(tmp_str, "MAX"))
	       search_mode = SEARCH_MODE_MAX;
     }
     else
	  search_mode = SEARCH_MODE_NEW;

     return search_mode;
}

char *default_search_fields(const char *custom)
{
     char  *tmp_str, *def_field;

     tmp_str = (char *)custom;
     if (!(*tmp_str))
	  tmp_str = get_var_as_string(DICT_CONFIG, "DEFAULT_SEARCH_FIELD");

     if (*tmp_str)
	  def_field = UPPERCASE(tmp_str);  /* can't hurt to uppercase it */
     else
	  def_field = "NAME";  /* use NAME */

     return def_field;
}

char default_search_logic(const char *custom)
{
     char  *tmp_str, def_logic;

     tmp_str = (char *)custom;
     if (!(*tmp_str))
	  tmp_str = get_var_as_string(DICT_CONFIG, "DEFAULT_SEARCH_LOGIC");

     if (!(*tmp_str))
	  def_logic = SEARCH_LOGIC_OR;
     else if (strsame(tmp_str, "AND"))
	  def_logic = SEARCH_LOGIC_AND;
     else if (strsame(tmp_str, "OR"))
	  def_logic = SEARCH_LOGIC_OR;
     else if (strsame(tmp_str, "NOT"))
	  def_logic = SEARCH_LOGIC_NOT;
     else if (strchr(SEARCH_LOGIC_CHARS, *tmp_str) != NULL)
	  def_logic = *tmp_str;
     else
	  def_logic = SEARCH_LOGIC_OR;

     return def_logic;
}

char default_search_comp(const char *custom)
{
     char  *tmp_str, def_comp;

     tmp_str = (char *)custom;
     if (!(*tmp_str))
	  tmp_str = get_var_as_string(DICT_CONFIG, "DEFAULT_SEARCH_COMP");

     if (!(*tmp_str))
	  def_comp = SEARCH_COMP_CONTAINS;
     else if (strsame(tmp_str, "EQUALS"))
	  def_comp = SEARCH_COMP_EQUALS;
     else if (strsame(tmp_str, "CONTAINS"))
	  def_comp = SEARCH_COMP_CONTAINS;
     else if (strsame(tmp_str, "WORD"))
	  def_comp = SEARCH_COMP_WORD;
     else if (strsame(tmp_str, "WORDBEG"))
	  def_comp = SEARCH_COMP_WORDBEG;
     else if (strsame(tmp_str, "WORDEND"))
	  def_comp = SEARCH_COMP_WORDEND;
     else if (strsame(tmp_str, "STRBEG"))
	  def_comp = SEARCH_COMP_STRBEG;
     else if (strsame(tmp_str, "STREND"))
	  def_comp = SEARCH_COMP_STREND;
     else if (strsame(tmp_str, "GT"))
	  def_comp = SEARCH_COMP_GT;
     else if (strsame(tmp_str, "LT"))
	  def_comp = SEARCH_COMP_LT;
     else if (strchr(SEARCH_COMP_CHARS, *tmp_str) != NULL)
	  def_comp = *tmp_str;
     else
	  def_comp = SEARCH_COMP_CONTAINS;

     return def_comp;
}

void save_search_results(SearchQuery *query, int maxhits, const char *spec, int mode, int page)
{
     int total_matches, more_pages = 0;
     int current_page = 0, current_lo = 0, current_hi = 0, total_pages = 0;

     total_matches = query->total_matches;
     if (!total_matches) {
	  reset_search_tokens();
	  return;
     }
     
     if (total_matches % maxhits)
	  total_pages = (total_matches / maxhits) + 1;
     else
	  total_pages = (total_matches / maxhits);

     current_page = page+1;

     current_lo = (page * maxhits) + 1;
     if (current_page == total_pages)
	  current_hi = total_matches;
     else
	  current_hi = current_lo + (maxhits - 1);

     set_dict_shopper_safe("SEARCH_HISTORY_SPEC", TYPE_STR, my_strdup(spec));
     set_dict_shopper_safe("SEARCH_HISTORY_PAGE", TYPE_INT, current_page);

     if (mode == SEARCH_MODE_NEW) {
	  save_historical_query(query->skuids, query->rankings);
	  set_dict_shopper_safe("SEARCH_HISTORY_TOTAL", TYPE_INT, total_matches);
     }

     set_var(DICT_HAZEL, "SEARCH_PREV", TYPE_STR, dupsprintf("%d", page));
     set_var(DICT_HAZEL, "SEARCH_PREV_PAGES", TYPE_STR,
	     page ? dupsprintf("%d", page) : my_strdup("zero"));

     set_var(DICT_HAZEL, "SEARCH_PAGE_MATCHES", TYPE_INT, min(total_matches, maxhits));
     set_var(DICT_HAZEL, "SEARCH_PAGE_RANGE_HI", TYPE_INT, current_hi);
     set_var(DICT_HAZEL, "SEARCH_PAGE_RANGE_LO", TYPE_INT, current_lo);
     set_var(DICT_HAZEL, "MATCHES_LOOP_COUNT", TYPE_INT, current_lo);

     set_dict_shopper_safe("SEARCH_HISTORY_TOTAL_PAGES", TYPE_INT, total_pages);

     more_pages = total_pages - current_page;

     set_var(DICT_HAZEL, "SEARCH_MORE", TYPE_INT, more_pages);

     if (more_pages)
	  set_var(DICT_HAZEL, "SEARCH_MORE_PAGES", TYPE_STR,
		  dupsprintf("%d more", more_pages));
     else
	  set_var(DICT_HAZEL, "SEARCH_MORE_PAGES", TYPE_STR, my_strdup("no more"));
}

/**************************************************************************/
/***** Hazel-Truth Comparisons, Other HZML ********************************/
/**************************************************************************/

int search_comp(char *string, char *spec)
{
     char            *parsed_spec, *def_field = "x", *now_subject, *p, *r;
     char             def_logic = SEARCH_LOGIC_OR, now_logic;
     char             def_comp  = SEARCH_COMP_CONTAINS, now_comp;
     SearchSpec      *search_spec = NULL;
     SearchLine       data;
     int              result, needspace = 0;
     Text            *tmp_field_words;
     TextString      *ws;
     Stream          *s;

     now_logic  = def_logic;
     now_comp   = def_comp;

     s = new_stream(strlen(spec));

     tmp_field_words = get_spec_words(spec);
     for (ws = tmp_field_words->first; ws != NULL; ws = ws->next) {
	  p = ws->v;

	  if ((r = strchr(SEARCH_LOGIC_CHARS, *p)))
	       now_logic = *p++;
	  else
	       now_logic = def_logic;

	  if ((r = strchr(SEARCH_COMP_CHARS, *p))) {
	       now_comp    = *p++;
	       now_subject = p;
	  }
	  else {
	       now_comp    = def_comp;
	       now_subject = p;
	  }

	  if (needspace++)
	       stream_add_string(s, " ");

	  stream_printf(s, "%c%s%c%s",
			now_logic, def_field, now_comp, now_subject);
     }

     free_text(tmp_field_words);

     parsed_spec = empty_stream(s);

     /*  hzerror("spec = \"%s\";", parsed_spec); */

     search_spec = create_SearchSpec(parsed_spec, FALSE, TRUE);
     my_free(parsed_spec);

     if (!search_spec)
	  return 0;

     p = UPPERCASE(my_strdup(string));

     data.key   = def_field;
     data.type  = TYPE_STR;
     data.s     = p;
     data.f     = atof(p);

     result = match_line(&data, search_spec, 0);

     /* hzerror("result = %d;", result); */

     my_free(p);
     free_SearchSpec(search_spec);

     return result > 0;
}

const char *find_common_matches_template(void)
{
     Var   *v, *proot;
     char  *mtemplate = "";

     /** If all matches have the same MTEMPLATE field, return it to be
	 used as the template for the match result.
     */

     if (DICT_MATCHES == NULL)
	  return "";

     for (v = DICT_MATCHES->next; v != NULL; v = v->next) {
	  proot = get_product_root(v->name);
	  if (proot == NULL)
	       return "";
	  else if (!*mtemplate) {
	       mtemplate = get_var_as_string(proot, "MTEMPLATE");
	       if (!*mtemplate)
		    return "";
	  }
	  else if (!strsame(mtemplate, get_var_as_string(proot, "MTEMPLATE")))
	       return "";
     }

     return mtemplate;
}

/**************************************************************************/
/***** Search History Mechanisms ******************************************/
/**************************************************************************/

char *get_search_history_fn(void)
{
     char    *udir, *cid, *fn;

     cid = (char *)get_client_id_string();
     if (!*cid)
	  return 0;

     udir = Hazel_get_users_path(NULL);
     fn = dupsprintf("%s/user%s.matches", udir, cid);
     my_free(udir);

     return fn;
}

int save_historical_query(List *skuids, List *ranks)
{
     Value   *v;
     int      i, longest = 0, l, total, r;
     char    *fn, SKUID[MAX_SKU_LEN+1];
     FILE    *fp;

     for (i = 0; (v = list_fetch(skuids, i)); i++)
	  if ((l = strlen(value_as_string(v))) > longest)
	       longest = l;

     /** Added this so that the rank for each match can be stored **/
     /** in the final position. **/
     longest += 3;

     if (longest > MAX_SKU_LEN) {
	  hzdebug("save_historical_query: MAX_SKU_LEN(%d) exceeded; saved query will contain truncated SKUID", MAX_SKU_LEN);
/* 	  return 0; */
     }

     total = i;

     fn = get_search_history_fn();
     if (!*fn)
	  hzerror("failed to determine search history filename");
     else if ((fp = fopen(fn, "wb"))) {

	  fwrite(&total,   sizeof(total), 1, fp);
	  fwrite(&longest, sizeof(longest), 1, fp);

	  for (i = 0; (v = list_fetch(skuids, i)); i++) {
	       strncpy(SKUID, value_as_string(v), MAX_SKU_LEN);
	       if (ranks) {

		    r = value_as_integer(list_fetch(ranks, i), 0);

		    SKUID[longest-1] = r;
	       }
	       fwrite(&SKUID, longest, 1, fp);
	  }

	  fclose(fp);
     }
     else
	  hzerror("failed to write search history file %s", fn);

     my_free(fn);
     return total;
}


int reload_historical_query(int first, int last)
{
     SearchQuery   *query = NULL;
     int            result = 0;

     if (first < 0)
	  first = 0;

     if (last < 0) 
	  last = INFINITE_SEARCH_MAXHITS;
     
     nuke_var(DICT_MATCHES);
     DICT_MATCHES = new_var(NULL);

     query = new_SearchQuery("+PRICE>1", last-1, FALSE, TRUE);
     if (query) {
	  result = load_historical_query(query, first);
	  free_SearchQuery(query);
     }

     return result;
}

int load_historical_query(SearchQuery *query, int start)
{
     int      longest = 0, total, max, r;
     char    *fn, SKUID[MAX_SKU_LEN+1];
     FILE    *fp;

     /** Load a saved matches file into the DICT_MATCHES dictionary
	 starting at the `start' SKUID match and ending after the
	 following query->max_matches'th SKUID.
     */

     fn = get_search_history_fn();
     if (!*fn)
	  hzerror("failed to determine search history filename");
     else if ((fp = fopen(fn, "rb"))) {

	  if (fread(&total, sizeof(total), 1, fp) != 1)
        total = 0;

	  query->total_matches = total;

	  if (fread(&longest, sizeof(longest), 1, fp) != 1)
        longest = 0;

	  if (fseek(fp, start * longest, SEEK_CUR))
	       hzerror("failed to skip to search history index in %s", fn);
	  else
	       for (total = 0, max = query->max_matches; (total < max)
			 && (fread(&SKUID, longest, 1, fp) == 1); total++) {

		    r = (int)SKUID[longest-1];

		    set_var(DICT_MATCHES, SKUID, TYPE_INT, r);
	       }

	  fclose(fp);
     }
     else
	  hzerror("failed to read search history file %s", fn);

     my_free(fn);
     return total;
}


/**************************************************************************/
/***** Aisle Routines *****************************************************/
/**************************************************************************/

/** Each product may belong to one or more "aisles" and may have a "shelf"
    rank for its prominence.  Within an aisle display, products will be
    sorted by their shelf number, lowest appearing first, such that items
    with a SHELF:1 will show up at the top of the aisle listing.
**/


Var *Hazel_aisle_set_global_dict(Var *new)
{
     /** Set the global DICT_AISLE dictionary to hold the current
	 page of matches.  Nuke any pre-existing value. **/

     if (DICT_AISLE)
	  nuke_var(DICT_AISLE);

     return DICT_AISLE = new;
}

int Hazel_aisle_cache_needs_update(const char *fn)
{

     /** Return true if the given aisle cache filename was written
	 prior to the last products file update. **/

     return fn_lastmod(fn) < fn_lastmod(get_products_file_pathname());
}

char *Hazel_aisle_cache_fn(const char *aislespec)
{
     char    *udir, *asp, *fn;

     if (!*aislespec)
	  return NULL;

     asp = UPPERCASE(my_strdup(aislespec));
     udir = Hazel_get_users_path(NULL);
     fn = dupsprintf("%s/%s.aisle", udir, asp);
     my_free(udir);
     my_free(asp);

     return fn;
}

int Hazel_determine_aisle_page_size(void)
{
     Var *tmpvar;

     tmpvar = get_var(DICT_SHOPPER, "AISLE_PAGE_SIZE");
     if (!tmpvar)
	  tmpvar = get_var(DICT_CONFIG, "DEFAULT_AISLE_PAGE_SIZE");

     return var_as_integer(tmpvar, 10);
}

int Hazel_determine_aisle_display_mode(const char *custom)
{
     char  *tmp_str;
     int    search_mode = AISLE_MODE_NEW;

     /** `custom' is usually a passed ACTION query value, and **/
     /** the mode is derived from its syntax, eg. AISLE_NEXT. **/
     /** We use the SEARCH macro definitions here, same types **/

/*      hzdebug("aisle mode string %s", custom); */
     tmp_str = (char *)custom;
     if (*tmp_str) {
	  if (strisame(tmp_str, "AISLE"))
	       search_mode = AISLE_MODE_NEW;
	  else if (stribeg(tmp_str, "AISLE_PREV"))
	       search_mode = AISLE_MODE_PREV;
	  else if (stribeg(tmp_str, "AISLE_NEXT"))
	       search_mode = AISLE_MODE_NEXT;
	  else if (stribeg(tmp_str, "AISLE_AGAIN"))
	       search_mode = AISLE_MODE_GOTO;
	  else if (stribeg(tmp_str, "AISLE_GOTO")) {
	       search_mode = AISLE_MODE_GOTO;
	  }
	  else if (stribeg(tmp_str, "AISLE_MAX"))
	       search_mode = AISLE_MODE_MAX;
     }
     else
	  search_mode = AISLE_MODE_NEW;

     return search_mode;
}


void Hazel_record_aisle_products(const char *aislespec, List *skuids)
{
     Value   *v;
     int      i, longest = 0, l, total;
     char    *fn, SKUID[MAX_SKU_LEN+1];
     FILE    *fp;

     for (i = 0; (v = list_fetch(skuids, i)); i++)
	  if ((l = strlen(value_as_string(v))) > longest)
	       longest = l;

     if (longest > MAX_SKU_LEN) {
	  hzdebug("save_historical_query: MAX_SKU_LEN(%d) exceeded; saved query will contain truncated SKUID", MAX_SKU_LEN);
     }

     total = i;

     fn = Hazel_aisle_cache_fn(aislespec);
     if (!fn)
	  hzerror("failed to determine aisle cache filename");
     else if ((fp = fopen(fn, "wb"))) {

	  fwrite(&total,   sizeof(total), 1, fp);
	  fwrite(&longest, sizeof(longest), 1, fp);

	  for (i = 0; (v = list_fetch(skuids, i)); i++) {
	       memset(SKUID, 0, MAX_SKU_LEN);
	       strncpy(SKUID, value_as_string(v), MAX_SKU_LEN);
	       fwrite(&SKUID, longest, 1, fp);
	  }

	  fclose(fp);
     }
     else
	  hzerror("failed to write aisle cache file %s", fn);

     my_free(fn);

     return;
}

Var *Hazel_populate_aisle_products(const char *aislespec)
{
     char         *search_spec;
     int           i;
     SearchQuery  *query = NULL;
     Value        *v;
     Var          *aisleprods;
     List         *skuids;

     search_spec = dupsprintf("+AISLE%%%s", aislespec);

     query = new_SearchQuery(search_spec, -9999999, TRUE, TRUE);
     if (!query)
	  croak_custom_message("UH", "error","MODE_NEW null query",TRUE,NULL);
     doSearch(query, TRUE);

     query->total_matches = Hazel_list_length(query->skuids);
     search_post_process_matching_skuids(query, 0);

     search_sort_matching_skuids(query, "SHELF");

     aisleprods = new_var(NULL);

     for (i = 0, skuids = query->skuids; (v = list_fetch(skuids, i)); i++)
	  set_var(aisleprods, value_as_string(v), TYPE_NULL);

     Hazel_record_aisle_products(aislespec, skuids);
     free_SearchQuery(query);

     return aisleprods;
}

Var *Hazel_recall_aisle_products(const char *aislespec)
{
     int      longest = 0, total, idx;
     char    *fn, SKUID[MAX_SKU_LEN+1];
     FILE    *fp;
     Var     *aisleproducts = NULL;

     fn = Hazel_aisle_cache_fn(aislespec);
     if (!fn)
 	  hzerror("failed to determine aisle cache filename");
     else if (Hazel_aisle_cache_needs_update(fn)) {
/* 	  hzdebug("aisle cache file %s may be stale, forcing regen", fn); */
	  aisleproducts = Hazel_populate_aisle_products(aislespec);
     }
     else if ((fp = fopen(fn, "rb"))) {

	  aisleproducts = new_var(NULL);

	  if (fread(&total, sizeof(total), 1, fp) != 1)
        total = 0;

	  if (fread(&longest, sizeof(longest), 1, fp) != 1)
        longest = 0;

	  memset(SKUID, 0, MAX_SKU_LEN);

	  for (idx = 0;
	       (idx < total) && fread(&SKUID, longest, 1, fp) == 1; idx++) {

/* 	       if ((idx >= beg) && (idx <= end)) { */
		    set_var(aisleproducts, SKUID, TYPE_NULL);
		    memset(SKUID, 0, MAX_SKU_LEN);
/* 	       } */
	  }

	  fclose(fp);
     }
     else
	  aisleproducts = Hazel_populate_aisle_products(aislespec);

     my_free(fn);

     return aisleproducts;
}

Var *Hazel_aisle_initialize_page(Var *matches)
{
     int totalmatches, aislemode, pagesize, pagespec;
     int newpage, totalpages, pagelo, pagehi;

     totalmatches = var_length(matches);
     aislemode = Hazel_determine_aisle_display_mode(
	  get_var_as_string(DICT_SHOPPER, "ACTION"));
     pagesize = Hazel_determine_aisle_page_size();
     pagespec = get_var_as_integer(DICT_ARGS, "PAGE", 1);
     newpage = pagespec;
     totalpages = (totalmatches / pagesize) + 1;

     switch (aislemode) {
     case AISLE_MODE_NEW:
	  break;
	  ;;
     case AISLE_MODE_PREV:
	  newpage = max(pagespec-1, 1);
	  break;
	  ;;
     case AISLE_MODE_GOTO:
	  break;
	  ;;
     case AISLE_MODE_NEXT:
	  newpage = min(pagespec+1, totalpages);
	  break;
	  ;;
     case AISLE_MODE_MAX:
	  pagesize = totalmatches;
	  break;
	  ;;
     }

     set_var(DICT_HAZEL, "AISLE_TOTAL_MATCHES", TYPE_INT, totalmatches);
     set_var(DICT_HAZEL, "AISLE_TOTAL_PAGES", TYPE_INT, totalpages);

     set_var(DICT_HAZEL, "AISLE_PAGE", TYPE_INT, newpage);
     set_var(DICT_HAZEL, "AISLE_PREV_PAGES", TYPE_INT, newpage-1);
     set_var(DICT_HAZEL, "AISLE_MORE_PAGES", TYPE_INT, totalpages-newpage);

     pagelo = ((newpage - 1) * pagesize) + 1;
     pagehi = min((pagelo - 1) + pagesize, totalmatches);
     set_var(DICT_HAZEL, "AISLE_PAGE_MATCHES", TYPE_INT, pagehi - pagelo + 1);
     set_var(DICT_HAZEL, "AISLE_PAGE_RANGE_LO", TYPE_INT, pagelo);
     set_var(DICT_HAZEL, "AISLE_PAGE_RANGE_HI", TYPE_INT, pagehi);

/*      hzdebug("pagelo=%d; pagehi=%d;", pagelo, pagehi); */

     if (aislemode != AISLE_MODE_MAX)
	  return prune_var(matches, pagelo, pagehi);

     return matches;
}

void Hazel_action_aisle(void)
{
     char         *fn, *aislespec;
     Var          *matches;

     aislespec = my_strdup(get_var_as_string(DICT_SHOPPER, "ITEM"));
     lowercase(aislespec);
     set_var(DICT_HAZEL, "AISLE_ID", TYPE_STR, my_strdup(aislespec));

     matches = Hazel_recall_aisle_products(aislespec);
     matches = Hazel_aisle_initialize_page(matches);

     Hazel_aisle_set_global_dict(matches);

     if (get_var_as_boolean(DICT_HAZEL, "AISLE_PAGE_MATCHES")) {
	  char  *mtemplate;

	  /* Would be more efficient to fill while searching. */
	  fill_products(DICT_AISLE);

	  mtemplate = dupsprintf("aisles/%s.html", aislespec);
	  fn = get_template_pathname(mtemplate);
	  if (!fn_exists(fn, "r"))
	       fn = get_template_pathname("aisles/default.html");
	  my_free(mtemplate);

     }
     else
	  fn = get_template_pathname("aisles/empty.html");

     print_template(fn);
     my_free(fn);

     my_free(aislespec);
}
