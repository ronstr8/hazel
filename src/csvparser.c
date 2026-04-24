/* Copyright (C) 1999 Lucent Technologies */
/* Excerpted from 'The Practice of Programming' */
/* by Brian W. Kernighan and Rob Pike */
/* Highly modified by John Scipione */

#include "csvparser.h"

static char *advquoted(char *p, char *fieldsep);
static void reset(char *csvline, char *scsvline, int maxline, char **csvlist, int maxfield);

/* reset: set variables back to starting values */
void reset(char *csvline, char *scsvline, int maxline, char **csvlist, int maxfield)
{
	free(csvline);				/* free(NULL) permitted by ANSI C */
	free(scsvline);
	free(csvlist);
	csvline = NULL;
	scsvline = NULL;
	csvlist = NULL;
	maxline = maxfield = 0;
	printf("reset%s", MY_EOL);
}

/* csvgetline:  get one line, grow as needed */
/* sample input: "LU",86.25,"11/4/1998","2:19PM",+4.0625 */
char **csvgetlist(const char *buffer, int *numfields, char *fieldsep)
{
	int i = 0;				/* incrimenter */
	char *c, *newl, *news, *p, **newf;
	char **csvlist = NULL;			/* list of pointers to each csv field to be returned */
	enum { NOMEM = -2 };                    /* out of memory signal */
	char *csvline    = NULL;                /* input chars */
	char *scsvline   = NULL;                /* copy of csvline */
	int maxline      = 0;                   /* size of line[] and sline[] */
	int maxfield     = 0;                   /* size of field[] */
	int sepc = 0;				/* temporary separator character */
	char *sepp = (char *)fieldsep;		/* pointer to temporary separator character */
	int nfields = 0;			/* number of fields in csvlist */
	
	if (csvline == NULL) {			/* allocate on first call */
		maxline = maxfield = 1;
		csvline = (char *) malloc(maxline);
		scsvline = (char *) malloc(maxline);
		csvlist = (char **) malloc(maxfield*sizeof(csvlist[0]));
		if (csvline == NULL || scsvline == NULL || csvlist == NULL) {
			reset(csvline, scsvline, maxline, csvlist, maxfield);
			return NULL;		/* out of memory */
		}
	}
	for (i=0, c = (char*) buffer; *c; i++, c++) {
		if (i >= maxline-1) {		/* grow line */
			maxline *= 2;		/* double current size */
			newl = (char *) realloc(csvline, maxline);
			news = (char *) realloc(scsvline, maxline);
			if (newl == NULL || news == NULL) {
				reset(csvline, scsvline, maxline, csvlist, maxfield);
				return NULL;	/* out of memory */
			}
			csvline = newl;
			scsvline = news;
		}
		csvline[i] = *c;
	}
	csvline[i] = '\0';

	if (csvline[0] == '\0')
	        return NULL;
	strcpy(scsvline, csvline);
	p = scsvline;
	
	do {
		if (nfields >= maxfield) {
			maxfield *= 2;		/* double current size */
			newf = (char **) realloc(csvlist, 
			 			maxfield * sizeof(csvlist[0]));
			if (newf == NULL) {
				reset(csvline, scsvline, maxline, csvlist, maxfield);
				return NULL;	/* out of memory */
			}
			csvlist = newf;
		}
		if ((*p == ' ') || (*p == '\t')) {
			sepp = p++;				/* skip whitespace around delimiter */
			continue;
		}
		if (*p == '"')
			sepp = advquoted(++p, fieldsep);	/* skip initial quote */
		else
			sepp = p + strcspn(p, fieldsep);
		sepc = sepp[0];
		sepp[0] = '\0';					/* terminate field */
		csvlist[nfields++] = p;
		p = sepp + 1;
	} while (sepc == *fieldsep);
	
	if (nfields == NOMEM) {
		reset(csvline, scsvline, maxline, csvlist, maxfield);
		return NULL;			/* out of memory */
	}
	
	*numfields = nfields;
	
	return (c == '\0' && i == 0) ? NULL : csvlist;
}

/* advquoted: quoted field; return pointer to next separator */
static char *advquoted(char *p, char *fieldsep)
{
	int i, j;
	
	for (i = j = 0; p[j] != '\0'; i++, j++) {
		if (p[j] == '"' && p[++j] != '"') {
			/* copy up to next separator or \0 */
			int k = strcspn(p+j, fieldsep);
			memmove(p+i, p+j, k);
			i += k;
			j += k;
			break;
		}
		p[i] = p[j];
	}
	p[i] = '\0';
	return p + j;
}

/* csvfield:  return pointer to n-th field */
char *csvfield(char **csvlist, int nfields, int n)
{       
	if (n < 0 || n >= nfields)
		return NULL;
	return csvlist[n];
}
