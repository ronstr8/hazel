
/*******************************************************************/
/***** Hazel Networking Routines (HTTP) ****************************/
/*******************************************************************/

#include "http.h"

/*******************************************************************/
/***** Definitions *************************************************/
/*******************************************************************/

#define BUGGERALL     hzdebug
#define MY_MAX_BYTES  8192

#ifdef WIN32
#define Hazel_net_close(S)  closesocket(S)
#else
#define Hazel_net_close(S)  close(S)
#endif

#ifdef WIN32

#define HAZEL_INVALID_SOCKET(S)  ((S) == INVALID_SOCKET)
#define HAZEL_SOCKET_ERROR(n)    ((n) == SOCKET_ERROR)

#else

#define PHOSTENT        struct hostent *
#define SOCKET          int
#define SOCKADDR_IN     struct sockaddr_in
#define SOCKADDR        struct sockaddr
#define PSOCKADDR       struct sockaddr *
#define FAR             

#define HAZEL_INVALID_SOCKET(S)  ((S) < 0)
#define HAZEL_SOCKET_ERROR(n)    ((n) < 0)

#endif

/*******************************************************************/
/***** Declarations ************************************************/
/*******************************************************************/

SOCKET Hazel_net_open(char *host, unsigned int port);
int    Hazel_net_read(SOCKET S, char *buf, size_t len);
int    Hazel_net_write(SOCKET S, char *buf, size_t len);

/*******************************************************************/
/***** ByteStream Structure Support ********************************/
/*******************************************************************/

ByteStream *new_ByteStream(size_t len)
{
     ByteStream  *bs;

     bs = my_malloc(sizeof(ByteStream));

     if (len)
	  bs->body = my_malloc(len);
     else
	  bs->body = NULL;

     bs->len  = len;
     bs->pos  = 0;

     return bs;
}

void free_ByteStream(ByteStream  *bs)
{
     if (bs->body)
	  my_free(bs->body);

     my_free(bs);
}

void ByteStream_grow(ByteStream  *bs, size_t len)
{
     my_byte         *newbody;

     if (len < bs->len)
	  len = bs->len;

     newbody = my_malloc(len);
     memset(newbody, 0, len);

/*      hzdebug("growing ByteStream %p", bs); */

     if (bs->body) {
	  memcpy(newbody, bs->body, bs->pos);
	  my_free(bs->body);
     }

     bs->body = newbody;
     bs->len  = len;
}

void ByteStream_append(ByteStream *bs, my_byte *bytes, size_t len)
{
     int  newpos;
     my_byte *dest;

/*      printf("%p: bs->pos = %d; bs->len = %d;\r\n", bs, bs->pos, bs->len); */

     newpos = bs->pos + len;

     if (bs->len < newpos)
	  ByteStream_grow(bs, newpos);

     dest  = bs->body;
     dest += bs->pos;

     memcpy(dest, bytes, len);
     bs->pos = newpos;

/*      printf("%p: bs->pos = %d; bs->len = %d;\r\n", bs, bs->pos, bs->len); */
}

int ByteStream_to_file(ByteStream *bs, const char *fn)
{
     size_t        br;
     FILE         *fp;

     fp = fopen(fn, "w");
     if (!fp)
	  return -1;

     br = fwrite(bs->body, bs->len, 1, fp);
     fclose(fp);

     return br ? bs->len : 0;
}

Text *ByteStream_to_broken_text(ByteStream *bs)
{
     my_byte     *bodypointer;
     int          i = 0;
     char         c, *emptied;
     Stream      *s;
     Text        *broken;

     s = new_stream(0);
     broken = new_text(NULL);

     for (i = 0, bodypointer = bs->body; i < bs->pos; i++, bodypointer++) {
	  c = (char)*bodypointer;

	  if (c == 10) {
	       emptied = empty_stream(s);
	       text_puts(broken, emptied);
	       s = new_stream(0);
	  }
	  else if (c && (c != 13)) {
	       stream_putc(s, c);
	  }
     }

     emptied = empty_stream(s);
     if (*emptied)
	  text_puts(broken, emptied);
     else
	  my_free(emptied);

     return broken;
}


/*******************************************************************/
/***** HTTP_Output Structure Support *******************************/
/*******************************************************************/

HTTP_Output *new_HTTP_Output(void)
{
     HTTP_Output *ho;

     ho = my_malloc(sizeof(HTTP_Output));

     ho->error    = NULL;
     ho->status   = 0;
     ho->reason   = NULL;
     ho->protocol = NULL;
     ho->headers  = new_var(NULL);
     ho->body     = new_ByteStream(0);

     return ho;
}

