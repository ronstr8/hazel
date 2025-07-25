
#include "softgoods.h"

#define DELIVER_FILE_GETC

#include <fcntl.h>

#ifndef DELIVER_FILE_GETC

#ifndef WIN32
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#endif

#endif

#define ASCII_RS "\036"

char       *hash_pickup(const char *client, const char *fn, const char *exp);
Pickup     *register_pickup(const char *client, const char *fn, const char *exp, bool_t is_inline);
const char *pickup_seed(void);
bool_t      is_stale_pickup_date(const char *exp);


/*******************************************************************/
/***** Structures **************************************************/
/*******************************************************************/

Pickup  *new_pickup(const char *id, const char *fn, const char *exp, bool_t is_inline)
{
    Pickup  *pu;

    pu = my_malloc(sizeof(Pickup));

    pu->fn = my_strdup(fn);
    pu->id = my_strdup(id);
    pu->is_inline = is_inline;

    if (exp == NULL)
	exp = my_strdatetime(NULL);

    strncpy(pu->expires, exp, PICKUP_DATE_STRLEN);
    pu->expires[PICKUP_DATE_STRLEN] = 0;

    return pu;
}

void free_pickup(Pickup *pu)
{

    my_free(pu->fn);
    my_free(pu->id);

    my_free(pu);
}

int derive_pickup(Pickup *pu, char *buffer)
{
    int   i;
    char *tokarg, *tmp_str;
    char *words[4] = {NULL, NULL, NULL, NULL};

    /* Get rid of trailing whitespace, set up our tokenizer. */
    tokarg = trimr_ws(buffer);

    for (i = 0; (i <= 3) && ((tmp_str = strtok(tokarg, ";")) != NULL); i++) {
	tokarg = NULL;
	words[i] = tmp_str;
    }

    if (i < 2)
	return 0;

    pu->id = words[0];
    pu->fn = words[1];

    strncpy(pu->expires, words[2], PICKUP_DATE_STRLEN);
    pu->expires[PICKUP_DATE_STRLEN] = 0;

    if (i < 3)
	pu->is_inline = FALSE;
    else
	pu->is_inline = strisame(words[3], "inline");

/*      hzdebug("id = \"%s\"; fn = \"%s\"; expires = \"%s\"; inline = %s;", pu->id, pu->fn, pu->expires, pu->is_inline ? "TRUE" : "FALSE"); */

    return 1;
}

/*******************************************************************/
/***** Pre-Download ************************************************/
/*******************************************************************/

const char *pickup_seed(void)
{
    return DEFAULT_SOFTGOODS_PICKUP_SEED;
}

char  *hash_pickup(const char *client, const char *fn, const char *exp)
{
    int      pi_len = 0;
    char     *hash2;

    /* The pickup hash is now just another MD5 hash based on same func that gives us client id */
    hash2 = new_client_id_md5(fn);
    if (hash2 == NULL)
	cgidie("Failed to create pickup hash.  Please contact us to complete your order.");

    /* 2005-12-08 meb: customize length from 5 - 32 chars */
    pi_len = get_var_as_integer(DICT_CONFIG, "PICKUP_ID_LENGTH", 0);
    if (pi_len < 5 || pi_len > 32) {
       if (get_var_as_boolean(DICT_CONFIG, "CLIENT_ID_16"))
          hash2[16] = 0;   /* 16 char is max length if client id is this length */
       else 
          hash2[32] = 0;   /* 32 char is max length */
    }
    else {
       hash2[pi_len] = 0;
    }

    hzdebug("pickup_id created (hash2) = \"%s\" for client \"%s\";", hash2, client);

    /* Sling it back, baby. */
    return hash2;
}

char  *hash_pickup_old(const char *client, const char *fn, const char *exp)
{
    static int    i = 0;
    int           r = 0;
    int      pi_len = 0;

    char         *pseed, *hash0, *hash1, *hash2;

    /* First get a basic hash of the pickup identity. */
    hash0 = dupsprintf("%s%2.2d%s", client, i++, fn);

    /* Then, hash that base. */
    r = my_strhash(hash0);
    hash1 = dupsprintf("%10.10d%10.10d", r, r);
    my_free(hash0);

/*     hzdebug("hash1 = \"%s\";", hash1); */

    /* Next, encrypt that hash with the pickup seed. */
    pseed = (char *)pickup_seed();
    hash2 = my_encrypt_string_2(hash1, pseed, 26);
    if (hash2 == NULL)
	cgidie("Failed to create pickup hash.  Please contact us to complete your order.");
    my_free(hash1);

/*     hzdebug("hash2 = \"%s\";", hash2); */

    /* Finally, cut it to 32 characters.  (Unwise?) */
    /* 2005-12-08 meb: now length customizable from 5 - 32 chars */
    pi_len = get_var_as_integer(DICT_CONFIG, "PICKUP_ID_LENGTH", 0);
    if (pi_len < 5 || pi_len > 32) {
       hash2[32] = 0;   /* 32 char still default */
    }
    else {
       hash2[pi_len] = 0;
    }

    /* Sling it back, baby. */
    return hash2;
}

