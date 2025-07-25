/* 
 * gpgencrypt.c - public key encryption for Hazel using gpgme
 *
 *
*/
#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "defines.h"

#include <stdio.h>
#include <stdlib.h>

#include "string.h"
#include "variables.h"
#include "store.h"

#include "hzml.h"

#ifdef HAVE_LOCALE_H
#include <locale.h>
#endif

#include <errno.h>

#include <gpgme.h>

gpgme_error_t gpgencrypt_init_gpgme( gpgme_protocol_t proto );
gpgme_error_t gpgencrypt_print_data( gpgme_data_t dh );
gpgme_error_t gpgencrypt_Text( Text *pt, Text *ct, char *k );
char          *gpgencrypt_output_error( gpgme_error_t err );

extern char *do_HZML_Plugin_Handled(TagDef *tag);
/* extern char *Hazel_longest_client_id(void);    was going to use for generating msg boundary  */

const char *plugin_version(void) {
     return "0.007" " " __DATE__ " " __TIME__ " " __FILE__;
     /** 0.001: (20070912 meb): plugin to encrypt orders using GPG/GPGME.  Reregisters Hazel_Belch.  **/
     /** 0.002: (20070913 meb): cut my teeth on debugging this thing to properly handle Hazel_Belch  **/
     /** 0.003: (20070914 meb): added the gpgme code from my encrypt-test.c proggie                  **/
     /** 0.004: (20070914 meb): can't change GNUPGHOME from CGI script.  Must change Apache user or  **/
     /**                        move pubring.gpg to Apache user's ~/.gnupg dir!                      **/
     /** 0.005: (20070917 meb): added plugin_encrypt_mail() and plugin_encrypt_order() handlers      **/
     /** 0.006: (20070919 meb): allow GPGENCRYPT_KEYID from hazel.config to be used by Hazel-Belch   **/
     /**      : (20071113 meb): added some helpful debugging for probs I ran into on RHEL/Plesk      **/
     /** 0.007: (20071116 meb): option to set GNUPGHOME using setenv() if gpg can't find keyrings    **/
     /**                        ex. In hazel.config use:   GPGENCRYPT_GNUPGHOME:/var/www/.gnupg      **/
}

int plugin_define_tag(Var *parms)
{
    /* All plugin-handled tags register with do_HZML_Plugin_Handled */
    register_HZML_function("/HAZEL_BELCH",       do_HZML_Plugin_Handled);

    return PLUGIN_PASS;
}

/* Handles any HZML tags */
int plugin_do_hzml_tag(Var *parms)
{
    char *name;
    Text    *body, *rendered, *erendered;
    char    *val = NULL, *filemode = "wt";
    char    *fn = NULL, *basefile = NULL, *basedir = NULL, *keyid = NULL;
    FILE    *fp;
    bool_t   clobber = FALSE, append = FALSE, gpgopt = FALSE;
    int      bytes_output, gpgencrypt_err, result = 1;
    char    *vkey;
    Var *def_done = NULL;

    /* Parse out tag's name, def_done for args, and any body */
    name = UPPERCASE(get_var_as_string(parms, "NAME"));
    def_done = get_var_as_var(parms, "DEF_DONE");
    body = get_var_as_text(parms, "BODY");

    /* Handle </Hazel_Belch> tag */
    if (strsame(name, "/HAZEL_BELCH")) {
	  basefile = get_var_as_string(def_done, "FILE");

	  basedir = get_var_as_string(def_done, "BASEDIR");
	  if (!*basedir)
		basedir = get_theme_root();

	  fn = dupsprintf("%s/%s", basedir, basefile);

	  append = get_var_as_boolean(def_done, "APPEND");
	  if (append)
		filemode = "at";

	  clobber = get_var_as_boolean(def_done, "CLOBBER");

	  /* Look for GPG option and KEYID */
	  gpgopt = get_var_as_boolean(def_done, "GPG");

	  /* KEYID from def_done will override GPGENCRYPT_KEYID from hazel.config */
	  keyid = get_var_as_string(def_done, "KEYID");
	  if (strwhite(keyid))
	  	keyid = get_var_as_string(DICT_CONFIG, "GPGENCRYPT_KEYID");


	  if (!fn_safe(basefile) || !fn_safe(fn)) {
		val = Hazel_HZML_output_error("filename %s is unsafe", fn);
	  }
	  else if (!strbeg(fn, get_var_as_string(DICT_CONFIG, "CAT_DIR")) &&
		!strbeg(fn, get_var_as_string(DICT_CONFIG, "DOC_DIR"))) {
		val = Hazel_HZML_output_error("filename %s not under CAT|DOC_DIR", fn);
	  }
	  else if (!append && !clobber && fn_exists(fn, "r")) {
		val = Hazel_HZML_output_error("%s exists, but !append and !clobber", fn);
	  }
	  else if (gpgopt && strwhite(keyid)) {
		val = Hazel_HZML_output_error("must specify KEYID with GPG option");
	  }
	  else {
		rendered = render_HZML_Text(body, FALSE);
		erendered = new_text(NULL);
		/* If these are true then encrypt rendered before outputting it */
		if (gpgopt && keyid) {
			gpgencrypt_err = gpgencrypt_Text(rendered, erendered, keyid);
			if (gpgencrypt_err) {
				val = Hazel_HZML_output_error("%s", gpgencrypt_output_error(gpgencrypt_err));
			}
		}

		if ((fp = fopen(fn, filemode))) {
			fp_lock_debug(fp, FLOCK_WRITE, fn);
			bytes_output = (text_length(erendered)>0) ? text_fprint(fp, erendered) : text_fprint(fp, rendered);
			fp_lock_debug(fp, FLOCK_UNLOCK, fn);
			fclose(fp);
		} else
			val = Hazel_HZML_output_error("could not open %s for writing", fn);

		/* Hazel won't let me free this even if there's something here.  Why?? */
		/* if (text_length(erendered)>0) free_text(erendered); */
		free_text(rendered);

		if (get_var_as_boolean(def_done, "PROTECT"))
			fn_protect(fn);

		result = 0;
	  }

	  vkey = get_var_as_string(def_done, "RESULT");
	  if (*vkey)
		set_var(DICT_VARIABLES, UPPERCASE(vkey), TYPE_INT, result);

	  my_free(fn);

	  /* Reset the parms BODY Text to include errors (if any). */
	  text_erase(body);
	  if (val != NULL) {
	  	text_addstring(body, my_strdup(val));
		my_free(val);
	  }

	  return PLUGIN_HANDLED;
    }

    /* Didn't handle anything so pass on through */
    return PLUGIN_PASS;
}

