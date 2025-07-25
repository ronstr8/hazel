
#include "variables.h"

/** The Var structure was inspired by the LambdaMOO structure of the same
    name, but the only remaining similiarity between the two is in the
    union member names.

    The Hazel Var structure is overloaded as a hash element.  Eventually,
    it should be phased out in favor of a context-neutral atomic
    multi-type variable.

    When manipulating a Var chain, you can usually disregard the first
    entry, as it identifies the name of the Var itself, and possibly a
    description in its string member.  Thus, this is an appropriate loop
    to traverse a given Var chain:

    Var *v;

    "create a new var with a random name";
    v = new_var("test");
    var_value_set(v, TYPE_STR, my_strdup("An example Var chain.");

    if (v != NULL) {
        printf("[%s]\n", var_name(v));
	printf("\t%s\n", var_as_string(v));

        for (v = v->next; v != NULL; v = v->next)
           printf("%s = \"%s\";", var_name(v), var_as_string(v));
    }

*/

/**********************************************************************/
/***** Local Definitions **********************************************/
/**********************************************************************/

char  *new_varname(void);

/**********************************************************************/
/***** Var Constructors, Destructors and Utilities ********************/
/**********************************************************************/

Var  *new_var(const char *name)
{
    Var   *p = NULL;
    char  *n = NULL;

    p = my_malloc(sizeof(Var));

    if (name == NULL)
	n = new_varname();
    else
	n = my_strdup(name);

    p->name  = n;
    p->hash  = my_strhash(n);

    p->value = new_value();

    p->prev  = NULL;
    p->next  = NULL;

    return p;
}

Var *create_var(const char *name, ...)
{
    char           *p_name;
    Value          *p_value;
    Var            *parms;
    va_list         ap;

    /** create_var(const char *name[, const char *pname, Value *pvalue]*)

	Create a parameter dictionary with the given `name' from the given pname=>pvalue pairs, terminated by a final NULL argument.

	If perchance you want to create an `empty' Var but have reasons not to use new_var to do it, you must still give a NULL as the second parameter.
    */

    parms = new_var(name);

    va_start(ap, name);
    while (1) {
	p_name = (char *)va_arg(ap, char *);
	if (!p_name)
	    break;

	p_value = (Value *)va_arg(ap, Value *);
	if (!p_value)
	    break;

	set_var_as_value(parms, p_name, p_value);
    }
    va_end(ap);

    return parms;
}

/*
 * Copies a Var into the given destination Var. 
 * If destination Var is DICT_SHOPPER, then it converts special chars to
 * html entities while copying.
 * If overwrite, copy over existing keys.
 * (jfs 20100610) now also copies LIST, TEXT, FILE, and BOOLEAN Types.
 *
 * Return the destination Var.
 */
Var *copy_var(Var *src, Var *dst, bool_t overwrite)
{
    Var     *p = NULL;

    if (dst == NULL)
	dst = new_var(src->name);

    p = src;

    for (p = p->next; p != NULL; p = p->next) {
	if (!overwrite && var_exists(dst, p->name))
	    continue;

	switch (var_type(p)) {
	case TYPE_VAR:
	    set_var(dst, p->name, TYPE_VAR,
                copy_var(var_as_var(p), NULL, TRUE));
	    break;
	case TYPE_STR:
	    if (dst == DICT_SHOPPER)
		set_var(dst, p->name, TYPE_STR, 
		    html_special_chars_encode(my_strdup(var_as_string(p))));
	    else
		set_var(dst, p->name, TYPE_STR, my_strdup(var_as_string(p)));
	    break;
	case TYPE_NUM:
	    set_var(dst, p->name, TYPE_NUM, var_as_integer(p, 0));
	    break;
	case TYPE_F:
	    set_var(dst, p->name, TYPE_F, var_as_float(p, 0.00));
	    break;
	case TYPE_NULL:
	    set_var(dst, p->name, TYPE_NULL);
	    break;
	case TYPE_VOID:
	    set_var(dst, p->name, TYPE_VOID, var_as_void(p));
	case TYPE_LIST:
	    set_var(dst, p->name, TYPE_LIST, var_as_list(p));
	case TYPE_TEXT:
	    set_var(dst, p->name, TYPE_TEXT, var_as_text(p));
	case TYPE_FILE:
	    set_var(dst, p->name, TYPE_FILE, var_as_file(p));
	case TYPE_BOOLEAN:
	    set_var(dst, p->name, TYPE_BOOLEAN, var_as_boolean(p));
	}
    }

    return dst;
}