char *Hazel_pickup_url_extended(Pickup *pu)
{
     return pu ? dupsprintf("%s/%s/pickups/%s/%s", get_var_as_string(DICT_URL, "CGI_BIN_NONSECURE"), get_var_as_string(DICT_CONFIG, "HAZEL_NAME"), pu->id, pu->fn) : hzmlsub("%HZU_ACTION=error&item=no+such+download");
}

void initialize_pickups(void)
{
    Var     *p, *product, *tmp_var;
    char    *client, *pickup_fn, *tmp_date;
    int      registered = 0, default_expire = 0;
    time_t   expires, right_now;
    bool_t   default_inline, is_inline;
    Pickup  *pu;

/*     if (!verify_softgoods_key(NULL)) */
/* 	return; */

    if (get_var_as_boolean(DICT_HAZEL, "SOFTGOODS_REGISTERED"))
	return;

    client = (char *)get_client_id();
    if (client == NULL)
	return;

    right_now      = time(NULL);
    default_expire = get_var_as_integer(DICT_CONFIG, SOFTGOODS_EXPIRE_FIELD_DEFAULT, SOFTGOODS_DEFAULT_EXPIRE_PERIOD);

    default_inline = get_var_as_boolean(DICT_CONFIG, SOFTGOODS_INLINE_FIELD_DEFAULT);

    for (p = DICT_SELECTED->next; p != NULL; p = p->next) {
	product = get_product_root(p->name);
	if (product == NULL)
	    continue;

	tmp_var = get_var(product, SOFTGOODS_PICKUP_FIELD);
	if (tmp_var == NULL)
	    continue;

	current_product(product);
	pickup_fn = hzmlsub(var_as_string(tmp_var));

	expires = right_now + get_var_as_integer(product, SOFTGOODS_EXPIRE_FIELD, default_expire);

	tmp_var = get_var(product, SOFTGOODS_INLINE_FIELD);
	if (tmp_var == NULL)
	    is_inline = default_inline;
	else
	    is_inline = var_as_boolean(tmp_var);

	tmp_date = my_strdatetime(&expires);
	pu = register_pickup(client, pickup_fn, tmp_date, is_inline);
	my_free(tmp_date);

	/* We're finished with the name after it's been registered, copied */
	/* into the pickup structure itself. */
	my_free(pickup_fn);

	if (pu == NULL) /* die? */
	    continue;

/*     hzerror("OK pickup for %s <exp. %s>, hashed as \"%s\"", pu->fn, pu->expires, pu->id); */

	registered++;

	set_var(product, "PICKUP_ID", TYPE_STR, my_strdup(pu->id));
	set_var(product, "PICKUP_URL", TYPE_STR,
		Hazel_pickup_url_extended(pu));
	set_var(DICT_PICKUPS, p->name, TYPE_NULL);

	free_pickup(pu);
    }

    if (registered)
	set_var(DICT_HAZEL, "SOFTGOODS_REGISTERED", TYPE_NUM, 1);

    purge_pickups();
}

/*******************************************************************/
/***** Expiration **************************************************/
/*******************************************************************/

int purge_pickups(void)
{
    char     buffer[MY_MAX_STRING+1];
    char    *fn, *buffer_copy;
    FILE    *fp;
    int      total = 0, success;
    Text    *saved;
    Pickup   pu;

    fn = dupsprintf("%s/pickups.txt", get_var_as_string(DICT_CONFIG, "CAT_DIR"));

    fp = fopen(fn, "r");
    if (fp == NULL)
	goto purge_pickups_end;

    saved = new_text(NULL);

    while(my_fgets(buffer, MY_MAX_STRING, fp)) {
	buffer_copy = my_strdup(buffer);

	success = derive_pickup(&pu, buffer_copy);
	if (!success)
	    total++; /* malformed */
	else if (is_stale_pickup_date(pu.expires))
	    total++; /* expired */
	else
	    text_addstring(saved, my_strdup(buffer));

	my_free(buffer_copy);
    }

    fclose(fp);

    fp = fopen(fn, "w");
    if (fp == NULL) {
	free_text(saved);
	goto purge_pickups_end;
    }

    text_fprint(fp, saved);
    free_text(saved);
    fclose(fp);

 purge_pickups_end:

    fn_protect(fn);
    my_free(fn);

    return total;
}

bool_t is_stale_pickup_date(const char *exp)
{
    char    *right_now_str = NULL;
    time_t   expires, right_now;
    bool_t   expired = FALSE;

    /* Determine whether or not the given string describes a pickup whose time has passed. */
    /* The 'right now' value persists between calls. */

    if (right_now_str == NULL) {
	right_now     = time(NULL);
	right_now_str = my_strdatetime(&right_now);
    }

/*   hzerror("right_now_str = \"%s\"; exp = \"%s\" [%d];", right_now_str, exp, strlen(exp)); */

    /* This greater-than check is sloppy, but it prevents us from having to strip the end of line.  Hopefully everyone will have upgraded their Hazels when time_t reaches 14 digits.  (About 500 years from now.)  */

    if (strlen(exp) >= PICKUP_DATE_STRLEN) {
/*     hzerror("recognized as a new-style key"); */
	expired = (strncmp(right_now_str, exp, PICKUP_DATE_STRLEN) > 0) ? TRUE : FALSE; 
    }
    else {
/*     hzerror("parsing as an old-style key"); */
	sscanf(exp, "%lu", &expires);
	expired = (right_now > expires) ? TRUE : FALSE;
    }

/*   hzerror("expired? %s", expired ? "Yes" : "No"); */

    return expired;
}

