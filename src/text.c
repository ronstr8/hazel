#include "text.h"

/** Why is this here?  What platform had problems?
#ifdef HAVE_VSNPRINTF
extern int vsnprintf (char *str, size_t n, const char *format, va_list ap);
#endif
*/

extern void hzerror(char *format, ...);
extern void hzlog(char *format, ...);
extern void hzdebug(char *format, ...);

int   *new_choices(int count);
int    my_qsort_func(const void *a, const void *b);


/**************************************************************************/
/***** General String Manipulation Routines *******************************/
/**************************************************************************/
int strcindex(const char *s, const char c)
{
    int   i;

    /** Return the base-1 index of character `c' in string `s'.
	Note "base-1."  If the character isn't present, return
	a false 0.  If it's there, substract 1 to get the actual
	index into the character array.
    */

    if (!s)
	 return 0;

    for (i = 0; s[i]; i++)
	 if (s[i] == c)
	      return i+1;

    return 0;
}

char *strnzero(char *s, size_t n)
{
    int   i;

    for (i = 0; i < n; i++)
	s[i] = 0;

    return s;
}

int my_strhash(const char *s)
{
    int         hash = 0, shifter = 0;
    char       *p;

    /** Taken largely from the LambdaMOO source code.
     */

    for (p = (char *)s; *p; p++)
	hash = hash ^ ((int)*p << shifter++);

    return hash;
}

time_t Hazel_datetoseconds(const char *datestr)
{
     int year = 0, mon = 0, day = 0, hour = 0, min = 0, sec = 0;
     time_t seconds;
     struct tm t;
     size_t len;
     int    count;

     if (!datestr)
	  return time(NULL);

     len = strlen(datestr);
/*      if ((len != 8) && (len != 14)) */
/* 	  return strtoul(datestr, NULL, 10); */

/*      if (len == 8) */
/* 	  sscanf("%4u%2u%2u", datestr, year, mon, day); */
/*      else if (len == 14) { */

/* #ifdef HAVE_STRPTIME */
/*      result = strptime(datestr, */
/* 		       (len == 14) ? "%Y%m%d%H%M%S" : "%Y%m%d", &t); */
     count = sscanf(datestr,
		    (len == 14) ? "%4d%2d%2d%2d%2d%2d" : "%4d%2d%2d",
		    &year, &mon, &day, &hour, &min, &sec);

     t.tm_year = year - 1900;
     t.tm_mon = mon - 1;
     t.tm_mday = day;
     t.tm_hour = hour;
     t.tm_min = min;
     t.tm_sec = sec;
	t.tm_isdst = -1;  /* 20070322 meb: divine whether DST is in effect */

     /* hzdebug("count=%d; year(%d/%d), mon(%d/%d), mday(%d/%d), hour(%d/%d), min(%d/%d), sec(%d/%d);", count, year, t.tm_year, mon, t.tm_mon, day, t.tm_mday, hour, t.tm_hour, min, t.tm_min, sec, t.tm_sec);   */

     seconds = mktime(&t);
     return seconds;
}

/* When passed a NULL time, the following routines will return a time/date persistent through the entire CGI process.  Eg. if the seconds happen to switch while we're running, my_strdatetime() will return the same data regardless of whether it was called before or after the switch. */
/* This will NOT be desired behaviour when/if Hazel is ever turned into a daemon! */

char *new_ctime(time_t *seconds, int zone)
{
    return my_timesub("%a %b %d %H:%M:%S %Y %Z", seconds, zone);
}

char *new_rfc850_date(time_t *seconds)
{
    return my_timesub("%A, %d-%b-%y %H:%M:%S GMT", seconds, TIMESUB_GMT);
}

char *new_rfc1123_date(time_t *seconds)
{
    return my_timesub("%a, %d %b %Y %H:%M:%S GMT", seconds, TIMESUB_GMT);
}

char  *my_strdate(time_t *when)
{
    static char *now = NULL;

    if (when == NULL) {
	if (now != NULL)   /*  cached */
	    return now;

	now = my_timesub(MY_DATE_FMT, NULL, TIMESUB_LOCAL);
	return now;
    }

    return my_timesub(MY_DATE_FMT, when, TIMESUB_LOCAL);
}

char  *my_strtime(time_t *when)
{
    static char *now = NULL;

    if (when == NULL) {
	if (now != NULL)   /*  cached */
	    return now;

	now = my_timesub(MY_TIME_FMT, NULL, TIMESUB_LOCAL);
	return now;
    }

    return my_timesub(MY_TIME_FMT, when, TIMESUB_LOCAL);
}

char  *my_strdatetime(time_t *when)
{
    static char *now = NULL;

    if (when == NULL) {
	if (now != NULL)   /*  cached */
	    return now;

	now = dupsprintf("%s%s", my_strdate(when), my_strtime(when));
	return now;
    }

    return my_timesub(MY_DATETIME_FMT, when, TIMESUB_LOCAL);
}

#ifndef HAVE_STRFTIME

