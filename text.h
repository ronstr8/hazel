
#ifndef TEXT_H

#define TEXT_H 1

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#include <time.h>

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

/*
#ifdef HAVE_STRDUP
extern char *strdup(const char *s);
#define my_strdup(a) strdup((a))
#else
#define my_strdup(a) hazel_strdup((a))
#endif
*/

/** Hazel's copy of Spencer's Regex Package **/
#include "regex.h"

#define HAZEL_RE_ERR_MAX 255
#define HAZEL_RE_NS      10

#define my_iseol(a) (((a) == 13) || ((a) == 10))
#define my_ishex(a) ((((a) >= 'a') && ((a) <= 'f')) || (((a) >= 'A') && ((a) <= 'F')) || (((a) >= '0') && ((a) <= '9')))

#define MY_MAX_STRING 8192 /* Maximum string length. */
#define MY_MAX_TOKEN  128  /* Maximum token (variable, etc) length. */

#define MY_NULL_CHAR '\0'  /* NULL for string-stopping porpoises */

#define CR_TOK '\r'  /* carriage return \x0D */
#define LF_TOK '\n'  /* line feed \x0A */

/* #define CR_SUB '\x1c' */   /* ASCII field seperator */
/* #define LF_SUB '\x1e' */   /* ASCII record seperator */

#define CR_SUB '\x07'  /* bell */
#define LF_SUB '\x09'  /* htab */

#define my_strdup(a) hazel_strdup((a))

typedef unsigned short bool_t;
typedef unsigned long  rand_t;

#define TRUE  1
#define true  1
#define FALSE 0
#define false 0

#define my_malloc(a)  malloc(a)
#define my_free(a)    free(a)

/* void  *my_malloc(size_t size); */
/* void   my_free(void *ptr); */

#define stralloc(a)      my_malloc(sizeof(char) * (a) + 1)
/* #define my_tolower(c)   ((((c) > 64) && ((c) < 91)) ? ((c) + 32) : (c)) */
#define my_tolower(c)    tolower((unsigned char)(c))

typedef struct Stream Stream;

struct Stream {
    char   *buf;
    size_t  len;
    size_t  pos;
};

#define stream_length(a)      ((a)->pos)

Stream *new_stream(int size);
void    grow_stream(Stream *s, size_t b);
void    stream_putc(Stream *s, char c);
void    stream_puts(Stream *s, const char *str);
void    stream_printf(Stream *s, const char *fmt, ...);
void    free_stream(Stream *s);
char   *reset_stream(Stream *s);
char   *empty_stream(Stream *s);

#define stream_add_string(a, b) stream_puts((a), (b))
#define stream_add_char(a, b)   stream_putc((a), (b))

/* SubString is such that strdupuntil(sub->beg, sub->end) will return */
/*  a string describing such a substring. */

typedef struct SubString SubString;

struct SubString {
    char *beg;
    char *end;
};

/* Text structure and associated functions */
typedef struct TextString TextString;

struct TextString {
    char        *v;
    TextString  *prev;
    TextString  *next;
};

TextString *new_textstring(char *value);
void        free_textstring(TextString *doomed);

typedef struct Text Text;

struct Text {
    TextString *first;
    TextString *last;
};

Text   *new_text(char *first);
void    free_text(Text *doomed);
void    text_addstring(Text *t, char *s);
char   *text_tostring(Text *t);
#define text_puts text_addstring
void    text_delete(Text *t, TextString *doomed);
void    text_erase(Text *t);

int     text_fprint(FILE *fp, Text *t);
int     text_fprint_userfile(FILE *fp, Text *t);
Text   *break_text(Text *t);

size_t text_length(Text *t);

Text   *to_words(const char *line, char delim);

typedef struct ColonBlow ColonBlow;

struct ColonBlow {
     char    *key;
     char    *val;
     char    *comment;
};

int    explode_colon(char *delim, char comment_char, char *s, ColonBlow *f);

rand_t  qrand(rand_t m);
void    qsrand(unsigned int s);

rand_t  my_random(rand_t m);
void    my_srandom(int s);

#define TIMESUB_GMT   1
#define TIMESUB_LOCAL 2

#define MY_DATE_FMT     "%Y%m%d"
#define MY_TIME_FMT     "%H%M%S"
#define MY_DATETIME_FMT "%Y%m%d%H%M%S"

int Hazel_datecmp(const char *when, const char *ref);

time_t Hazel_datetoseconds(const char *datestr);

char *new_ctime(time_t *seconds, int zone);
char *new_rfc850_date(time_t *seconds);
char *new_rfc1123_date(time_t *seconds);

char *my_timesub(const char *fmt, time_t *seconds, int zone);
char *my_strdate(time_t *when);
char *my_strtime(time_t *when);
char *my_strdatetime(time_t *when);

int strquot(const char *line, SubString *sub, char *qopen, char *qclose);