char  *new_varname(void)
{
    static int ctr = 0;

    return dupsprintf(" %d", ctr++);
}

int var_length(Var *root)
{
    Var  *p = NULL;
    int   i;

    /** Return the number of elements in the given Var chain, not
	counting the first.  This points to a disadvantage with
	overloading Var to be both a dictionary element and the
	dictionary book-keeper.  We could probably really increase
	performance by adding a Dict class or somesuch which held
	a hashtable of Var names, the total length, etc.
    */

    if (root == NULL)
	return -1;

    for (i = 0, p = root->next; p != NULL; p = p->next)
	i++;

    return i;
}


void free_var(Var *v)
{
    free_value(v->value);
    my_free(v->name);
    my_free(v);
}

void nuke_var(Var *v)
{
    Var *p, *next;

    /* Destroy start and everything after it.  Do NOT use this on DICT_
       roots unless you're really sure you know what you're doing.  */

    for (p = v; p; p = next) {
	next = p->next;
	free_var(p);
    }
}

Var *prune_var(Var *v, int beg, int end)
{
     int i;
     Var *p, *vinit, *first = NULL, *last = NULL;

     /** Snip out all but the given range of elements from the given Var. **/
     /** Return the start of the new one. **/
     /** Removed elements are NUKED, so be careful here. **/
     /** the first element of a Var is index 0 and usually contains its **/
     /** name, rather than an actual value **/

     p = vinit = v; /** save the first one, rechain from it **/

     for (i = 1, p = p->next; p; i++, p = p->next) {
	  if (i == beg)
	       first = p;
	  else if (i == end)
	       break;
	       
	  last = p->next;
     }

     if (first) {
	  if (first->prev)
	       first->prev->next = NULL;
	  if (vinit->next != first) {
	       nuke_var(vinit->next);
	       vinit->next = first;
	  }
	  first->prev = vinit;
     }

     if (last) {
	  if (last->next)
	       nuke_var(last->next);
	  last->next = NULL;
     }

     return vinit;
}

/**********************************************************************/
/***** Var Accessors **************************************************/
/**********************************************************************/

void unset_var(Var *root, const char *name)
{
     Var *v;

     /** Remove the given Var entry from given dictionary chain,
	 then free it.
     **/

     v = get_var(root, name);
     if (!v)
	  return;

     if (v->prev)
	  v->prev->next = v->next;

     if (v->next)
	  v->next->prev = v->prev;

     free_var(v);
}

Var  *set_var(Var *root, const char *name, var_t type, ...)
{
    Value    *v;
    va_list   ap;

    /* Create a Value. */
    v = new_value();
    va_start(ap, type);
    value_vset(v, type, ap);
    va_end(ap);

    return set_var_as_value(root, name, v);
}

Var  *set_var_as_value(Var *root, const char *name, Value *value)
{
    Var      *last_var = NULL, *subject = NULL;
    register  int i = 1, id = 0;

    /* Create a new name and hash it. */
    if (name == NULL)
	name = new_varname();

    /* Find out if we have an existing Var, and/or the pointer of the */
    /* last Var in the chain. */
    id = my_strhash(name);
    for (last_var = root; !(i = var_checkid(last_var, name, id)) && 
         last_var->next; last_var = last_var->next)
	;
    subject = i ? last_var : NULL;

    /* We got no existing Var, so make a new one. */
    if (subject == NULL) {
	subject = new_var(name);
	last_var->next = subject;
	subject->prev = last_var;
    }

    /* Now set the value. */
    subject->value = value;

    /* We're done. */
    return subject;
}