/* Handles encryption of store invoice */
int plugin_encrypt_mail(Var *parms)
{
	int gpgencrypt_err = 0;
	char *keyid = NULL;
	Text *body, *ebody;
	TextString *ts;

	/* If hazel.config says, then encrypt the body of this message */
	if (get_var_as_boolean(DICT_CONFIG,"GPGENCRYPT_ORDERS")) {
		body = get_var_as_text(parms, "BODY");
		keyid = get_var_as_string(DICT_CONFIG, "GPGENCRYPT_KEYID");
		ebody = new_text(NULL);
		gpgencrypt_err = gpgencrypt_Text(body, ebody, keyid);
		if (gpgencrypt_err) {
			hzerror("%s", gpgencrypt_output_error(gpgencrypt_err));
			if (ebody) free_text(ebody);
		} else {
			/* erase old body and put encrypted body in its place */
			text_erase(body);
			for (ts = ebody->first; ts != NULL; ts = ts->next)
				text_addstring(body, my_strdup(ts->v));
			/* free_text(ebody); */
			return PLUGIN_HANDLED;
		}
	}
	/* If we weren't able to encrypt, just pass on through instead of dying.
	 * Missing orders are worse than unencrypted orders.                     */
	return PLUGIN_PASS;
}

/* Handles encryption of orders */
int plugin_encrypt_order(Var *parms)
{
	int gpgencrypt_err = 0;
	char *keyid = NULL;
	Text *rendered, *erendered;
	TextString *ts;

	/* If hazel.config says, then encrypt the body of this message */
	if (get_var_as_boolean(DICT_CONFIG,"GPGENCRYPT_ORDERS")) {
		rendered = get_var_as_text(parms, "ORDER");
		keyid = get_var_as_string(DICT_CONFIG, "GPGENCRYPT_KEYID");
		erendered = new_text(NULL);
		gpgencrypt_err = gpgencrypt_Text(rendered, erendered, keyid);
		if (gpgencrypt_err) {
			hzerror("%s", gpgencrypt_output_error(gpgencrypt_err));
			if (erendered) free_text(erendered);
		} else {
			/* erase old body and put encrypted body in its place */
			text_erase(rendered);
			for (ts = erendered->first; ts != NULL; ts = ts->next)
				text_addstring(rendered, my_strdup(ts->v));
			/* free_text(erendered); */
			return PLUGIN_HANDLED;
		}
	}
	/* If we weren't able to encrypt, just pass on through instead of dying.
	 * Missing orders are worse than unencrypted orders.                     */
	return PLUGIN_PASS;
}

gpgme_error_t gpgencrypt_init_gpgme( gpgme_protocol_t proto ) {

	gpgme_engine_info_t enginfo;
	gpgme_error_t err;

	gpgme_check_version( NULL );

#ifdef HAVE_SETLOCALE
	setlocale( LC_ALL, "" );
	gpgme_set_locale( NULL, LC_CTYPE, setlocale( LC_CTYPE, NULL ) );

#ifndef HAVE_W32_SYSTEM
	gpgme_set_locale( NULL, LC_MESSAGES, setlocale( LC_MESSAGES, NULL ) );
#endif
#endif

	err = gpgme_get_engine_info(&enginfo);
	if ( err )
		return err;

	while( enginfo ) {
		/* hzdebug("Protocol Name: [%s], Filename: [%s], Version: [%s], Requested Version: [%s]",
				gpgme_get_protocol_name(enginfo->protocol), enginfo->file_name, enginfo->version, enginfo->req_version);  */
		if (atof(enginfo->version) < atof(enginfo->req_version)) {
			hzdebug("gpgencrypt.c:: Incorrect GPG version.  We want version %s.  We got version %s.", enginfo->req_version, enginfo->version);
		}
		enginfo = enginfo->next;
	}

	return gpgme_engine_check_version( proto );
}

