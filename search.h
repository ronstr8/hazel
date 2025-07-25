
#ifndef SEARCH_H

#define SEARCH_H 1

#include <stdio.h>
#include <ctype.h>

#include "defines.h"
#include "os.h"
#include "products.h"
#include "cgi.h"
#include "client.h"
#include "store.h"

#define SEARCH_COMP_CHARS        ":=><%[]^$"
#define DEFAULT_SEARCH_MAXHITS   100
#define DEFAULT_SEARCH_MAXPAGES  100

#define SEARCH_LOGIC_CHARS "+?-*"

#define SEARCH_LOGIC_AND   '+'
#define SEARCH_LOGIC_OR    '?'
#define SEARCH_LOGIC_NOT   '-'

#define SEARCH_LOGIC_PARAND   '*'

#define SEARCH_COMP_EQUALS   '='
#define SEARCH_COMP_CONTAINS ':'
#define SEARCH_COMP_GT       '>'
#define SEARCH_COMP_LT       '<'

#define SEARCH_WORD_COMP_CHARS  "%[]"

#define SEARCH_COMP_WORD     '%'
#define SEARCH_COMP_WORDBEG  '['
#define SEARCH_COMP_WORDEND  ']'

#define SEARCH_COMP_STRBEG   '^'
#define SEARCH_COMP_STREND   '$'

typedef struct SearchWord SearchWord;

struct SearchWord
{
     char  *key;
     int    rankval;

     char   *s;
     double  f;

     value_t type;

     char   comp;
     char   logic;

     int    found;

     SearchWord   *next;
};

typedef struct SearchSpec SearchSpec;

struct SearchSpec
{
     SearchWord   *first;
     Var          *parand_words;
     bool_t       nonsearch_loop; /* If true, SearchSpec is not from SEARCH action */
};

typedef struct SearchQuery SearchQuery;

struct SearchQuery {
     int         max_matches;     /* Maximum matches per page. */
     int         hard_max;        /* Absolute maximum matching SKUID. */

     bool_t      word_search;     /* If true, don't compress to alnum chars. */
     SearchSpec *spec;            /* The expanded search spec structure. */

     bool_t      get_all_matches; /* If true, find /all/ match pages. */
     List       *skuids;          /* List of SKUIDS matching the query. */
     List       *rankings;        /* Rank values of each SKUID */

     int         total_matches;   /* Result: total matches */
     size_t      file_mark;       /* Result: point in file search stopped */
};

void    actionSEARCH(void);

SearchQuery *new_SearchQuery(const char *query, int max_matches, bool_t spellcheck, bool_t nonsearch_loop);
void         free_SearchQuery(SearchQuery *query);
void Hazel_reset_SearchQuery_results(SearchQuery *sq);

int doSearch(SearchQuery *query, bool_t check_key);
int doSearch_fp(SearchQuery *query, bool_t check_key);
int doSearch_db(Var *parms, bool_t check_key);
int Hazel_search_products_dict(Var *prods, SearchQuery *query);

int   search_comp(char *string, char *spec);

int reload_historical_query(int first, int last);

char *default_search_fields(const char *custom);
char  default_search_logic(const char *custom);
char  default_search_comp(const char *custom);

void register_search_HZML_functions(void);

void Hazel_action_aisle(void);

#endif