const char *var_reverse_integer_lookup(Var *root, int v)
{
    Var   *p = NULL;

    for (p = root; p != NULL; p = p->next)
        if ((var_type(p) == TYPE_INT) && (var_as_integer(p, -1) == v))
            return p->name;

    return NULL;
}


Var *get_var_case_insensitive(Var *root, const char *name)
{
    Var          *p = NULL;

    /** Return entry in the given Var hash `root' which corresponds
	to the case-insensitive `name'. */

    for (p = root; p != NULL; p = p->next)
	if (strisame(p->name, name))
	    return p;

    return NULL;
}

Var  *get_var(Var *root, const char *name)
{
    Var         *p = NULL;
    register int i = 1, id;

    id = my_strhash(name);
    for (p = root; !(i = var_checkid(p, name, id)) && p->next; p = p->next)
	;

    return i ? p : NULL;
}

void  var_value_set(Var *v, var_t type, ...)
{
    va_list   ap;

    if (v->value == NULL)
	v->value = new_value();

    va_start(ap, type);
    value_vset(v->value, type, ap);
    va_end(ap);
}

/**********************************************************************/
/***** Value Constructors, Destructors, and Utilities *****************/
/**********************************************************************/

Value *new_value(void)
{
    Value *v = NULL;

    v = my_malloc(sizeof(Value));

    v->type  = TYPE_NULL;
    v->strep = NULL;

    return v;
}

Value *create_value(value_t type, ...)
{
    Value   *v = NULL;
    va_list  ap;

    v = new_value();

    va_start(ap, type);
    value_vset(v, type, ap);
    va_end(ap);

    return v;
}


void free_value(Value *v)
{
    value_reset(v);
    my_free(v);
}

void value_reset(Value *v)
{
    if (v->type == TYPE_STR)
	my_free(v->v.str);
    else if (v->type == TYPE_VAR)
	free_var(v->v.var);

    if (v->strep) {
	my_free(v->strep);
	v->strep = NULL;
    }
}

void value_set(Value *v, value_t type, ...)
{
    va_list ap;

    va_start(ap, type);
    value_vset(v, type, ap);
    va_end(ap);
}

void value_vset(Value *v, value_t type, va_list ap)
{
    if (v == NULL)
	return;

    value_reset(v);

    v->type = type;

    switch (type) {
    case TYPE_INT:
	v->v.i = va_arg(ap, int);
	break;
    case TYPE_FLOAT:
	v->v.f = (double)va_arg(ap, double);
	break;
    case TYPE_STR:
	v->v.str = va_arg(ap, char *);
	break;
    case TYPE_VAR:
	v->v.var = va_arg(ap, Var *);
	break;
    case TYPE_VOID:
	v->v.voip = va_arg(ap, void *);
	break;
    case TYPE_TEXT:
	v->v.text = va_arg(ap, Text *);
	break;
    case TYPE_LIST:
	v->v.list = va_arg(ap, List *);
	break;
    case TYPE_FILE:
	v->v.file = va_arg(ap, FILE *);
	break;
    case TYPE_BOOLEAN:
	v->v.boolean = (bool_t)va_arg(ap, int);
	break;
    case TYPE_NULL:
	break;
    default:
	v->type = TYPE_NULL;
	break;
    }
}


/**********************************************************************/
/***** Value Transformers *********************************************/
/**********************************************************************/

Var  *value_as_var(Value *v)
{
    /** Return the Var member if this Value is of TYPE_VAR,
	otherwise return NULL.
    */

    if (v == NULL)
	return NULL;
    else if (v->type != TYPE_VAR)
	return NULL;

    return v->v.var;
}

Text  *value_as_text(Value *v)
{
    /** Return the Text member if this Value is of TYPE_TEXT,
	otherwise return NULL.
    */

    if (v == NULL)
	return NULL;
    else if (v->type != TYPE_TEXT)
	return NULL;

    return v->v.text;
}

List  *value_as_list(Value *v)
{
    /** Return the List member if this Value is of TYPE_LIST,
	otherwise return NULL.
    */

    if (v == NULL)
	return NULL;
    else if (v->type != TYPE_LIST)
	return NULL;

    return v->v.list;
}