void free_HTTP_Output(HTTP_Output *ho)
{

     if (ho->error)
	  my_free(ho->error);
     if (ho->protocol)
	  my_free(ho->protocol);
     if (ho->headers)
	  nuke_var(ho->headers);
     if (ho->body)
	  free_ByteStream(ho->body);

     my_free(ho);
}

int HTTP_Output_to_file(HTTP_Output *ho, const char *fn)
{
     size_t        cl, br;
     FILE         *fp;
     char         *writemode;

     /* XXX this should probably use ByteStream_to_file */

     cl = get_var_as_integer(ho->headers, "CONTENT-LENGTH", -1);
     if ((cl < 0) || (cl > ho->body->len))
	  cl = ho->body->pos;

     /** Hack to explicitly write Windows executables in binary mode. **/
     if (striend(fn, "exe"))
	  writemode = "wb";
     else
	  writemode = "w";

     fp = fopen(fn, writemode);
     if (!fp)
	  return -1;

     br = fwrite(ho->body->body, cl, 1, fp);
     fclose(fp);

     return br ? cl : 0;
}


Text *HTTP_Output_to_broken_text(HTTP_Output *ho)
{
     my_byte     *bodypointer;
     int          i = 0;
     char         c, *emptied;
     Stream      *s;
     Text        *broken;

     s = new_stream(0);
     broken = new_text(NULL);

     for (i = 0, bodypointer = ho->body->body; i < ho->body->pos; i++, bodypointer++) {
	  c = (char)*bodypointer;

	  if (c == 10) {
	       emptied = empty_stream(s);
	       text_puts(broken, emptied);
	       s = new_stream(0);
	  }
	  else if (c && (c != 13)) {
	       stream_putc(s, c);
	  }
     }

     emptied = empty_stream(s);
     if (*emptied)
	  text_puts(broken, emptied);
     else
	  my_free(emptied);

     return broken;
}

Var *HTTP_Output_to_var(HTTP_Output *ho)
{
     Text        *raw;
     Var         *parsed;

     /** Return a Var if we were able to parsed KEY:VALUE pairs
	 from the given HTTP output.

	 Return NULL if no preferences were read.
     **/

     raw = HTTP_Output_to_broken_text(ho);
     if (!raw)
	  return NULL;

     parsed = new_var(NULL);
     if (Hazel_parse_prefs_from_text(raw, parsed, TRUE) < 0) {
	  my_free(parsed);
	  parsed = NULL;
     }

     return parsed;
}

HTTP_Output *HTTP_parse_output(ByteStream *bs, HTTP_Output *passedho)
{
     my_byte     *bodypointer;
     int          i = 0, cnls = 0;
     char        *tmpline, c, *reason  = NULL;
     ColonBlow    f;
     Stream      *s;
     HTTP_Output *ho;

     if (passedho)
	  ho = passedho;
     else
	  ho = new_HTTP_Output();

     s = new_stream(0);

     for (i = 0, bodypointer = bs->body; i < bs->pos; i++, bodypointer++) {
	  c = (char)*bodypointer;

	  if (cnls == 2)
	       break;

	  if (c == 10) {
	       tmpline = empty_stream(s);
	       s = new_stream(0);

	       if (strbeg(tmpline, "HTTP")) {
		    char  *r;

		    r = strchr(tmpline, ' ');
		    if (r) {
			 ho->protocol = strdupuntil(tmpline, r);
			 ho->status   = strtol(r+1, &reason, 10);
			 if (!reason || (reason == r+1) || !*reason)
			      ho->reason = my_strdup("");
			 else
			      ho->reason = my_strdup(reason);
		    }
	       }
	       else if (!explode_colon(":", 0, tmpline, &f))
		    set_var(ho->headers, UPPERCASE(f.key), TYPE_STR, my_strdup(f.val));

	       my_free(tmpline);
	       cnls++;
	  }
	  else if (c && (c != 13)) {
	       stream_putc(s, c);
	       cnls = 0;
	  }
     }

     empty_stream(s);

     ByteStream_append(ho->body, bodypointer, bs->pos - i);

     return ho;
}



/*******************************************************************/
/***** Actual Networking Code **************************************/
/*******************************************************************/