char *gpgencrypt_output_error( gpgme_error_t err ) {
	return dupsprintf("a GPG error occurred in the gpgencrypt plugin: %s: %s", gpgme_strsource(err), gpgme_strerror(err));
}

/* O encrypt my precious data, Dame Hazel */
gpgme_error_t gpgencrypt_Text( Text *plainText, Text *cipherText, char *keyid ) {

	gpgme_ctx_t ctx, ctxtest;
	gpgme_error_t err;
	gpgme_data_t in, out;
	gpgme_key_t key[2] = { NULL, NULL }, ktest;
	gpgme_encrypt_result_t result;
	Stream *plainStream, *cipherStream;
	TextString *ts;
	int ret, BUF_SIZE = 1024, kcnt = 0;
	char buf[BUF_SIZE+1];
	char *plainString, *cipherString, *gnupghome;


	/* Check if user wants to set GNUPGHOME */
	gnupghome = get_var_as_string(DICT_CONFIG, "GPGENCRYPT_GNUPGHOME");
	if (!strwhite(gnupghome))
		setenv("GNUPGHOME", gnupghome, 1);

	err = gpgencrypt_init_gpgme( GPGME_PROTOCOL_OpenPGP );
	if ( err ) return err;

	err = gpgme_new( &ctx );
	if ( err ) {
		return err;
	}

	gpgme_set_armor( ctx, 1 );

	/* Put plainText into plainStream and dump into gpgme_data_new_from_mem() */
	plainStream = new_stream(MY_MAX_STRING);
	for (ts = plainText->first; ts != NULL; ts = ts->next)
               stream_puts(plainStream, ts->v);
	plainString = empty_stream(plainStream);

	err = gpgme_data_new_from_mem( &in, plainString, strlen(plainString), 0 );
	if ( err ) {
		return err;
	}

	err = gpgme_data_new( &out );
	if ( err ) {
		return err;
	}

	/* debugging -- Uncomment the hzdebug lines to actually see all the keys */
	gpgme_new( &ctxtest );
	gpgme_op_keylist_start( ctxtest, NULL, 0 );
	while (( gpgme_op_keylist_next( ctxtest, &ktest ) != GPG_ERR_EOF ) && ktest ) {
		/* hzdebug("keylist debug:: key found:");
		hzdebug("                keyid    : %s", klist->subkeys->keyid);
		hzdebug("             fingerprint : %s", klist->subkeys->fpr);
		hzdebug("                name     : %s", klist->uids->name);
		hzdebug("                email    : %s", klist->uids->email); */
		++kcnt;
	}
	/* keep this debug line as it will tell us if we can't access GNUPGHOME! */
	if (kcnt < 1)
		hzdebug("gpgencrypt.c:: No public keys found!  Try setting GNUPGHOME with GPGENCRYPT_GNUPGHOME in hazel.config.  Current GNUPGHOME = [%s].", getenv("GNUPGHOME"));
	gpgme_release( ctxtest );

	err = gpgme_get_key( ctx, keyid, &key[0], 0 );
	if ( err == GPG_ERR_INV_VALUE )
		hzdebug("gpgencrypt.c:: Keyid [%s] is invalid.  Make sure you are using the full 16 char keyid and that this key exists in your keyring.", keyid);
	if ( err ) {
		return err;
	}

	err = gpgme_op_encrypt( ctx, key, GPGME_ENCRYPT_ALWAYS_TRUST, in, out );
	if ( err ) {
		return err;
	}

	result = gpgme_op_encrypt_result( ctx );
	if ( result->invalid_recipients ) {
		return GPG_ERR_INV_ID;
	}

	/* start at the beginning of 'out' */
	ret = gpgme_data_seek( out, 0, SEEK_SET );
	if ( ret ) {
		return gpgme_err_code_from_errno( errno );
	}

	/* read 'out' into 'buf' chunks and place into cipherStream */
	cipherStream = new_stream(MY_MAX_STRING);
	while( ( ret = gpgme_data_read( out, buf, BUF_SIZE ) ) > 0 ) {
		buf[ret] = '\0'; /* Need this or stream reads off the end */
		/* hzdebug("ret = [%d], buf = \n%s", ret, buf); */
		stream_puts(cipherStream, buf);
	}

	if ( ret < 0 ) {
		return gpgme_err_code_from_errno( errno );
	}
	cipherString = empty_stream(cipherStream);

	/* Put the results of the encryption into cipherText */
	text_erase(cipherText);
	text_addstring(cipherText, my_strdup(cipherString));

	my_free(cipherString);
	my_free(plainString);
	gpgme_key_unref( key[0] );
	gpgme_data_release( in );
	gpgme_data_release( out );
	gpgme_release( ctx );

	return GPG_ERR_NO_ERROR;
}