FILE  *value_as_file(Value *v)
{
    /** Return the FILE member if this Value is of TYPE_FILE,
	otherwise return NULL.
    */

    if (v == NULL)
	return NULL;
    else if (v->type != TYPE_FILE)
	return NULL;

    return v->v.file;
}

void  *value_as_void(Value *v)
{
    /** Return the void pointer if this Value is of TYPE_VOID,
	otherwise return NULL.
    */

    if (v == NULL)
	return NULL;
    else if (v->type != TYPE_VOID)
	return NULL;

    return v->v.voip;
}

bool_t value_as_boolean(Value *v)
{
    if (v == NULL)
	return FALSE;

    switch (v->type) {
    case TYPE_BOOLEAN:
	return v->v.boolean;
    case TYPE_INT:
	return v->v.i ? TRUE : FALSE;
    case TYPE_FLOAT:
	return v->v.f ? TRUE : FALSE;
    case TYPE_VAR:
	return v->v.var != NULL ? TRUE : FALSE;
    case TYPE_TEXT:
	return (v->v.text && v->v.text->first) ? TRUE : FALSE;
    case TYPE_LIST:
	return (v->v.list && Hazel_list_length(v->v.list)) ? TRUE : FALSE;
    case TYPE_STR:
	return ((v->v.str != NULL) && *(v->v.str)) ? is_true(v->v.str) : FALSE;
    case TYPE_NULL:
	return FALSE;
    case TYPE_VOID:
	return (v->v.voip != NULL) ? TRUE : FALSE;
    case TYPE_FILE:
	return (v->v.file != NULL) ? TRUE : FALSE;
    }

    return FALSE;
}

long value_as_integer(Value *v, long defval)
{
    if (v == NULL)
	return defval;

    if (v->type == TYPE_INT)
	return v->v.i;

    if (v->type == TYPE_FLOAT)
	return (long)v->v.f;

    if (v->type == TYPE_NULL)
	return 0;

    if (v->type == TYPE_LIST)
	return defval;
	
    if (v->type == TYPE_FILE)
	return defval;

    if (v->type != TYPE_STR)
	return defval;

    if (v->v.str && is_numeric(v->v.str))
	return (long)atol(v->v.str);

    if (v->type == TYPE_BOOLEAN)
	return (v->type) ? 0 : 1;

    return defval;
}

double value_as_float(Value *v, double defval)
{
    if (v == NULL)
	return defval;

    if (v->type == TYPE_INT)
	return (double)v->v.i;

    if (v->type == TYPE_FLOAT)
	return v->v.f;

    if (v->type == TYPE_NULL)
	return 0.0;

    if (v->type != TYPE_STR)
	return defval;
	
    if (v->type == TYPE_LIST)
	return defval;

    if (v->type == TYPE_BOOLEAN)
	return (v->type) ? 0.0 : 1.0;

    if (v->v.str)
	return (double)atof(v->v.str);

    return defval;
}

char *value_as_string(Value *v)
{
    /** This is not reliable for TYPE_TEXT and TYPE_VAR items which may
	themselves be modified, thus invalidating the cached v->strep.
    */

    if (!v)
	return "";

    if (v->strep)
	return v->strep;

    switch (v->type) {
    case TYPE_STR:
	return v->v.str;
    case TYPE_INT:
	v->strep = dupsprintf("%ld", v->v.i);
	break;
    case TYPE_FLOAT:
	v->strep = dupsprintf("%.2f", v->v.f);
	break;
    case TYPE_TEXT:
	v->strep = v->v.text ? text_tostring(v->v.text) : my_strdup("");
	break;
    case TYPE_VAR:
/* 	v->strep = v->v.var ? dict_as_string(v->v.var) : my_strdup(""); */
        v->strep = my_strdup("{TYPE_VAR}");
	break;
    case TYPE_VOID:
	v->strep = dupsprintf("%p", v->v.voip);
	break;
    default:
	v->strep = my_strdup("");
    }

    return v->strep;
}

