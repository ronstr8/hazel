
/*******************************************************************/
/***** Header file for ham_web.c ***********************************/
/*******************************************************************/

#ifndef HAM_WEB_H
#define HAM_WEB_H

/*******************************************************************/
/***** Headers *****************************************************/
/*******************************************************************/

#include "ham.h"
#include "ham_hzml.h"
#include "ham_sys.h"

/*******************************************************************/
/***** Structures **************************************************/
/*******************************************************************/

struct HAM_Multipart_Chunk {
     ByteStream  *content;

     char  *boundary;
     char  *fieldname;
     char  *filename;

     bool_t scanning;
};

typedef struct HAM_Multipart_Chunk HAM_Multipart_Chunk;

/*******************************************************************/
/***** Declarations ************************************************/
/*******************************************************************/

const char *HAM_HTTP_host_url(void);
char       *HAM_HTTP_headers(const char *header);

char       *HAM_build_default_style(void);

char       *HAM_HTML_head(const char *title, const char *includefile);
char       *HAM_HTML_foot(void);
const char *HAM_HTML_form_action_url(void);
const char *HAM_HTML_default_style_url(void);
char       *HAM_HTML_enlist_values(List *values);
Stream     *HAM_HTML_enlist_errors_input(List *errs);

char *HAM_build_form_proceed(const char *title, const char *note, const char *action);

void  HAM_printf(char *format, ...);

HAM_Multipart_Chunk *new_HAM_Multipart_Chunk(const char *boundary);
void                 reset_HAM_Multipart_Chunk(HAM_Multipart_Chunk *chunk);
void                 free_HAM_Multipart_Chunk(HAM_Multipart_Chunk *chunk);

bool_t  HAM_maybe_receive_multipart(void);
char   *HAM_receive_multipart(void);
char   *HAM_receive_multipart_chunk(char *buffer, HAM_Multipart_Chunk *chunk);
char   *HAM_next_multipart_chunk(char *buffer, HAM_Multipart_Chunk *chunk);
void    HAM_close_multipart_chunk(HAM_Multipart_Chunk *chunk);
char   *HAM_canonical_chunk_filename(const char *fn);

void HAM_die(char *format, ...);

#endif