char  *my_timesub(const char *fmt, time_t *seconds, int zone) {
    static char *WKDAYS_S[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    static char *WKDAYS_L[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
    static char *MONTHS_S[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    static char *MONTHS_L[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
    time_t      i;
    Stream     *s;
    struct tm  *t;
    char        c;

    s = new_stream(64);

    if (seconds == NULL)
	i = time(NULL);
    else
	i = *seconds;

    if (zone == TIMESUB_GMT)
	t = gmtime(&i);
    else
	t = localtime(&i);

    while (*fmt) {
	if (*fmt != '%') {
	    stream_add_char(s, *fmt++);
	    continue;
	}

	fmt++;

	if (!*fmt) {
	    stream_add_char(s, '%');
	    break;
	}

	switch (c = *fmt) {

	    /* 24-hour */
	case 'H': stream_printf(s, "%2.2d", t->tm_hour);
	    break;
	case 'k': stream_printf(s, "%d", t->tm_hour);
	    break;

	    /* minute */
	case 'M': stream_printf(s, "%2.2d", t->tm_min);
	    break;

	    /* second */
	case 'S': stream_printf(s, "%2.2d", t->tm_sec);
	    break;

	    /* 12-hour */
	case 'I': stream_printf(s, "%2.2d", ((t->tm_hour == 0) || (t->tm_hour == 12)) ? 12 : (t->tm_hour % 12));
	    break;
	case 'l': stream_printf(s, "%d", ((t->tm_hour == 0) || (t->tm_hour == 12)) ? 12 : (t->tm_hour % 12));
	    break;

	    /* day of month */
	case 'd': stream_printf(s, "%2.2d", t->tm_mday);
	    break;
	case 'e': stream_printf(s, "%d", t->tm_mday);
	    break;

	    /* month */
	case 'm': stream_printf(s, "%2.2d", t->tm_mon + 1);
	    break;

	    /* year */
	case 'Y': stream_printf(s, "%4.4d", t->tm_year + 1900);
	    break;
	case 'y': stream_printf(s, "%2.2d", t->tm_year % 100);
	    break;
#ifdef HAVE_TM_ZONE
	    /* GMT offset */
	case 'G': stream_printf(s, "%0+3.3d%2.2d", (t->tm_gmtoff / 3600), (t->tm_gmtoff / 60) % 60);
	    break;

	    /* time zone */
	case 'Z': stream_printf(s, "%s", t->tm_zone);
	    break;
#endif
	    /* am|pm */
	case 'p': stream_printf(s, "%s", (t->tm_hour > 11) ? "PM" : "AM");
	    break;

	    /* weekday name */
	case 'A':
	case 'a':
	    if ((t->tm_wday >= 0) && (t->tm_wday <= 6))
		stream_printf(s, "%s", (c == 'a') ? WKDAYS_S[t->tm_wday] : WKDAYS_L[t->tm_wday]);
	    else
		stream_add_string(s, "???");
	    break;

	    /* month name */
	case 'B':
	case 'b':
	    if ((t->tm_mon >= 0) && (t->tm_mon <= 11))
		stream_printf(s, "%s", (c == 'b') ? MONTHS_S[t->tm_mon] : MONTHS_L[t->tm_mon]);
	    else
		stream_add_string(s, "???");
	    break;

	    /* literal $ */
	case '%': stream_add_char(s, '%');
	    break;

	default: stream_add_char(s, '%');
	    stream_add_char(s, *fmt);
	    break;
	}

	fmt++;
    }

    return empty_stream(s);
}

#else

char  *my_timesub(const char *fmt, time_t *seconds, int zone)
{
    time_t      i;
    struct tm  *t;
    char        tmp[MY_MAX_STRING+1];

    if (seconds == NULL)
	i = time(NULL);
    else
	i = *seconds;

    if (zone == TIMESUB_GMT)
	t = gmtime(&i);
    else
	t = localtime(&i);

    strftime(tmp, MY_MAX_STRING, fmt, t);

    return my_strdup(tmp);
}

#endif /* #ifndef HAVE_STRFTIME */

int Hazel_datecmp(const char *when, const char *ref)
{
     char *whenc, *refc;

     /** Hazel_datecmp(DATESTR when, DATESTR ref)
	 Return 1 if when is after ref,
	 return -1 if when is before ref,
	 or 0 if both dates are the same.

	 Datestrings are of the format YYYYMMDDHHMMSS.  Characters missing
	 from the tail of either date are assumed equal to the other.

	 Any '?' in when equals the corresponding character in ref.

	 If ref is NULL, use the current date and time.
     */

     refc = ref ? (char *)ref : my_strdatetime(NULL);

     for (whenc = (char *)when; *whenc && *refc; whenc++, refc++)
	  if (*whenc == '?')
	       continue;
	  else if (*whenc > *refc)
	       return 1;
	  else if (*whenc < *refc)
	       return -1;

     return 0;
}

int prodntok(const char *s, char c, char *b, size_t max)
{
    char    *p;
    size_t   i = 0;

    /** Read up to max characters of s into b, stopping at either the first
	occurence of c or the end of the string (or end of the line).
    */

    if (s == NULL)
	return -1;

    p = (char *)s;
    if (*p == '"')
	p++;

    for (; *p && (*p != c) && (i < max) && !my_iseol(*p); p++)
	b[i++] = *p;

    if ((i > 0) && (b[i-1] == '"'))
	b[i-1] = 0;

    b[i] = 0;

    return i;
}

void struntok(const char *s, char c)
{
    char  *p;

    /** Replace the null termination of the string with character c.
	This assumes strtok had previously removed it.  If not, this
	function could mutant the string into a dangerous pointer.
    */

    if (s == NULL)
	return;

    for (p = (char *)s; *p; p++)
	;

    *p = c;
}

char *strnth(const char *s, int n, char c)
{
    char  *p;

    /** Return a pointer to the n'th occurence of character c in the string.
	When n <= 0, return the original string.
    */

    /* just say no to segfaults */
    if (s == NULL)
	return NULL;

    /* the zero'th or less is the start of the string */
    if (n < 1)
	return (char *)s;

    for (p = (char *)s; *p; p++)
	if ((*p == c) && (!--n))
	    return p+1;

    return NULL;
}

int strquot(const char *line, SubString *sub, char *qopen, char *qclose)
{
    size_t   ql, q;
    char    *r, *bq = NULL, *eq = NULL, qo = 0, qc = 0, lc = 0;
    int      depth = 0;

    /*  1 if no opening quote */
    /* -1 and set Substring->beg if an opening quote but no closure */
    /*  0 and set SubString if success */
    /*  bounds read error if len(qclose) > len(qopen) */

    ql = strlen(qopen);

    for (r = (char *)line, lc = 0; !qc && *r; r++) {
	for (q = 0; q < ql; q++) {
	    if ((qopen[q] == *r) && (lc != '\\')) {
		bq = r;
		qo = *r;
		qc = qclose[q];
		depth = 1;
	    }
	}
	lc = *r;
    }

    if (bq == NULL)
	return 1;

    sub->beg = bq;

    for (r = bq + 1, lc = 0; *r; r++) {
	if ((qo != qc) && ((qo == *r) && (lc != '\\')))
	    depth++;
	else if ((qc == *r) && (lc != '\\')) {
	    depth--;

	    if (!depth) { eq = r; break; }
	}
	lc = *r;
    }

    if (eq == NULL)
	return -1;

    sub->end = eq;

    return 0;
}

/* Return a new string that is the substring of the src string before the 
 * stop character */
char *strdupuntil(const char *src, char *stop)
{
    char *dst = NULL, *tmp = NULL, *now = NULL;
    int   len = 0;

    if (src == NULL || stop == NULL)
	return my_strdup("");

    len = (size_t)stop - (size_t)src;
    if (len < 0)
	return my_strdup("");

    dst = stralloc(len);
    tmp = dst;

    for (now = (char *)src; (*now) && (now != stop); now++, tmp++)
	*tmp = *now;

    *tmp = MY_NULL_CHAR;

    return dst;
}

/* Return a new string that is the substring of the src string after the 
 * stop character. */
char *strdupfrom(const char *src, char *stop)
{
    char *dst = NULL, *tmp = NULL;
    char *now = NULL, *rnow = NULL, *end = NULL;
    int   len = 0;

    if (src == NULL || stop == NULL)
	return my_strdup("");

    len = (size_t)stop;
    if (len < 0)
	return my_strdup("");

    dst = stralloc(len);
    tmp = dst;
    end = (char *)src;

    /* move end to the end of src */
    end += (strlen(src) - 1);

    /* move rnow from the end of the string backwards until we get to the 
     * position of the stop pointer. */
    for (rnow = end; (*rnow) && rnow != stop; rnow--)
	;
    rnow++; /* skip over the stop char */

    /* copy from rnow to end of src into tmp */
    for (now = rnow; (*now); now++, tmp++)
	*tmp = *now;

    /* stick a '\0' at the end of tmp */
    *tmp = MY_NULL_CHAR;

    return dst;
}

#ifndef HAVE_VSNPRINTF

#ifndef WIN32
#warning "HAVE_VSNPRINTF is undefined"
#endif

int my_vsnprintf(char *p, size_t size, const char *fmt, va_list ap)
{
    char  *tmpbuff = NULL;
    int    truncated = 0, maxlen = 0;

    maxlen = size * 2;
    tmpbuff = stralloc(maxlen + 1);

    vsprintf(tmpbuff, fmt, ap);

    truncated = strlen(tmpbuff) - size;

    if (truncated > 0)
	tmpbuff[size] = 0;
    else
	truncated = 0;

    strncpy(p, tmpbuff, size);

    my_free(tmpbuff);

    return truncated;
}

#endif /* #ifndef HAVE_VSNPRINTF */

#ifdef HAVE_VSNPRINTF

int my_vsnprintf(char *p, size_t size, const char *fmt, va_list ap)
{
    return vsnprintf(p, size, fmt, ap);
}

#endif /* #ifdef HAVE_VSNPRINTF */

size_t my_fmtlen(const char *fmt)
{
    char    *p;
    size_t   len = 0, m_len = 0, c_len = 0;

    /* Return a 'safe' buffer size for the given printf-style format. */

    /* Start with double the format length. */

    len = strlen(fmt) * 2;

    for (p = (char *)fmt; *p; p++) {
	if (*p != '%')
	    continue;

	/* Increment */

	p++;

/*     printf("len = %d; c_len = %d; m_len = %d; p = \"%s\"; Got a percentage.\n", len, c_len, m_len, p); */

	/* initialize length for current conversion */

	m_len = c_len = 0;

/*     printf("len = %d; c_len = %d; m_len = %d; p = \"%s\"; Reset counters.\n", len, c_len, m_len, p); */

	/* slurp optional flags */

	while (strchr("#0- +'", *p) != NULL)
	    p++;

/*     printf("len = %d; c_len = %d; m_len = %d; p = \"%s\"; Slurped optional flags.\n", len, c_len, m_len, p); */

	/* grab optional width */

	if (isdigit(*p)) {
	    m_len = atoi(p);

	    while (isdigit(*p))
		p++;
	}

/*     printf("len = %d; c_len = %d; m_len = %d; p = \"%s\"; Slurped optional width.\n", len, c_len, m_len, p); */

	/* grab optional precision */

	if (*p == '.') {
	    p++;

	    while (isdigit(*p))
		p++;
	}

/*     printf("len = %d; c_len = %d; m_len = %d; p = \"%s\"; Slurped optional precision.\n", len, c_len, m_len, p); */

	/* grab optional numeric qualifiers */

	if (strchr("hlLqZ", *p) != NULL)
	    p++;

/*     printf("len = %d; c_len = %d; m_len = %d; p = \"%s\"; Slurped numeric qualifiers.\n", len, c_len, m_len, p); */

	if (!*p)
	    break;  /* we're done, dude */
	else if (strchr("diouxXeEfg", *p) != NULL) /* number */
	    c_len = 64;
	else if (strchr("c", *p) != NULL) /* character */
	    c_len = 1;
	else if (strchr("n%", *p) != NULL) /* literal or non-printing */
	    c_len = 0;
	else /* "assume the worst" */
	    c_len = MY_MAX_STRING;

/*     printf("len = %d; c_len = %d; m_len = %d; p = \"%s\"; Obtained safe conversion length.\n", len, c_len, m_len, p); */

	if (m_len > c_len)
	    c_len = m_len;

/*     printf("len = %d; c_len = %d; m_len = %d; p = \"%s\"; Done.\n", len, c_len, m_len, p); */

	len += c_len;
    }

    return len;
}

char *dupsprintf(const char *fmt, ...)
{
    va_list  ap;
    char    *newbuff;

    va_start(ap, fmt);
    newbuff = dupvsprintf(fmt, ap);
    va_end(ap);

    return newbuff;
}

char *dupvsprintf(const char *fmt, va_list args)
{
    size_t   safelen;
    char    *tmpbuff = NULL, *newbuff = NULL;

    /* JFS This is a big source of memory leaks */
    safelen = my_fmtlen(fmt);
    tmpbuff = stralloc(safelen + 1);

    my_vsnprintf(tmpbuff, safelen, fmt, args);

    tmpbuff[safelen] = 0;

    newbuff = my_strdup(tmpbuff);
    my_free(tmpbuff);

    return newbuff;
}

int chrcount(const char *string, char c)
{
    char *s;
    int   i = 0;

    /** Return total instances of `c' in `string'.
     */

    for (s = (char *)string; *s; s++)
	if (*s == c)
	    i++;

    return i;
}

char *chrsqz(const char *str, char s, char r)
{
    register char    c;
    bool_t           squeezed = FALSE;
    char            *o, *n;
    char            *scratch;

    scratch = stralloc(strlen(str));

    n = scratch;

    for (o = (char *)str; (c = *o); o++) {
	if (c != s) {
	    squeezed = FALSE;
	    *n++     = c;
	}
	else if (!squeezed) {
	    squeezed = TRUE;
	    *n++     = r;
	}
    }

    *n = MY_NULL_CHAR;

    n = my_strdup(scratch);

    my_free(scratch);

    return n;
}

char *strsuff(const char *big)
{
    char     *p;

    if (!big)
	 return NULL;

    p = strrchr(big, '.');
    if (!p)
	 return NULL;

    return ++p;
}

char *strstrip(const char *src, const char *goners)
{
    size_t     len, i;
    char      *p, *s;

    /** This wastes bytes equal to the number of characters stripped
	from the original string, unless it shrinks by more than half,
	in which case we free the working copy and return a duplicate.
    */

    len = strlen(src);
    s = stralloc(len);

    for (p = (char *)src, i = 0; *p; p++)
	if (!strchr(goners, *p))
	    s[i++] = *p;

    s[i] = 0;

    if (i < len / 2) {
	char *copy;

	copy = my_strdup(s);
	my_free(s);
	s = copy;
    }

    return s;
}

char *strstripc(const char *src, const char *keepers)
{
    size_t     len, i;
    char      *p, *s;

    /** As strstrip, but strip characters NOT in "keepers".
    */

    len = strlen(src);
    s = stralloc(len);

    for (p = (char *)src, i = 0; *p; p++)
	if (strchr(keepers, *p))
	    s[i++] = *p;

    s[i] = 0;

    if (i < len / 2) {
	char *copy;

	copy = my_strdup(s);
	my_free(s);
	s = copy;
    }

    return s;
}

/*
 * Based on the PHP function stripslashes(). Returns a copy of the input 
 * string with backslashes stripped off.
 * Double backslashes (\\) become a single backslash (\).
 */
char *stripslashes(const char *string)
{
    unsigned int pos, len;
    Stream    *s;
	
    len = strlen(string);
    if (!string || !*string || len <= 0)
	return "";

    s = new_stream(len);

    for (pos = 0; pos < len; pos++) {
	if (string[pos] == '\\') {
	    if (string[pos+1] == '\\') {
		stream_putc(s, string[pos]);
	        pos++;
	    } else {
		continue;
	    }
	} else {
	    stream_putc(s, string[pos]);
	}
    }
    stream_putc(s, '\0'); /* stick a \0 on the end of the string */

    return empty_stream(s);
}

/*
 * This function is based on the PHP function mysql_real_escape_string().
 * Given a character pointer and the length of the string this function will 
 * escape any backslash (\), single quote ('), double quote ("), 
 * and backtick (`), SQL NULL ('\x1a') chars by putting a backslash 
 * in front of them. Non-printable ascii characters are removed except 
 * whitespace chars (as defined by the isspace() function).
 * All non-ascii characters are preserved. (Is this bad?)
 *
 * Return a escaped copy of the passed in string.
 */
char *strescape(const char *in, size_t len)
{
    unsigned int inpos;
    Stream    *s;

    /* if in string is empty or invalid, return "" */
    if (!in || !*in || len <= 0)
        return "";

    s = new_stream(len * 2);

    for (inpos = 0; inpos < len; inpos++) {
	if (isascii(in[inpos])) {
	    if (isspace(in[inpos])) { /* if whitespace, leave it alone */
	        stream_putc(s, in[inpos]);
	    } else if (iscntrl(in[inpos])) { /* remove unprintable chars */
	        continue;
	    } else if (in[inpos] == '\\' || in[inpos] == '\'' || 
		in[inpos] == '\"' || in[inpos] == '`' || in[inpos] == '\x1a') {
	        stream_putc(s, '\\'); /* escape characters */
	        stream_putc(s, in[inpos]);
	    } else {
	        stream_putc(s, in[inpos]); /* pass the char through */
   	    }
	} else { /* non-ascii character */
	    stream_putc(s, in[inpos]); /* pass the char through */
	}
    }

    stream_putc(s, '\0'); /* stick a \0 on the end of the out string */

    return empty_stream(s);
}

/* replace any whitespace chars found with a space char */
char *replace_whitespace_with_space(const char *string)
{
     char      *ptr;
     Stream    *s;

     s = new_stream(strlen(string) * 2);

     for (ptr = (char *)string; *ptr; ptr++) {
	  if (isspace(*ptr))
	       stream_putc(s, ' ');
	  else
	       stream_putc(s, *ptr);
     }

     return empty_stream(s);
}

char *strsub(const char *subject, const char *search, const char *replace)
{
    size_t     sl;
    char      *ptr;
    Stream    *s;

    if (strstr(subject, search) == NULL)
	return my_strdup(subject);

    sl = strlen(search);
    s  = new_stream(strlen(subject));

    ptr = (char *)subject;

    while (*ptr) {
	if ((*ptr == *search) && strbeg(ptr, search)) {
	    stream_add_string(s, replace);
	    ptr += sl;
	}
	else {
	    stream_add_char(s, *ptr);
	    ptr++;
	}
    }

    return empty_stream(s);
}

char *strisub(const char *subject, const char *search, const char *replace)
{
    size_t     sl;
    char      *ptr;
    char       first;
    Stream    *s;

    if (my_stristr(subject, search) == NULL)
	return my_strdup(subject);

    sl = strlen(search);
    s  = new_stream(strlen(subject));

    first = toupper(*search);

    ptr = (char *)subject;

    while (*ptr) {
	if ((toupper(*ptr) == first) && stribeg(ptr, search)) {
	    stream_add_string(s, replace);
	    ptr += sl;
	}
	else {
	    stream_add_char(s, *ptr);
	    ptr++;
	}
    }

    return empty_stream(s);
}

int strsum(const char *s)
{
    register char *p;
    register int   sum = 0;

    for (p = (char *)s; *p; p++)
	sum += *p;

    return sum;
}

bool_t str_is_all_caps(char *str)
{
    while(*str) {
	if (!isalpha(*str)) {
		str++;
		continue;
	}
		
	if (!isupper(*str))
	    return FALSE;
	str++;
    }

    return TRUE;
}

char  *hazel_strdup(const char *source)
{
#ifndef HAVE_STRDUP
    char   *new_str = NULL;
    size_t  maxlen = 0;

    maxlen = strlen(source);
    new_str = stralloc(maxlen+1);
    strncpy(new_str, source, maxlen);

    return new_str;
#else
    return (char *)strdup(source);
#endif /* #ifndef HAVE_STRDUP */
}

char *my_stristr(const char *big, const char *little)
{
    char c;

    c = my_tolower(*little);

    for (; *big; big++) {
	if ((my_tolower(*big) == c) && stribeg(big, little))
	    return (char *)big;
    }
    return NULL;
}

bool_t strisame(const char *one, const char *two)
{
    if (!one || !two)
	return 0;

    for (; *one && *two; one++, two++)
	if (toupper(*one) != toupper(*two))
	    return 0;

    return !(*one || *two);
}


bool_t strsame(const char *one, const char *two)
{
    if (!one || !two)
	return 0;

    for (; *one && *two; one++, two++)
	if (*one != *two)
	    return 0;

    return !(*one || *two);
}

bool_t strwhite(const char *s)
{
    /** Return true if given string contains no non-space characters.
     */

    if ((s == NULL) || (!*s))
	return TRUE;

    for (; *s; s++)
	if (!isspace(*s))
	    return FALSE;

    return TRUE;
}

char *chrsub(char *string, char s, char r)
{
    char  *p;

    for (p = string; *p; p++)
	if (*p == s)
	    *p = r;

    return string;
}

char *chrisub(char *string, char s, char r)
{
    char  *p;

    s = toupper(s);

    for (p = string; *p; p++)
	if (toupper(*p) == s)
	    *p = r;

    return string;
}

char *squeeze_nl(char *string)
{
    chrsub(string, CR_TOK, ' ');
    chrsub(string, LF_TOK, ' ');

    return string;
}

char  *escape_nl(char *string)
{
    chrsub(string, CR_TOK, CR_SUB);
    return chrsub(string, LF_TOK, LF_SUB);
}

char  *unescape_nl(char *string)
{
    chrsub(string, CR_SUB, CR_TOK);
    return chrsub(string, LF_SUB, LF_TOK);
}

char *triml(char *shaggy, char hair)
{

    if (!(*shaggy))
	return shaggy;

    while (*shaggy == hair)
	shaggy++;

    return shaggy;
}

char *trim(char *shaggy, char hair)
{
    shaggy = triml(shaggy, hair);
    shaggy = trimr(shaggy, hair);

    return shaggy;
}

char *triml_ws(char *shaggy)
{

    if (!(*shaggy))
	return shaggy;

    while (isspace(*shaggy))
	shaggy++;

    return shaggy;
}

char *triml_nl(char *shaggy)
{

    if (!(*shaggy))
	return shaggy;

    while (((*shaggy == 10) || (*shaggy == 13)))
	shaggy++;

    return shaggy;
}

char *trimr_nl(char *shaggy)
{
    size_t  sl = strlen(shaggy);
    char   *p;

    if (sl < 1)
	return shaggy;

    p = shaggy + sl - 1;

    for (; (p >= shaggy) && ((*p == 10) || (*p == 13)); p--)
	*p = MY_NULL_CHAR;

    return shaggy;
}

char *chop_nl(char *shaggy)
{
    size_t  sl = strlen(shaggy);
    char   *p;

    if (sl < 1)
	return shaggy;

    p = shaggy + sl - 1;

    for (; (p >= shaggy) && ((*p == 10) || (*p == 13)); p--)
	*p = MY_NULL_CHAR;

    return shaggy;
}

char *trimr(char *shaggy, char hair)
{
    size_t    sl = strlen(shaggy);
    char     *p;

    if (sl < 1)
	return shaggy;

    p = shaggy + sl - 1;

    for (; (p >= shaggy) && (*p == hair) ; p--)
	*p = MY_NULL_CHAR;

    return shaggy;
}

char *trimr_ws(char *shaggy)
{
    size_t    sl = strlen(shaggy);
    char     *p;

    if (sl < 1)
	return shaggy;

    p = shaggy + sl - 1;

    for (; (p >= shaggy) && (isspace(*p)); p--)
	*p = MY_NULL_CHAR;

    return shaggy;
}

char *trim_ws(char *shaggy)
{
    shaggy = triml_ws(shaggy);
    shaggy = trimr_ws(shaggy);

    return shaggy;
}

/*
 * given a character pointer and a char go to the
 * last char in the string (1 before '\0'). If it is 
 * the same as the passed in char shorten the string
 * by 1 and return it, else return the original string.
 *
 * Return char pointer to the string always
 */
char *maybe_trim_trailing_char(char *shaggy, char hair)
{
    char *p;
    
    if (!*shaggy)
        return shaggy;
    
    p = strchr(shaggy, '\0');
    p--;
    if (*p == hair)
        *p = '\0';

    return shaggy;
}

char *UPPERCASE(char *midget)
{
    char *p;

    for (p = midget; *p; p++)
	*p = toupper(*p);

    return midget;
}

char *lowercase(char *giant)
{
    char *p;

    for (p = giant; *p; p++)
	*p = my_tolower(*p);

    return giant;
}

char  *Hazel_Capitalize_words(char *midget)
{
    char   *p;
    bool_t  capit = TRUE;

    for (p = midget; *p; p++) {
	 if (isalnum(*p) && capit) {
	      *p = toupper(*p);
	      capit = FALSE;
	 }
	 else if (isspace(*p)) {
	      capit = TRUE;
	 }
    }

    return midget;
}

char  *Hazel_Capitalize_sentences(char *midget)
{
    char   *p;
    bool_t  capit = TRUE;

    for (p = midget; *p; p++) {
	 if (isalnum(*p) && capit) {
	      *p = toupper(*p);
	      capit = FALSE;
	 }
	 else if ((*p == '!') || (*p == '?') || (*p == '.')) {
	      capit = TRUE;
	 }
    }

    return midget;
}

char  *fixwidth_left(const char *src, int width, char padchar)
{
    bool_t   choppit = TRUE;
    char    *dst;
    size_t   len = 0, i;

    if (width < 0) {
	choppit =  FALSE;
	width   = -width;
    }

    len = strlen(src);

    if ((!width) || (len == width) || ((len > width) && !choppit))
	return my_strdup(src);
    else if (len > width)
	return strdupuntil(src, (char *)src+width);

    dst = stralloc(width);

    for (i = 0; i < width; i++) {
	if (i >= len)
	    dst[i] = padchar;
	else
	    dst[i] = src[i];
    }

    dst[width] = 0;

    return dst;
}

char  *fixwidth_right(const char *src, int width, char padchar)
{
    bool_t   choppit = TRUE;
    char    *dst;
    size_t   len = 0, pad = 0, i;

    if (width < 0) {
	choppit =  FALSE;
	width   = -width;
    }

    len = strlen(src);

    if ((!width) || (len == width) || ((len > width) && !choppit))
	return my_strdup(src);
    else if (len > width)
	return my_strdup(src + (len - width));

    dst = stralloc(width);
    pad = width - len;

    for (i = 0; i < width; i++) {
	if (i < pad)
	    dst[i] = padchar;
	else
	    dst[i] = src[i-pad];
    }

    dst[width] = 0;

    return dst;
}

bool_t is_blankline(const char *s)
{
    char  *p;

    /* Return TRUE if the line contains only newline characters (10 or 13);
       Returns FALSE for an empty string.  */

    for (p = (char *)s; *p; p++)
	if (!my_iseol(*p))
	    return FALSE;

    return (p == s) ? FALSE : TRUE;
}

bool_t is_true(const char *s)
{

    if (is_numeric(s))
	return atof(s) ? TRUE : FALSE;
    else
	return (*s) ? TRUE : FALSE;
}

bool_t is_numeric(const char *s)
{
    char   got_point = 0;

    if (!(*s))
	return FALSE;
    if ((*s == '-') || (*s == '+'))
	s++;

    if (!(*s))
	return FALSE;

    while (*s) {
	if (*s == '.') {
	    if (got_point)
		return FALSE;

	    got_point = 1;
	}
	else if ((*s < '0') || (*s > '9')) {
	    return FALSE;
	}

	s++;
    }

    return TRUE;
}

bool_t strbeg(const char *big, const char *little)
{

    for (; *little; ++big, ++little)
	if (*big != *little)
	    return FALSE;

    return TRUE;
}

bool_t stribeg(const char *big, const char *little)
{

    for (; *little; ++big, ++little)
	if (toupper(*big) != toupper(*little))
	    return FALSE;

    return TRUE;
}

char *my_strend(const char *big, const char *little)
{
    int  offset;

    offset = strlen(big) - strlen(little);

    if (offset < 0)
	return FALSE;

    return strsame(big + offset, little) ? (char *)(big + offset) : (char *)0;
}

char *striend(const char *big, const char *little)
{
    int  offset;

    offset = strlen(big) - strlen(little);

    if (offset < 0)
	return FALSE;

    return strisame(big + offset, little) ? (char *)(big + offset) : (char *)0;
}

char  *strword(const char *line, const char *word)
{
    char    *fb  = NULL, *fl = NULL;
    size_t   sl  = strlen(word);

    for (fl = (char *)line; (fb = strstr(fl, word)) != NULL; fl = fb + 1) {
	if (fb == line)
	    ; /* beginning of line */
	else if (isalnum(*(fb-1)) || (*(fb-1) == '_'))
	    continue; /* a word character [A-Za-z0-9_] */

	if (isalnum(*(fb + sl)) || (*(fb + sl) == '_'))
	    continue;

	break;
    }

    return fb;
}

char  *strwordbeg(const char *line, const char *word)
{
    char    *fb  = NULL, *fl = NULL;

    for (fl = (char *)line; (fb = strstr(fl, word)) != NULL; fl = fb + 1) {
	if (fb == line)
	    ; /* beginning of line */
	else if (isalnum(*(fb-1)) || (*(fb-1) == '_'))
	    continue; /* a word character [A-Za-z0-9_] */

	break;
    }

    return fb;
}

char  *strwordend(const char *line, const char *word)
{
    char    *fb  = NULL, *fl = NULL;
    size_t   sl  = strlen(word);

    for (fl = (char *)line; (fb = strstr(fl, word)) != NULL; fl = fb + 1) {
	if (isalnum(*(fb + sl)) || (*(fb + sl) == '_'))
	    continue;

	break;
    }

    return fb;
}

char *striword(const char *line, const char *word)
{
    char    *fb  = NULL, *fl = NULL;
    size_t   sl  = strlen(word);

    for (fl = (char *)line; (fb = my_stristr(fl, word)) != NULL; fl = fb + 1) {
	if (fb == line)
	    ; /* beginning of line */
	else if (isalnum(*(fb-1)) || (*(fb-1) == '_'))
	    continue; /* a word character [A-Za-z0-9_] */

	if (isalnum(*(fb + sl)) || (*(fb + sl) == '_'))
	    continue;

	break;
    }

    return fb;
}

char  *striwordbeg(const char *line, const char *word)
{
    char    *fb  = NULL, *fl = NULL;

    for (fl = (char *)line; (fb = my_stristr(fl, word)) != NULL; fl = fb + 1) {
	if (fb == line)
	    ; /* beginning of line */
	else if (isalnum(*(fb-1)) || (*(fb-1) == '_'))
	    continue; /* a word character [A-Za-z0-9_] */

	break;
    }

    return fb;
}

char  *striwordend(const char *line, const char *word)
{
    char    *fb  = NULL, *fl = NULL;
    size_t   sl  = strlen(word);

    for (fl = (char *)line; (fb = my_stristr(fl, word)) != NULL; fl = fb + 1) {
	if (isalnum(*(fb + sl)) || (*(fb + sl) == '_'))
	    continue;

	break;
    }

    return fb;
}

char *float_as_dollar_string(double f)
{
    static char    scratch[64];
    double         rounded;
    int            lastindex;

/*   sprintf(scratch, "%.2f", f); */
/*   return scratch; */

    sprintf(scratch, "%.3f", f);

    lastindex = strlen(scratch) - 1;
    if (lastindex < 0) {
	; /* oif! */
    } else if (scratch[lastindex] != '5') {
	sprintf(scratch, "%.2f", f);
    } else {
	scratch[lastindex] = '6';
	rounded = atof(scratch);
	sprintf(scratch, "%.2f", rounded);
    }

    return scratch;
}


/*     while ((i = line.length()) > WRAP_COL) { */
/*       spc = line.lastIndexOf(' ', WRAP_COL); */
/*       w = (spc > SPACE_COL) ? spc : WRAP_COL; */
/*       mud_win.appendText(NEWLINE + line.substring(0,w)); */
/*       line = line.substring(w); */
/*     } */


char *strwrap(const char *line, int wrapcol, int spacecol, int fixwidth, 
    char padchar, const char *prefix, const char *postfix, const char *eol)
{
    char     *n, *o, *tmp_str;
    char      c;
    int       i, w = -1;
    Stream   *s;

    /* sanity check */
    if (wrapcol < 10)
	wrapcol = 80;

    /* make a local copy of the line */
    o = my_strdup(line);

    /* save some trouble */
    if ((strlen(line) < wrapcol) && !fixwidth && (prefix == NULL) && (postfix == NULL))
	return o;

    /* zero-index the wrap column */
    wrapcol--;

    /* default to 25% of the line */
    if (spacecol < 0)
	spacecol = wrapcol - (wrapcol / 4);

    s = new_stream(strlen(line));
    n = o;

    while (strlen(n) > wrapcol) {
	if ((i = strlidx(n, ' ', wrapcol)) > spacecol)
	    w = i;
	else
	    w = wrapcol;

	c = n[w];
	n[w] = 0;

	if (prefix != NULL)
	    stream_puts(s, prefix);

	if (fixwidth && (w != wrapcol)) {
	    tmp_str = fixwidth_left(n, wrapcol, padchar);
	    stream_puts(s, tmp_str);
	    my_free(tmp_str);
	}
	else
	    stream_puts(s, n);

	if (postfix != NULL)
	    stream_puts(s, postfix);

	stream_puts(s, eol);

	/* restore the extracted wrap character */
	n[w] = c;

	/* skip over a space */
	/* if (c == ' ') w++; */

	n = triml_ws(n + w);
    }


    if (prefix != NULL)
	stream_puts(s, prefix);

    if (fixwidth) {
	tmp_str = fixwidth_left(n, wrapcol, padchar);
	stream_puts(s, tmp_str);
	my_free(tmp_str);
    }
    else
	stream_puts(s, n);

    if (postfix != NULL)
	stream_puts(s, postfix);

    my_free(o);
    return empty_stream(s);
}

int strlidx(const char *s, char c, int start)
{
    int i = strlen(s) - 1;

    if (start < i)
	i = start;

    while ((i >= 0) && (s[i] != c))
	i--;

    return i;
}

/*
* Break the given string `s' into a key and value pairs delimited
* by any of the characters in `delim', after stripping all text
* after and including the given `comment_char'.  Place the result
* into the given ColonBlow structure `f'. A comment character is
* ignored if the preceding character is a backslash.
*
* Return 0 or -1
*/
int explode_colon(char *delim, char comment_char, char *s, ColonBlow *f)
/* comment_char should be a *char instead of just a char in case
   of multicharacter comment characters such as // (JFS) */
{
    register int    i, j, p;
    char           *r, *comment = NULL;
    bool_t          gotcomment = FALSE;

    for (i = j = p = 0; s[i]; i++, j++) {
	if (s[i] == comment_char) {
	    if (p == '\\')
		s[--j] = p = s[i];
	    else {
		 gotcomment = TRUE;
		 break;
	    }
	}
	else
	    s[j] = p = s[i];
    }
    s[j] = 0;

    if (gotcomment) {
	 /* save the comment */
	 comment  = s;
	 comment += j;
	 comment++;
    }

/*     r = comment_char ? strchr(s, comment_char) : NULL; */
/*     if (r) */
/* 	*r = 0; */

    r = delim[1] ? strpbrk(s, delim) : strchr(s, *delim);
    if (!r)
	return -1;

    *r = 0;

    f->key     = UPPERCASE(trim_ws(s));
    f->val     = trim_ws(r+1);
    f->comment = gotcomment ? trimr_ws(comment) : NULL;

    return 0;
}

/**************************************************************************/
/***** Streams ************************************************************/
/**************************************************************************/

/** These Streams are `inspired' by the LambdaMOO structure of the same
    name.  Function names were changed to be orthogonal with traditonal
    file IO methods, the stream_printf method was added, and empty_stream
    was added to dump the contents and free the structure.
 */

Stream *new_stream(int size)
{
    Stream *s;

    s = my_malloc(sizeof(Stream));

    s->buf = my_malloc(size + 1);
    s->len = size;
    s->pos = 0;

    return s;
}

void grow_stream(Stream *s, size_t b)
{
    char   *newbuf;

    newbuf = my_malloc(b + 1);

    memcpy(newbuf, s->buf, s->pos);
    my_free(s->buf);

    s->buf = newbuf;
    s->len = b;
}

void stream_putc(Stream *s, char c)
{
    if (s->pos + 1 >= s->len)
	grow_stream(s, s->pos + 8*sizeof(char));

    s->buf[s->pos++] = c;
}

void stream_puts(Stream *s, const char *str)
{
    size_t   len;

    len = strlen(str);
    if (s->pos + len >= s->len) {
	int newlen;

	newlen = s->len * 2;
	if (newlen <= s->pos + len)
	    newlen = s->pos + len + 1;

	grow_stream(s, newlen);
    }

    strcpy(s->buf + s->pos, str);
    s->pos += len;
}

void stream_printf(Stream *s, const char *fmt, ...)
{
    va_list  ap;
    char    *newbuff;

    va_start(ap, fmt);
    newbuff = dupvsprintf(fmt, ap);
    va_end(ap);

    stream_puts(s, newbuff);
    my_free(newbuff);
}

void free_stream(Stream *s)
{
    my_free(s->buf);
    my_free(s);
}

char *reset_stream(Stream *s)
{
    s->buf[s->pos] = 0;
    s->pos = 0;

    return s->buf;
}

char *empty_stream(Stream *s)
{
    char *str = NULL;

    s->buf[s->pos] = 0;
    str = my_strdup(s->buf);
    free_stream(s);

    return str;
}


/**************************************************************************/
/***** Text Structures, Lists of Strings **********************************/
/**************************************************************************/
TextString *new_textstring(char *value)
{
    TextString *ts;

    ts       = my_malloc(sizeof(TextString));
    ts->v    = value;
    ts->prev = NULL;
    ts->next = NULL;

    return ts;
}

void free_textstring(TextString *doomed)
{
    my_free(doomed->v);
    my_free(doomed);
}

Text *new_text(char *first)
{
    Text  *t;

    t = my_malloc(sizeof(Text));

    t->first = NULL;
    t->last  = NULL;

    if (first != NULL)
	text_addstring(t, first);

    return t;
}

void free_text(Text *doomed)
{
     text_erase(doomed);
     my_free(doomed);
}

void text_erase(Text *t)
{
    TextString *ts, *next = NULL;

    for (ts = t->first; ts; ts = next) {
	next = ts->next;
	free_textstring(ts);
    }

    t->first = t->last = NULL;
}

void text_addstring(Text *t, char *s)
{
    TextString *ts, *last;

    ts   = new_textstring(s);
    last = t->last;

    if (last == NULL) {
	t->first   = ts;
	t->last    = ts;
    }
    else {
	last->next = ts;
	ts->prev   = last;
	t->last    = ts;
    }

}

char *text_tostring(Text *t)
{
    Stream      *s;
    TextString  *ts;

    s = new_stream(256);

    for (ts = t->first; ts != NULL; ts = ts->next)
	stream_add_string(s, ts->v);

    return empty_stream(s);
}

void text_delete(Text *t, TextString *doomed)
{
    TextString  *ts;

    for (ts = t->first; ts != NULL; ts = ts->next) {
	if (ts != doomed)
	    continue;

	if (ts == t->first)
	    t->first = ts->next;
	if (ts == t->last)
	    t->last = ts->prev;

	if (ts->prev)
	    ts->prev->next = ts->next;
	if (ts->next)
	    ts->next->prev = ts->prev;

	/* I think I should be freeing the element here, but am too busy */
	/* to check to make sure right now. */

	break;
    }

    return;
}


size_t text_length(Text *t)
{
    TextString  *ts;
    size_t       len = 0;

    for (ts = t->first; ts != NULL; ts = ts->next)
	len++;

    return len;
}

int text_fprint(FILE *fp, Text *t)
{
    TextString  *ts;
    char        *p;
    int          bytes_output = -1;

    for (ts = t->first; ts != NULL; ts = ts->next) {

	for (p = ts->v; *p; p++) {
	    fputc(*p, fp);
	    bytes_output++;
	}
    }

    return bytes_output;
}

int text_fprint_userfile(FILE *fp, Text *t)
{
    TextString  *ts;
    char        *p;
    int          bytes_output = -1;

    for (ts = t->first; ts != NULL; ts = ts->next) {

	for (p = ts->v; *p; p++) {
	    /* I really hate doing this, but I suspect user files are getting corrupted
	     * and I need to know where the end truly is -- 20071101                   meb */
	    if (strsame(p, "___EOU____\n")) goto DONE_WRITING;
	    fputc(*p, fp);
	    bytes_output++;
	}
    }

DONE_WRITING:

    return bytes_output;
}

Text *break_text(Text *t)
{
    Text        *broken;
    TextString  *ts;
    Stream      *orphan;
    char        *p, *r, *append_str;

    /** Return a new text structure representing the one passed with
	each logical line (terminated by ASCII 10) occupying a single
	TextString element.

	Lines with DOS ("\r\n") or Unix ("\n") EOL will be stripped of
	all those newline characters.  (Multiple newlines result in
	multiple TextString entries.)

	Mac-style lines ("\r") will not be recognized.  You'll get one
	great big TextString.
    */

    broken = new_text(NULL);
    orphan = NULL;

    for (ts = t->first; ts != NULL; ts = ts->next) {
	p = ts->v;

	/* A string without any EOL whatsoever is likely residue from */
	/* the HZML renderer, so we skip it. */
	if (!*p)
	    continue;

	/* Chunk the line into newline-terminated TextStrings. */
	for (r = strchr(p, '\n'); r != NULL; ) {
	    if ((p != r) && (*(r-1) == '\r'))
		append_str = strdupuntil(p, r-1);
	    else
		append_str = strdupuntil(p, r);

	    if (orphan != NULL) {
		/* Dump the string to be appended into the orphan */
		/* stream, then free the appended text. */
		stream_puts(orphan, append_str);
		my_free(append_str);

		/* Re-assign the emptied stream as the string to */
		/* append below. */
		append_str = empty_stream(orphan);

		/* NULL the orphan.  We're caught up. */
		orphan = NULL;
	    }

	    text_addstring(broken, append_str);

	    /* Don't add an extra blank TextString. */
	    p = r+1;
	    if (*p)
		r = strchr(p, '\n');
	    else
		r = p = NULL;
	}

	/* If we have something left after processing all newlines, */
	/* then we need to add it to an orphaned stream of text  */
	/* waiting for the next newline. */
	if (p == NULL)
	    ;
	else if (orphan == NULL)
	    stream_puts(orphan = new_stream(64), p);
	else
	    stream_puts(orphan, p);
    }

    /* Add remaining orphaned text as the final TextString member. */
    if (orphan != NULL)
	text_addstring(broken, empty_stream(orphan));

    return broken;
}

Text *to_words(const char *line, char delim)
{
    Text  *t;
    char  *dup, *p, *r;

    t = new_text(NULL);

    /* 970215: Return NULL Text if no line. */

    if (!line || !(*line))
	return t;

    dup = my_strdup(line);

    if (!delim) {
	text_addstring(t, dup);

	return t;
    }

    p = dup;

    /* 970215: Trim off leading delimiters. */

    while (*p == delim)
	p++;

    do {

	r = strchr(p, delim);
	if (!r) {
	    text_addstring(t, my_strdup(p));
	    break;
	}

	while (*r == delim)
	    *r++ = MY_NULL_CHAR;

	text_addstring(t, my_strdup(p));

	p = r;

    } while ((r) && (*r));


    my_free(dup);

    return t;
}



/**************************************************************************/
/***** Proprietary String En/decryption Routines **************************/
/**************************************************************************/
char *Hazel_random_word(size_t len)
{
     const char *vowels     = "aeiou";
     const char *consonants = "bcdfghjklmnpqrstvwxyz";
     char       *word, c;
     int         mode, i;

     mode = time(NULL) % 2;
     word = stralloc(len);

     my_srandom(-1);

     for (i = 0; i < len; i++) {
	  if ((mode = !mode))
	       c = vowels[my_random(5)];
	  else
	       c = consonants[my_random(21)];
    
	  word[i] = c;
     }
     word[i] = 0;

     return word;
}


rand_t qrand(rand_t m)
{
    /** qrand(m) => [1..m]

	Taken directly from man rand(3).
     */

    if (m < 1)
	m = RAND_MAX-1;

    return 1+(int)((float)m * rand() / (RAND_MAX + 1.0));
}

rand_t my_random(rand_t m)
{
/*     rand_t r; */

    /** my_random(m) => [0..m-1]
     */

    return qrand(m)-1;
/*     my_srandom(-1); */
/*     r = rand(); */
/*     return (m > 0) ? ((rand_t)r % m) ((rand_t)r); */
}

void my_srandom(int s)
{
    static int seed = 0, calls = 0;

/** MOO test: ;;f = 123.45678; return {f, toint((f - floor(f)) * 100000.0)} **/
    if (!seed)
	 seed = getpid(); /* time(NULL); */

    seed += ++calls;

    if (s > 0)
	seed += s;

    srand(abs(seed));
}

char *my_encrypt_string(const char *string, const char *seed)
{
    size_t     old_len = strlen(string), seed_len = strlen(seed), new_len = 0;
    int        junk_interval, addit_offset, addit_value, oi, ni;
    char      *encrypted_string = NULL, *r = NULL;

    /* original string should be <= 24 characters and all uppercase alnum */

    if (old_len > 24)
	return NULL;

    new_len       = MY_ENCRYPTED_LENGTH;
    junk_interval = my_random(5) + 3;

    addit_offset = my_random(old_len - 1) + 4;
    addit_value  = my_random(25 - old_len) + 1;

/*  printf("encrypt-addit-offset: %d\n", addit_offset); */
/*  printf(" encrypt-addit-value: %d\n", addit_value);  */

    encrypted_string    = stralloc(new_len);
    encrypted_string[0] = seed[addit_offset];
    encrypted_string[1] = seed[old_len];
    encrypted_string[2] = seed[junk_interval];

    for (oi = 0, ni = 3; (oi < old_len) && (ni < new_len); ni++) {
	if (ni == addit_offset) {
	    encrypted_string[ni] = seed[addit_value];
	} else if (ni % junk_interval) {
	    r = strchr(INDEX_CRYPT_SEED, string[oi]);

	    if (r == NULL)
		encrypted_string[ni] = string[oi];
	    else
		encrypted_string[ni] = seed[(r - INDEX_CRYPT_SEED) + oi + addit_value];

	    oi++;
	} else {
	    encrypted_string[ni] = seed[my_random(seed_len)];
	}
    }

    while (ni < new_len)
	encrypted_string[ni++] = seed[my_random(seed_len)];

    encrypted_string[new_len] = MY_NULL_CHAR;

    return encrypted_string;
}

char *my_decrypt_string(const char *string, const char *seed)
{
    size_t     old_len = strlen(string), new_len;
    int        junk_interval, addit_offset, addit_value, oi, ni;
    char      *decrypted_string, *r;

    if ((r = strchr(seed, string[0])) == NULL)
	return NULL;
    addit_offset = r - seed;

    if (addit_offset >= old_len)
	return NULL;

    if ((r = strchr(seed, string[addit_offset])) == NULL)
	return NULL;
    addit_value = r - seed;

    if ((r = strchr(seed, string[1])) == NULL)
	return NULL;
    new_len = r - seed;

    if ((r = strchr(seed, string[2])) == NULL)
	return NULL;
    junk_interval = r - seed;

    decrypted_string = stralloc(new_len);

    for (oi = 3, ni = 0; (oi < old_len) && (ni < new_len); oi++) {
	if (oi == addit_offset)
	    continue;
	else if (oi % junk_interval) {
	    r = strchr(seed, string[oi]);

	    if (r == NULL)
		decrypted_string[ni] = string[oi];
	    else
		decrypted_string[ni] = INDEX_CRYPT_SEED[(r - seed) - (ni + addit_value)];

	    ni++;
	}
    }

    decrypted_string[new_len] = MY_NULL_CHAR;

    return decrypted_string;
}

/*
 * This encryption routine takes a string of any length, a seed of characters
 * allowed in the encrypted string, and a 'base'. For a seed of [A-Z0-9],
 * the base should be between 10 and 35 inclusive. For a seed which also 
 * allows lowercase characters, the base may be anywhere from 10 to 61
 * inclusive.
 */
char *my_encrypt_string_2(const char *dec, const char *seed, int base)
{
    char  *index;
    char  *based, *enc, *p, *r;
    int    randoff, i, seedlen, lastind, o;

    if (dec == NULL)
	return NULL;

    seedlen = strlen(seed);
    if (base > seedlen)
	return NULL;

    index = my_strdup(seed);
    qsort(index, seedlen, sizeof(char), my_qsort_func);

    based = encode_baseXX_string(dec, base);
    if (based == NULL)
	return NULL;

    enc     = stralloc(strlen(based) + 2);

    randoff = my_random(0) % seedlen;

    enc[0]  = seed[randoff];
    enc[1]  = traverse_string(seed, base, randoff, FALSE);

    /*  printf("traverse_string(seed = \"%s\", base = %d, randoff = %d, FALSE) = '%c'\n", seed, base, randoff, enc[1]); */
    /*  printf("decode-start = %d;\n", strchr(seed, enc[1]) - seed); */
    /*  printf("randoff = %d; base = %d;\n", randoff, base); */
    /*  printf("based = \"%s\";\n", based); */

    for (p = based, i = 2, lastind = 0; *p; p++, i++) {
	r = strchr(index, *p);

	if (r == NULL)
	    enc[i] = UNKNOWN_CHAR;
	else {
	    o       = ((r - index) + randoff + i + lastind);
	    enc[i]  = traverse_string(seed, 0, o, FALSE);
	    lastind = o;
	}
    }

    enc[i] = 0;

    my_free(based);
    my_free(index);

    return enc;
}

char *my_decrypt_string_2(const char *enc, const char *seed)
{
    char   c;
    char  *index;
    char  *based, *dec, *p, *r;
    int    base, randoff, i, seedlen, lastind, o, idx, elen;

    if (!enc || !*enc)
	return NULL;

    seedlen = strlen(seed);

    index = my_strdup(seed);
    qsort(index, seedlen, sizeof(char), my_qsort_func);

    elen = strlen(enc);
    dec = stralloc(elen);  /* lazy allocation */

    r = strchr(seed, enc[0]);
    if (!r)
	return NULL; /* fucked up random offset */

    randoff = r - seed;

    r    = strchr(seed, enc[1]);
    c    = traverse_string(seed, r - seed, -randoff, FALSE);
    /*  printf("traverse_string(seed = \"%s\", r - seed = %d, -randoff = %d, FALSE) = '%c'\n", seed, r - seed, -randoff, c); */

    r    = strchr(seed, c);
    base = r - seed;  /* c is always within seed */
    /*  printf("randoff = %d; base = %d;\n", randoff, base); */

    for (p = (char *)enc+2, i = 0, lastind = 0; *p && (i < elen); p++, i++) {
	if (*p == UNKNOWN_CHAR) {
	    dec[i] = UNKNOWN_CHAR;
	}
	else if ((r = strchr(seed, *p)) == NULL) {
	    dec[i] = UNKNOWN_CHAR;
	}
	else {
	    o      = randoff + i + 2 + lastind;
	    c      = traverse_string(seed, r - seed, -(o), FALSE);
	    idx    = strcindex(seed, c);
/* 	    printf("dec[%d] = index[%d];\n", i, idx-1); */
	    if (!idx)
		 break;

	    dec[i] = index[idx-1];
	    lastind = o + (idx-1);
	}
    }

    dec[i] = 0;

    /*  printf("dec = \"%s\";\n", dec); */

    based = decode_baseXX_string(dec, base);
    if (based == NULL)
	return NULL;

    my_free(dec);
    my_free(index);

    return based;
    /*  return my_strdup(enc); */
}


char *decode_baseXX_string(const char *enc, int base)
{
    size_t  l;
    char    based[8];
    char   *dec, *p, *q;

    if ((base > MAX_ENCODING_BASE) || (base < MIN_ENCODING_BASE))
	return NULL;
    if ((l = strlen(enc)) % 2)
	return NULL;

    dec = stralloc(l / 2);

    for (p = (char *)enc, q = dec; *p; p += 2) {
	strncpy(based, p, 2);
	based[2] = 0;
	/*    *q++ = (char)strtol(based, NULL, base); */
	*q++ = (char)baseXX_string_to_int(based, base);
    }

    *q = 0;

    return dec;
}

char *encode_baseXX_string(const char *dec, int base)
{
    char   *enc, *p;

    if ((base > MAX_ENCODING_BASE) || (base < MIN_ENCODING_BASE))
	return NULL;

    enc    = stralloc(strlen(dec) * 2);
    enc[0] = 0;

    for (p = (char *)dec; *p; p++) {
/*     sprintf(based, "%2.2X", *p); strcat(enc, based); */
	strcat(enc, int_to_baseXX_string(*p, base));
    }

    return enc;
}

char *Hazel_strreverse(const char *s)
{
     char  *n;
     int    l, j;

     /** Returns a new string containing characters in the reverse order
	 they appear in the passed string.  Eg. "foo" => "oof"
     **/

     l = strlen(s);
     n = stralloc(l);

     for (j = 0, l--; l >= 0; l--, j++)
	  n[j] = s[l];

     n[j] = 0;

     return n;
}

char *Hazel_tobaseXX(int x, int base)
{
     Stream  *s;
     int      i;
     char    *dumped, *reversed;

     if (x < 0)
	  return NULL;
     else if ((base > MAX_ENCODING_BASE) || (base < MIN_ENCODING_BASE))
	  return NULL;

     s = new_stream(base);

     while (x) {
	  i = x % base;
	  stream_putc(s, BASE_ALPHA[((i>base) ? base : i)]);
	  x /= base;
     }

     dumped = empty_stream(s);
     reversed = Hazel_strreverse(dumped);
     my_free(dumped);

/*      hzdebug("frombase=%d;", Hazel_frombaseXX(reversed, base)); */

     return reversed;
}

int Hazel_frombaseXX(const char *based, int base)
{
     char *itr, *r;
     int frombase = 0;

     if ((base > MAX_ENCODING_BASE) || (base < MIN_ENCODING_BASE))
	  return -1;

     for (itr = (char *)based; *itr; itr++) {
	  if (!(r = strchr(BASE_ALPHA, *itr)))
	       return -1;
	  frombase = (frombase * base) + (r - BASE_ALPHA);
     }

     return frombase;
}

const char *int_to_baseXX_string(int x, int base)
{
    static char based[8];
    int         one, two;

    if ((base > MAX_ENCODING_BASE) || (base < MIN_ENCODING_BASE))
	return NULL;

    one = x / base;
    if (one > base) {
	/* only support two digits */

	based[0] = UNKNOWN_CHAR;
	based[1] = UNKNOWN_CHAR;
	based[2] = 0;
    }
    else {
	two = x % base;

	based[0] = BASE_ALPHA[one];
	based[1] = BASE_ALPHA[two];
	based[2] = 0;
    }

    return based;
}

int baseXX_string_to_int(const char *based, int base)
{
    int   i, one, two;

    if ((base > MAX_ENCODING_BASE) || (base < MIN_ENCODING_BASE))
	return 0;
    if (strlen(based) != 2)
	return 0;

    for (i = 0; BASE_ALPHA[i]; i++)
	 if (BASE_ALPHA[i] == based[0])
	     break;
    if (!BASE_ALPHA[i])
	return 0;

    one = i;

    for (i = 0; BASE_ALPHA[i]; i++)
	 if (BASE_ALPHA[i] == based[1])
	     break;
    if (!BASE_ALPHA[i])
	return 0;

    two = i;

    return (one * base) + two;
}

char traverse_string(const char *string, int start, int i, bool_t alnum)
{
    char   *p;
    size_t  len;

    /** Return the result of walking around the given string i
	characters from the given start point.

	foo = "abc";
	*traverse_string(foo, foo+1,  0) = "b";
	*traverse_string(foo, foo+1,  1) = "c";
	*traverse_string(foo, foo+1,  2) = "a";
	*traverse_string(foo, foo+1, -1) = "a";
	*/

    if (!string || !*string)
	return 0;

    if (!string[start])
	start = 0;

    len = strlen(string);

    p = (char *)string + start;

    if (i < 0) {
	for (; i; i++) {
	    if (--p < string)
		p += len;
	}
    }
    else {
	for (; i; i--) {
	    if (!*++p)
		p = (char *)string;
	}
    }

    if (alnum) {                /* this is broken */
	while (!isalnum(*p))
	    if (!*++p)
		p = (char *)string;
    }

    return *p;
}

/**************************************************************************/
/***** Sorting Routines ***************************************************/
/**************************************************************************/

int my_qsort_func(const void *a, const void *b)
{
    char one, two;

    one = *((char *)a);
    two = *((char *)b);

    return (one < two) ? -1 : ((one != two) ? 1 : 0);
}

/**************************************************************************/
/***** Choices ************************************************************/
/**************************************************************************/


void delete_choice(int *choices, int which)
{
     int  i, gotit = 0;

     for (i = 0; choices[i]; i++) {
	  if (choices[i] == which)
	       gotit = 1;
	  else if (gotit) {
	       choices[i-1] = choices[i];
	       choices[i] = 0;
	  }
     }

     return;
}

int *scrambled_choices(int total, int count)
{
    int         *choices, *available;
    int          r = 0, i = 0, chosen, remains;

    /** Return a 0-terminated array of `count' integers corresponding
	to random indices of a 1-based array of the given `total' length.
    */

    if ((total < 1) || (count < 1))
	 return NULL;

    choices = new_choices(count);
    available = choose_all(total);
    remains = total;
    chosen = 0;
/*     qseed = time(NULL); */

/*     hzdebug("remains = %d; qseed = %d;", remains, qseed); */

    for (r = qrand(remains); chosen < count; r = qrand(remains)) {
	 i = available[r-1];
	 choices[chosen++] = i;
	 delete_choice(available, i);
	 remains--;
/* 	 qsrand(qseed); */

/* 	 hzdebug("i = %d; remains = %d;", i, remains); */
    }

/*     hzdebug("remains = %d;", remains); */

    choices[chosen] = 0;
    free_choices(available);

    return choices;
}

int *choose_choices(int total, int count_int, char *count_str)
{
    int          count;

    /** Return a 0-terminated array of `count' integers corresponding
	to random indices of a 1-based array of the given `total' length.

	Return NULL if `count' is less than 1 (chose to choose all), or
	if `total' is less than `count' (must choose all).

	If `count_str' is given, parse it as a count, either as a
	straight integer, or a "XX%" percentage of `total'.

	There are many flaws in this routine, due either to my laziness,
	inexperience, and/or impatience with number twiddling.  If the
	forces of chaos are against us, this won't return the desired
	number of choices.  Thus, callers should not rely on this routine
	for `mission-critical' applications.

	19990823: It's been improved somewhat, reversing the search if
	the count is greater than 66% of the total, and shortcutting
	to choosing everything if so indicated.
    */

    if (count_str && *count_str) {
	/* Here we check if the user wants a straight integer sample */
	/* or a percentage of the total matches. */
	if (my_strend(count_str, "%")) {
	    double   pct;

	    /* Make it into a floating fraction. */
	    pct = atoi(count_str) * .01;

	    /* Multiply the total count by it. */
	    count = (int)(total * pct);

	    /* If the percentage wasn't zero, force it to at least 1. */
	    if (!count && pct)
		count = 1;

	    /* Don't go too far. */
	    if (count > total)
		count = total;
	} else {
	    count = atof(count_str);
	}
    } else {
	count = count_int;
    }

    /* No choices to choose, so return NULL. */
    if (count <= 0)
	return NULL;

    /* Need more choices than are available, so return what we got? */
    if (count > total)
	count = total;

    return scrambled_choices(total, count);
}

int *new_choices(int count)
{
    int  *choices, i;

    choices =  my_malloc((count+1) * sizeof(int));
    for (i = 0; i <= count; i++)
	choices[i] = 0;
/*     memset(choices, 0, count+1); */

    return choices;
}

void free_choices(int *choices)
{
    if (choices == NULL)
	return;

    my_free(choices);
}

int isa_choice(int *choices, int index)
{
    int  i;

    for (i = 0; choices[i]; i++)
	if (choices[i] == index)
	    return 1;

    return 0;
}

int *choose_all_but(int total, int count, int *exclude)
{
    int         *choices;
    int          i, chosen;

    /** Return a new choices array containing `count' numbers from 1-total
	where none of those choices are contained as choices in `exclude'.
    */

    choices = new_choices(count);
    chosen  = 0;

    for (i = 1, chosen = 0; (chosen < count) && (i <= total); i++)
	 if (!isa_choice(exclude, i))
	      choices[chosen++] = i;
    choices[chosen] = 0;

    return choices;
}

int *choose_all(int total)
{
    int         *choices;
    int          r;

    /** Return an array of all numbers 1-`total'.
    */

    if (total < 1)
	 return NULL;

    choices = new_choices(total);

    for (r = 0; r < total; r++)
	choices[r] = r+1;
    choices[r] = 0;

    return choices;
}


int *reversed_choices(int total)
{
    int         *choices;
    int          i, r;

    /** Return an array of all numbers `total'-1.
    */

    if (total < 1)
	 return NULL;

    choices = new_choices(total);

    for (i = 0, r = total; r > 0; r--, i++)
	choices[i] = r;

    choices[i] = 0;
    return choices;
}