char *dict_as_string(Var *v)
{
     Stream  *s;
     Var     *p;

     if (!v)
	  return my_strdup("");

     s = new_stream(48);
     stream_putc(s, '{');

     for (p = v; p; p = p->next) {
	  if (p != v)
	       stream_puts(s, ", ");
	  stream_printf(s, " '%s' => \"%s\"", var_name(p), var_as_string(p));
     }

     stream_puts(s, " }");

     return empty_stream(s);
}

/**************************************************************************/
/***** Lists **************************************************************/
/**************************************************************************/

/** Lists are merely a collection of values.
 */

List *new_list(size_t size)
{
    List *l;

    l = my_malloc(sizeof(List));

    l->buf  = my_malloc(sizeof(Value *) * size);
    l->len  = size;
    l->next = 0;

    init_list(l, 0);

    return l;
}

void grow_list(List *l, size_t size)
{
     Value  **values;

     values = my_malloc(sizeof(Value *) * size);

     memcpy(values, l->buf, sizeof(Value *) * l->len);
     my_free(l->buf);
     l->buf = values;

     init_list(l, l->next);
     l->len = size;
}

void init_list(List *l, size_t i)
{
    for (; i < l->len; i++)
	l->buf[i] = (Value *)NULL;
}

void list_append(List *l, Value *v)
{

    if (l->next + 1 >= l->len)
	grow_list(l, l->next + 8);

    l->buf[l->next++] = v;
}

Value *list_fetch(List *l, size_t i)
{
    if (i >= l->next)
	return NULL;

    return l->buf[i];
}

size_t list_truncate(List *l, size_t i)
{
    int  p;

    if (i >= l->next)
	return i;

    for (p = i; p < l->next; p++) {
	if (l->buf[p] != NULL)
	    free_value(l->buf[p]);
	l->buf[p] = NULL;
    }

    return l->next = i;
}

void free_list(List *l)
{
    list_truncate(l, 0);
    my_free(l);
}

List *list_deserialize(const char *s, char delim)
{
    List  *l;
    char  *r, *tok;

    l = new_list(1);
    if (!s || !*s)
	return l;

    for (tok = (char *)s; (r = strchr(tok, delim)); tok = r+1)
	list_append(l, create_value(TYPE_STR, strdupuntil(tok, r)));

    if ((tok != s) || !r)
	list_append(l, create_value(TYPE_STR, my_strdup(tok)));

    return l;
}

char *list_serialize(List *l, char delim)
{
    Stream  *s;
    Value   *v;
    int      i;

    s = new_stream(0);

    for (i = 0; (v = list_fetch(l, i)) != NULL; i++) {
	if (i)
	    stream_putc(s, delim);
	stream_puts(s, value_as_string(v));
    }

    return empty_stream(s);
}

Var *list_into_var(List *l, Var *d)
{
    int      i;
    Value   *v;

    if (!d)
	d = new_var(NULL);

    for (i = 0; (v = list_fetch(l, i)); i++)
	set_var(d, value_as_string(v), TYPE_NULL);

    return d;
}

Var *sublist_into_var(List *l, Var *d, int start, int end)
{
    int      i;
    Value   *v;

    if (!d)
	d = new_var(NULL);

    for (i = start; (i <= end) && (v = list_fetch(l, i)); i++)
	set_var(d, value_as_string(v), TYPE_NULL);

    return d;
}

List *var_list_keys(Var *v)
{
     List   *keys;

     keys = new_list(1);

     if (!v)
	  return keys;

     for (v = v->next; v; v = v->next)
	  list_append(keys, create_value(TYPE_STR, my_strdup(var_name(v))));

     return keys;
}

/**********************************************************************/
/***** Utilities ******************************************************/
/**********************************************************************/