Pickup  *register_pickup(const char *client, const char *fn, const char *exp, bool_t is_inline)
{
    Pickup  *pu;
    char    *tmp_str, *registry_fn;
    FILE    *fp;

    tmp_str = hash_pickup(client, fn, exp);
    pu = new_pickup(tmp_str, fn, exp, is_inline);
    my_free(tmp_str);

    if (pu == NULL)
	return NULL;

    registry_fn = dupsprintf("%s/pickups.txt", get_var_as_string(DICT_CONFIG, "CAT_DIR"));
    fp = fopen(registry_fn, "a");

    if (fp == NULL) {
	my_free(registry_fn);
	return NULL;
    }

    /* last field is `inline' or `attach' */
    fprintf(fp, "%s;%s;%s;%s%s", pu->id, pu->fn, pu->expires, is_inline ? "inline" : "attach", MY_EOL);

    fclose(fp);
    fn_protect(registry_fn);

    return pu;
}

/*******************************************************************/
/***** Download ****************************************************/
/*******************************************************************/

Pickup  *verify_pickup(const char *id)
{
    Pickup  *new_pu = NULL;
    Pickup   pu;
    char     buffer[MY_MAX_STRING+1];
    char    *fn;
    FILE    *fp;
    int      success;

    fn = dupsprintf("%s/pickups.txt",
		    get_var_as_string(DICT_CONFIG, "CAT_DIR"));

    fp = fopen(fn, "r");
    my_free(fn);

    if (fp == NULL)
	return new_pu;

    while (my_fgets(buffer, MY_MAX_STRING, fp)) {

	success = derive_pickup(&pu, buffer);
	if (!success)
	    continue; /* malformed */
	else if (!strsame(pu.id, id))
	    continue; /* wrong id */
	else if (is_stale_pickup_date(pu.expires))
	    continue; /* expired */

	new_pu = new_pickup(pu.id, pu.fn, pu.expires, pu.is_inline);

	break;
    }

    fclose(fp);

    return new_pu;
}

int pickup_file(const char *fn, bool_t is_inline)
{
    char  *tmp_fn, *user_fn = NULL;
    int    result;

    tmp_fn = dupsprintf("%s/softgoods/%s", get_var_as_string(DICT_CONFIG, "CAT_DIR"), fn);

    if (!is_inline) {
        char   *r;

        r = strrchr(fn, '/');
        if (!r)
            r = strrchr(fn, '\\');

        if (r)
            user_fn = r+1;
        else
            user_fn = (char *)fn;
    }

    result = deliver_file(tmp_fn, user_fn);
    my_free(tmp_fn);

    return result;

}

int deliver_file(const char *fn, const char *user_fn)
{
    int      filesize, c;
    char    *mimetype;
#ifdef DELIVER_FILE_GETC
    FILE    *fp;
#else
    int      fd;
    int      buf[MY_MAX_STRING];
#endif
    /* deliver_file(STR fn, STR suggested-name) */
    /* => -2 if failed to retrieve file size. */
    /* => -1 if failed to open file. */
    /* => filesize if success. */

    filesize = fn_size(fn);
    if (filesize < 0)
	return -2;

    mimetype = get_mime_type(fn);

#ifdef WIN32
    /* Make sure we have stdout in BINARY mode, else we corrupt */
    /* any file containing a newline. */
    _setmode( _fileno(stdout), _O_BINARY);
#endif

/*  printf("Title: %s\r\n", fn); */
/*  printf("Content-Description: %s\r\n", fn); */

    printf("Content-Type: %s\r\n", mimetype);

    /* If user_fn is NULL, the attachment is intended to be inline, displayed
       by the user-agent.  If not, then suggest it as the filename of the
       saved file.
    */
    if (user_fn != NULL)
	printf("Content-Disposition: attachment; filename=%s\r\n", user_fn);

    printf("Content-Length: %d\r\n", filesize);
    printf("\r\n");

    fflush(stdout);

#ifdef DELIVER_FILE_GETC
    fp = fopen(fn, "rb");
    if (fp == NULL)
	return -1;

    while ((c = fgetc(fp)) != EOF)
#ifdef WIN32
	write(1, &c, 1);
#else
	fputc(c, stdout);
#endif

/*	hzdebug("sent=%d; filesize=%d;", i, filesize); */
    fclose(fp);
#else

    fd = open(fn, O_RDONLY);
    if (fd == -1)
	return -1;

    while ((c = read(fd, buf, MY_MAX_STRING)) > 0)
	write(1, buf, c);

    close(fd);
#endif

#ifdef WIN32
    _setmode( _fileno(stdout), _O_TEXT);
#endif

    return filesize;
}
