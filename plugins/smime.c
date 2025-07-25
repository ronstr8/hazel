
#include <openssl/pem.h>
#include <openssl/crypto.h>
/* #include <openssl/stack.h> */
/* #include <openssl/safestack.h> */
/* #include <openssl/x509.h> */
/* #include <openssl/x509v3.h> */

#include "defines.h"
#include "variables.h"

/* extern BIO *bio_err; */

#define FORMAT_PEM      3

/*
#define SMIME_CLEANUP()     {\
    sk_X509_pop_free(encerts, X509_free);\
    X509_free(cert); EVP_PKEY_free(key); PKCS7_free(p7);\
    BIO_free_all(in); BIO_free_all(out); }
*/

#define SMIME_CLEANUP() ;

const char *plugin_version(void) { return "0.001" " " __DATE__ " " __TIME__ " " __FILE__; }

/* should maybe add a new plugin_mod_mail function, since we're only */
/* modifying the body here and NOT sending the mail.  then again, we */
/* could just return PLUGIN_PASS. */

X509       *load_cert_PEM(char *file);
STACK      *sk_new_null(void);
static int  sk_strcmp(const char * const *a, const char * const *b);

int plugin_encrypt_mail(Var *parms)
{
    char           *recipfile = NULL;
    EVP_CIPHER     *cipher = NULL;
    PKCS7          *p7 = NULL;
    X509           *cert = NULL;
    EVP_PKEY       *key = NULL;
    STACK_OF(X509) *encerts = NULL;
    BIO            *in = NULL, *out = NULL;
    int             flags = 0;
    Text           *body, *encrypted_body;
    TextString     *ts;
    char            buffer[MY_MAX_STRING+1];

    // recipient file (also the store's PEM)
    recipfile = get_var_as_string(DICT_CONFIG, "STORE_SMIME_PEMFILE");
    if (!*recipfile) {
	    /* all errors need to be replaced with a more robust way */
	    /* of handling this grave failure to send an order email */
	    hzerror("hazel.config value STORE_SMIME_PEMFILE missing");
	    SMIME_CLEANUP();
	    return 1;
    }

    /* need to decide which to use here */
    cipher = EVP_rc2_40_cbc();
    cipher = EVP_des_ede3_cbc();

    /* grab the store's certificate file */
    encerts = sk_X509_new_null(); 
/*      encerts = SKM_sk_new_null(X509); */
/*     encerts = ((STACK_OF(X509) * (*)(void))sk_new_null)(); */
    cert = load_cert_PEM(recipfile);
    if (!cert) {
	    hzerror("store PEM certificate file %s is missing", recipfile);
	    SMIME_CLEANUP();
	    return PLUGIN_FAILED;
    }
    sk_X509_push(encerts, cert);

    /* Create some BIO streams for our data. */
    in = BIO_new(BIO_s_mem());
    out = BIO_new(BIO_s_mem());

    body = get_var_as_text(parms, "BODY");
    for (ts = body->first; ts; ts = ts->next)
	 BIO_puts(in, ts->v);


    /* encrypt the email text with it */
    p7 = PKCS7_encrypt(encerts, in, cipher, flags);
    if (!p7) {
	    hzerror("error encrypting SMIME PKCS#7 email to store");
	    SMIME_CLEANUP();
	    return 1;
    }

    /* write the encrypted text to the BIO out structure */
    SMIME_write_PKCS7(out, p7, in, flags);

    /* Erase the contents of the old body and insert the new */
    /* encrypted text into it. */
    text_erase(body);

    while (BIO_gets(out, buffer, MY_MAX_STRING))
	 text_puts(body, my_strdup(buffer));
    
    return 0;
}

X509 *load_cert_PEM(char *file)
{
     X509 *x = NULL;
     BIO  *cert;

     cert = BIO_new(BIO_s_file());

     if (cert) {
	  if (BIO_read_filename(cert,file) > 0)
	       x = PEM_read_bio_X509_AUX(cert, NULL, NULL, NULL);

	  BIO_free(cert);
     }

     return x;
}


STACK *sk_new_null(void)
{
     return sk_new((int (*)(const char * const *, const char * const *))0);
}
