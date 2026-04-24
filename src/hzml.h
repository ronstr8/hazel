
#ifndef HZML_H

#define HZML_H 1

#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>

#include "defines.h"

#define MAX_HZML_TAG_DEFINITIONS 100

typedef struct TagDef TagDef;
struct TagDef {
     char    *prev;        /* copy of the Text structure preceding the tag */
     char    *name;        /* copy of the tag's name */
     char    *rest;        /* part of the Text structure following the tag */

     Stream  *def;         /* working tag and attributes for a multi-line tag */
     int      depth;       /* tag closure depth for multi-line tag */
     int      quote_depth; /* quote depth for multi-line tag */
     char     quote;       /* the unmatched quote character */

     char    *def_done;    /* tag and attributes for a finished tag */
     Text    *body;        /* body for a container tag */
};
typedef char *(*TagAction)(TagDef *);

#include "cgi.h"
#include "digest.h"
#include "search.h"
#include "os.h"

#define print_template(a)     print_HZML_File(200, (a))

/* Special html characters (same as in PHP) */
#define HTML_SPECIAL_CHARS "&\"'<>"

Text  *render_HZML_File(const char *fn);
int    interpret_HZML_File(const char *fn);
Text  *read_HZML_File(const char *fn);
int    print_HZML_File(short statuscode, const char *fn);
Text  *render_HZML_Text(Text *raw, bool_t suppress_on_hash);
int    fprint_HZML_File(FILE *fp, const char *fn);

char  *render_HZML_Line(const char *line);

bool_t contains_html_special_chars(const char *htmlstring);
bool_t contains_html_special_entities(const char *htmlstring);
char  *html_special_chars_encode(const char *htmlstring);
char  *html_special_chars_decode(const char *htmlstring);
/* This one is intended as a lightweight token-parsing routine. */
char  *hzmlsub(const char *line);
/* This one does it all, treating a string same as an entire file. */
char  *render_HZML_String(char *raw);

const char  *get_Current_DBREF(void);
void         set_Current_DBREF(const char *dbref);
const char  *get_HZML_DBREF_Info(const char *dbref, const char *field);

/* now imported from os.h */
/*
#ifndef DISABLE_PLUGINS
char        *render_HZML_plugin(TagDef *tag);
#endif
*/

void register_standard_HZML_functions(void);
void register_plugin_HZML_functions(void);
void register_HZML_function(char *name, TagAction action);

void HZMLify_fields(Var *fields);

char *Hazel_regex_comp(const char *string, const char *pattern);
char *Hazel_regsub(const char *string, const char *pattern, const char *replace);
int   Hazel_regmatch(const char *string, const char *pattern);

char *Hazel_HZML_output_error(const char *fmt, ...);

char *Hazel_get_cache_path(void);
int get_file_cache_threshold(void);

#endif