List *Hazel_explode_into_list(const char *line, char delim, bool_t collapse_mults)
{
    List  *t;
    char  *dup, *p, *r;

    t = new_list(1);

    if (!line || !(*line))
	return t;

    dup = my_strdup(line);

    if (!delim) {
	list_append(t, create_value(TYPE_STR, dup));

	return t;
    }

    p = dup;

    /* 970215: Trim off leading delimiters. */

    if (collapse_mults)
	 while (*p == delim)
	      p++;

    do {
	r = strchr(p, delim);
	if (!r) {
	    list_append(t, create_value(TYPE_STR, my_strdup(p)));
	    break;
	}

	if (collapse_mults)
	     while (*r == delim)
		  *r++ = MY_NULL_CHAR;
	else
	     *r++ = MY_NULL_CHAR;

	list_append(t, create_value(TYPE_STR, my_strdup(p)));

	p = r;

    } while ((r) && (*r));


    my_free(dup);

    return t;
}

int to_fields(const char *string, Var *fields, bool_t upper_keys, char mult)
{
    char     *p, *dup, *curr_key = NULL, *curr_val = NULL, *stopper, *oldval;
    char      quote = 0;
    int       quote_depth = 0, keys = 0, idx = 0;
    char      scratch[MY_MAX_STRING] = "";
    bool_t    key_closure_pending = FALSE;

    /** Break `string' into a Var of key=val pairs.
	If upper_keys is true, canonicalize all keys as uppercase.
	If mult is true, separate multiple values for key with that character.
    */

    p = dup = my_strdup(string);

    while (isspace(*p))
	p++;

    curr_key = p;

    for (p = p; *p; p++) {
	if (quote_depth) {

	    key_closure_pending = FALSE;

	    if ((*p == quote) || ((quote == ' ') && isspace(*p)))
		quote_depth--;

	    if (!quote_depth) {
		curr_val[idx] = MY_NULL_CHAR;

		if (upper_keys)
		    UPPERCASE(curr_key);
		if (mult && (*(oldval = get_var_as_string(fields, curr_key))))
		     set_var(fields, curr_key, TYPE_STR,
			     dupsprintf("%s%c%s", oldval, mult, curr_val));
		else
		     set_var(fields, curr_key, TYPE_STR, my_strdup(curr_val));

		for (p++; isspace(*p); p++)
		    ;

		if (!(*p))
		    break;

		curr_key            = p;
		key_closure_pending = TRUE;
	    } else {
		curr_val[idx++] = *p;
	    }
	} else if (isspace(*p) || (*p == '=')) {
	    key_closure_pending = FALSE;
	    stopper = p;

	    if (*p != '=') {
		for (p++; isspace(*p); p++)
		    ;

		if ((*p) != '=') {
		    *stopper = MY_NULL_CHAR;

		    if (upper_keys)
			UPPERCASE(curr_key);
		    set_var(fields, curr_key, TYPE_NUM, 1);

		    if (*p) {
			 curr_key = p;
			 key_closure_pending = TRUE;
			 continue;
		    } else {
			 break;
		    }
		}

		if (!(*p))
		    break;
	    }

	    for (p++; isspace(*p); p++)
		;

	    if (!(*p))
		break;

	    if ((*p == '\'') || (*p == '"')) {
		quote       = *p;
		quote_depth = 1;

		*stopper = MY_NULL_CHAR;

		curr_val          = scratch;
		curr_val[0]       = MY_NULL_CHAR;
		idx               = 0;
	    } else {
		quote       = ' ';
		quote_depth =   1;

		*stopper = MY_NULL_CHAR;

		curr_val          = scratch;
		curr_val[0]       = *p;
		idx               = 1;
	    }
	} else {
	    key_closure_pending = TRUE;

	}
    }

    /* catch a final 'FOO=BAR>' flush against the closing angle */
    if (quote_depth && (quote == ' ')) {
	curr_val[idx] = MY_NULL_CHAR;

	if (upper_keys)
	    UPPERCASE(curr_key);

	if (mult && (*(oldval = get_var_as_string(fields, curr_key))))
	     set_var(fields, curr_key, TYPE_STR,
		     dupsprintf("%s%c%s", oldval, mult, curr_val));
	else
	     set_var(fields, curr_key, TYPE_STR, my_strdup(curr_val));
    } else if (key_closure_pending) {
	if (upper_keys)
	    UPPERCASE(curr_key);
	set_var(fields, curr_key, TYPE_NUM, 1);
    }

    my_free(dup);

    return keys;
}