HTTP_Output *HTTP_fetch_url_binary(char *host, int port, char *uri)
{
     char               *method = "GET", *httpversion = "1.0", *request;
     my_byte            *buf = NULL;
     SOCKET              S;
     int                 r, br;
     ByteStream         *bstream;
     HTTP_Output        *ho;

/*      hzdebug("called for request to host %s:%d, uri %s", host, port, uri); */

     ho = new_HTTP_Output();

     S = Hazel_net_open(host, port);
     if (S < 0) {
	  ho->error = dupsprintf("failed to connect: %s\r\n", strerror(errno));
	  return ho;
     }

     request = dupsprintf("%s %s HTTP/%s\r\nHost: %s\r\n\r\n",
	  method, uri, httpversion, host);
     r = Hazel_net_write(S, request, strlen(request));
     my_free(request);

     if (r < 0) {
	  ho->error = dupsprintf("failed to send request to remote host: %s\r\n",
		strerror(errno));
	  Hazel_net_close(S);
	  return ho;
     }

     buf = my_malloc(MY_MAX_BYTES);
     bstream = new_ByteStream(0);

     while (((br = Hazel_net_read(S, buf, MY_MAX_BYTES)) > 0)
	    || (errno == EAGAIN)) {
/*   	  hzdebug("%d bytes read, dumping to ByteStream %p;", br, bstream); */
	  ByteStream_append(bstream, buf, br);
     }

     Hazel_net_close(S);

     HTTP_parse_output(bstream, ho);

     free_ByteStream(bstream);
     my_free(buf);

     return ho;
}


char *Hazel_net_localhost(void)
{
     char  buf[MY_MAX_TOKEN+1];

     if (gethostname(buf, MY_MAX_TOKEN) < 0)
	  strncpy(buf, "localhost", MY_MAX_TOKEN);

     return my_strdup(buf);
}

char *Hazel_net_ipaddr(const char *host)
{
     PHOSTENT      phe;
     int           i;
     char         *ipaddr;

     /** Return the IP address of the given host. **/
     /** If host is NULL, return IP for localhost. **/
     /** Return NULL on failure. **/

     if (!host)
	  host = Hazel_net_localhost();

     if ((phe = gethostbyname(host)) == NULL) {
 	  hzdebug("Hazel_net_ipaddr: failed to lookup host %s", host);
	  return NULL;
     }

     /** Forward to the last entry in the addr list. **/
     for (i = 0; phe->h_addr_list[i]; i++)
	  ;

/*      hzdebug("i = %d;", i); */

     if (--i < 0)
	  return NULL;

     ipaddr = dupsprintf("%u.%u.%u.%u",
			 (unsigned char)phe->h_addr_list[i][0],
			 (unsigned char)phe->h_addr_list[i][1],
			 (unsigned char)phe->h_addr_list[i][2],
			 (unsigned char)phe->h_addr_list[i][3]);

     return ipaddr;
}

SOCKET Hazel_net_open(char *host, unsigned int port)
{
     char         *ipaddr = NULL;
     int           r = 0;
     SOCKET        S;
     SOCKADDR_IN   inetaddr;

     /** Return a positive true integer socket if a connection was opened
	 to the given host and port.
	 Return -1 otherwise.
     **/


     /***************************************************************/
     /***** SOCKET is created ***************************************/
     /***************************************************************/

     S = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
     if (HAZEL_INVALID_SOCKET(S)) {
 	  hzdebug("Hazel_net_open: failed to open socket");
	  return -1;
     }

     /***************************************************************/
     /***** CONNECT socket to remote host ***************************/
     /***************************************************************/

     ipaddr = Hazel_net_ipaddr(host);
     if (!ipaddr) {
	  hzdebug("Hazel_net_open: failed to get IP address for %s", host);
	  Hazel_net_close(S);
	  return -1;
     }

     hzlog("connecting to ipaddr %s", ipaddr);

     memset((char *)&inetaddr, 0, sizeof(SOCKADDR_IN));
     inetaddr.sin_family      = AF_INET;
     inetaddr.sin_addr.s_addr = inet_addr(ipaddr); /** XXX: check error **/
     my_free(ipaddr);
     inetaddr.sin_port        = htons(port); /** htons for a port? **/
/**  memcpy((char FAR *)&(inetaddr.sin_addr), phe->h_addr, phe->h_length); **/

     r = connect(S, (PSOCKADDR)&inetaddr, sizeof(inetaddr));
     if (r < 0) {
	  hzdebug("Hazel_net_open: failed to connect to %s", host);
	  Hazel_net_close(S);
	  return -1;
     }

     /***************************************************************/
     /***** RETURN connected socket *********************************/
     /***************************************************************/

     return S;
}

int Hazel_net_read(SOCKET S, char *buf, size_t len)
{
     int  r;
     
     r = recv(S, buf, len, 0);
     if (HAZEL_SOCKET_ERROR(r)) {
	  hzdebug("Hazel_net_read: failed (%d)", r);
	  return -1;
     }

     return r;
}

int Hazel_net_write(SOCKET S, char *buf, size_t len)
{
     int s;

     s = send(S, buf, len, 0);
     if (HAZEL_SOCKET_ERROR(s)) {
	  hzdebug("Hazel_net_write: failed (%d)", s);
	  return -1;
     }

     return s;
}
