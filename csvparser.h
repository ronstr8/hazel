/* Copyright (C) 1999 Lucent Technologies */
/* Excerpted from 'The Practice of Programming' */
/* by Brian W. Kernighan and Rob Pike */
/* Highly modified by John Scipione */

/* csvparser.h: interface for csv library */

#ifndef HZ_CSVPARSER_H

#define HZ_CSVPARSER_H 1

#include "os.h"

extern char **csvgetlist(const char *buffer, int *numfields, char *fieldsep);	/* return csvlist */
extern char *csvfield(char **csvlist, int nfields, int n);			/* return field n */

#endif