char *strstrip(const char *src, const char *goners);
char *strstripc(const char *src, const char *keepers);
char *stripslashes(const char *string);

char *strdupuntil(const char *src, char *stop);
char *strdupfrom(const char *src, char *stop);

char *strescape(const char *in, size_t len);
char *replace_whitespace_with_space(const char *string);
char *strsub(const char *subject, const char *search, const char *replace);
char *strisub(const char *subject, const char *search, const char *replace);
char *strindex(const char *source, const char *what);

int strcindex(const char *s, const char c);
char *strnzero(char *s, size_t n);
int my_strhash(const char *s);

char *my_stristr(const char *big, const char *little);
char *strword(const char *line, const char *word);
char *strwordbeg(const char *line, const char *word);
char *strwordend(const char *line, const char *word);
char *striword(const char *line, const char *word);
char *striwordbeg(const char *line, const char *word);
char *striwordend(const char *line, const char *word);
char *float_as_dollar_string(double f);

bool_t strwhite(const char *s);

char *strsuff(const char *s);

bool_t strbeg(const char *big, const char *little);
bool_t stribeg(const char *big, const char *little);
bool_t strsame(const char *one, const char *two);
bool_t strisame(const char *one, const char *two);
char *my_strend(const char *big, const char *little);
char *striend(const char *big, const char *little);
char *strnth(const char *s, int n, char c);
void struntok(const char *s, char c);
int prodntok(const char *s, char c, char *b, size_t max);

char *strwrap(const char *line, int wrapcol, int spacecol, int fixwidth, 
    char padchar, const char *prefix, const char *postfix, const char *eol);
int   strlidx(const char *s, char c, int start);

char  *chrsqz(const char *str, char s, char r);
char  *chrsub(char *string, char old, char new);
int    chrcount(const char *string, char c);
char  *chrisub(char *string, char old, char new);
char  *escape_nl(char *string);
char  *unescape_nl(char *string);

char  *triml(char *shaggy, char hair);
char  *trimr(char *shaggy, char hair);
char  *trim(char *shaggy, char hair);
char  *triml_ws(char *shaggy);
char  *trimr_ws(char *shaggy);
char  *trim_ws(char *shaggy);
char  *triml_nl(char *shaggy);
char  *trimr_nl(char *shaggy);
char  *maybe_trim_trailing_char(char *shaggy, char hair);

char  *fixwidth_left(const char *src, int width, char padchar);
char  *fixwidth_right(const char *src, int width, char padchar);

bool_t  is_numeric(const char *s);
bool_t  is_true(const char *s);
bool_t  is_blankline(const char *s);

char  *Hazel_Capitalize_words(char *midget);
char  *Hazel_Capitalize_sentences(char *midget);

char  *UPPERCASE(char *midget);
char  *lowercase(char *giant);
char  *hazel_strdup(const char *p);

char  *dupsprintf(const char *fmt, ...);
char  *dupvsprintf(const char *fmt, va_list args);

int    my_vsnprintf(char *p, size_t size, const char *fmt, va_list ap);
size_t my_fmtlen(const char *fmt);

int    strsum(const char *s);
bool_t str_is_all_caps(char *str);

/*
;tostr(@$list_utils:randomly_permute($string_utils:char_list("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789abcdefghijklmnopqrstuvwxyz")))
;tostr(@$list_utils:randomly_permute($string_utils:char_list($string_utils.ascii[2..$])))
*/

char *Hazel_random_word(size_t len);

#define INDEX_CRYPT_SEED    "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
#define MY_ENCRYPTED_LENGTH 36

char *my_encrypt_string(const char *string, const char *seed);
char *my_decrypt_string(const char *string, const char *seed);

char *my_encrypt_string_2(const char *dec, const char *seed, int base);
char *my_decrypt_string_2(const char *enc, const char *seed);

char *encode_baseXX_string(const char *dec, int base);
char *decode_baseXX_string(const char *enc, int base);

const char *int_to_baseXX_string(int x, int base);
int baseXX_string_to_int(const char *based, int base);

char  traverse_string(const char *string, int start, int i, bool_t alnum);

int   *choose_choices(int total, int count_int, char *count_str);
int    isa_choice(int *choices, int index);
void   free_choices(int *choices);
int   *choose_all_but(int total, int count, int *exclude);
int   *choose_all(int total);
int   *scrambled_choices(int total, int count);
void   delete_choice(int *choices, int which);
int   *reversed_choices(int total);

char *squeeze_nl(char *string);

#define BASE_ALPHA \
        "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"
#define UNKNOWN_CHAR        '?'
#define MAX_ENCODING_BASE   62
#define MIN_ENCODING_BASE   2

char *Hazel_tobaseXX(int x, int base);
int   Hazel_frombaseXX(const char *based, int base);
char *Hazel_strreverse(const char *s);

#endif
