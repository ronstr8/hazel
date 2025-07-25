
#ifndef HTTP_H
#define HTTP_H 1

#include <string.h>

/** #warning "On SCO, binary must be linked with -lsocket" **/

#ifdef WIN32

#include <winsock.h>

#else /** WIN32 **/

/* types.h must be included before socket.h on BSD */
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/time.h>
#include <unistd.h>
#include <fcntl.h>

#endif /** WIN32 **/

#include <errno.h>

#include "defines.h"
#include "os.h"
#include "text.h"

typedef char my_byte;

typedef struct ByteStream ByteStream;

struct ByteStream {
     size_t    len;
     size_t    pos;
     my_byte  *body;
};

typedef struct HTTP_Output HTTP_Output;

struct HTTP_Output {
     char        *error;
     int          status;
     char        *reason;
     char        *protocol;
     Var         *headers;
     ByteStream  *body;
};

ByteStream  *new_ByteStream(size_t len);
void         free_ByteStream(ByteStream  *bs);
void         ByteStream_grow(ByteStream  *bs, size_t len);
void         ByteStream_append(ByteStream *bs, my_byte *bytes, size_t len);
int          ByteStream_to_file(ByteStream *bs, const char *fn);
Text        *ByteStream_to_broken_text(ByteStream *bs);

HTTP_Output *new_HTTP_Output(void);
void         free_HTTP_Output(HTTP_Output *ho);

Text        *fetch_url(char *host, int port, char *uri);
HTTP_Output *HTTP_fetch_url_binary(char *host, int port, char *uri);
HTTP_Output *HTTP_parse_output(ByteStream *bs, HTTP_Output *passedho);
int          HTTP_Output_to_file(HTTP_Output *ho, const char *fn);
Text        *HTTP_Output_to_broken_text(HTTP_Output *ho);
Var         *HTTP_Output_to_var(HTTP_Output *ho);

#endif
