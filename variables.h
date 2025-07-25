
#ifndef VARIABLES_H

#define VARIABLES_H 1

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

#include "text.h"
#include "defines.h"

typedef        int  var_t;
typedef struct Var    Var;

#define TYPE_NUM     1  /* An integer */
#define TYPE_F       2  /* A float (actually a double) */

typedef        int      value_t;
typedef struct Value    Value;

#define TYPE_NULL    0  /* Representation of nothingness */
#define TYPE_INT     1  /* Int (actually a long) */
#define TYPE_FLOAT   2  /* Float (actually a double) */
#define TYPE_STR     3  /* Character string */
#define TYPE_VAR     4  /* Another variable */
#define TYPE_TEXT    5  /* Text structure */
#define TYPE_LIST    6  /* List structure */
#define TYPE_VOID    7  /* Void pointer, could be anything. */
#define TYPE_FILE    8  /* File structure */
#define TYPE_BOOLEAN 9  /* Boolean (actually a bool_t) */

typedef struct List     List;

/* Handy regex for finding all the encapsulation criminals... */
/* grep '\.\(num\|f\|str\|var\)\|[>\.]\(strep\|type\)' [^vrcs]*.c */

struct Value {
    union {
	long    i;
	double  f;
	char   *str;
	Var    *var;
	Text   *text;
	List   *list;
	void   *voip;
	FILE   *file;
	bool_t  boolean;
    } v;

    char    *strep;
    value_t  type;
};

struct Var {
    Value *value;

    char  *name;
    int    hash;

    Var   *prev;
    Var   *next;
};

struct List {
    Value   **buf;
    size_t    len;
    size_t    next;
};

/* Dict is currently unused.  It will start as a container for Var */
/* chains, and perhaps eventually do more, such as shifting an accessed */
/* Var to the top of the chain for faster future access, or maybe just */
/* caching recent hits in an array of Var. */
struct Dict {
    Var  *first;
};

int    var_length(Var *v);

Var   *new_var(const char *name);
Var   *create_var(const char *name, ...);
void   free_var(Var *v);

bool_t  var_exists(Var *root, const char *name);
void    unset_var(Var *root, const char *name);
Var    *set_var(Var *root, const char *name, var_t type, ...);
Var    *set_var_as_value(Var *root, const char *name, Value *value);
Var    *get_var(Var *root, const char *name);
Var    *get_var_case_insensitive(Var *root, const char *name);

void   var_value_set(Var *v, var_t type, ...);

void   nuke_var(Var *v);
Var   *copy_var(Var *src, Var *dst, bool_t overwrite);
Var   *prune_var(Var *v, int beg, int end);

Value *new_value(void);
Value *create_value(value_t type, ...);
void   free_value(Value *v);
void   value_reset(Value *v);
void   value_set(Value *v, value_t type, ...);
void   value_vset(Value *v, value_t type, va_list ap);


char   *dict_as_string(Var *v);
bool_t  value_as_boolean(Value *v);
long    value_as_integer(Value *v, long defval);
double  value_as_float(Value *v, double defval);
char   *value_as_string(Value *v);
Var    *value_as_var(Value *v);
Text   *value_as_text(Value *v);
List   *value_as_list(Value *v);
FILE   *value_as_file(Value *v);
void   *value_as_void(Value *v);

int    to_fields(const char *string, Var *fields, bool_t upper_keys, char mult);
List  *Hazel_explode_into_list(const char *line, char delim, bool_t collapse_mults);

#define value_type(a)    ((a)->type)

#define var_checkid(a, b, c) (((a)->hash == (c)) && !strcmp((a)->name, (b)))
#define var_type(a)          ((a)->value->type)
#define var_name(a)          ((a)->name)
#define var_exists(a, b)     (get_var((a), (b)) != NULL)

const char *var_reverse_integer_lookup(Var *root, int v);

#define var_as_boolean(a)    (((a) == NULL) ? FALSE : value_as_boolean((a)->value))
#define var_as_integer(a, b) (((a) == NULL) ? (b) : value_as_integer((a)->value, (b)))
#define var_as_float(a, b)   (((a) == NULL) ? (b) : value_as_float((a)->value, (b)))
#define var_as_string(a)     (((a) == NULL) ? "" : value_as_string((a)->value))
#define var_as_var(a)        (((a) == NULL) ? NULL : value_as_var((a)->value))
#define var_as_text(a)        (((a) == NULL) ? NULL : value_as_text((a)->value))
#define var_as_list(a)        (((a) == NULL) ? NULL : value_as_list((a)->value))
#define var_as_file(a)        (((a) == NULL) ? NULL : value_as_file((a)->value))
#define var_as_void(a)        (((a) == NULL) ? NULL : value_as_void((a)->value))

#define get_var_as_boolean(r, n)     (var_as_boolean(get_var((r), (n))))
#define get_var_as_integer(r, n, d)  (var_as_integer(get_var((r), (n)), (d)))
#define get_var_as_float(r, n, d)    (var_as_float(get_var((r), (n)), (d)))
#define get_var_as_string(r, n)      (var_as_string(get_var((r), (n))))
#define get_var_as_var(r, n)         (var_as_var(get_var((r), (n))))
#define get_var_as_text(r, n)         (var_as_text(get_var((r), (n))))
#define get_var_as_list(r, n)         (var_as_list(get_var((r), (n))))
#define get_var_as_file(r, n)         (var_as_file(get_var((r), (n))))
#define get_var_as_void(r, n)         (var_as_void(get_var((r), (n))))


#define Hazel_list_length(a)      ((a)->next)

List    *new_list(size_t size);
void     grow_list(List *l, size_t size);
void     free_list(List *l);
void     init_list(List *l, size_t i);

void     list_append(List *s, Value *v);
Value   *list_fetch(List *s, size_t i);
size_t   list_truncate(List *s, size_t i);

char *list_serialize(List *l, char delim);
List *list_deserialize(const char *s, char delim);
Var  *list_into_var(List *l, Var *d);
Var  *sublist_into_var(List *l, Var *d, int start, int end);
List *var_list_keys(Var *v);

#endif
