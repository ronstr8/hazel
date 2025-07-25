
/*******************************************************************/
/***** H4 Login/Membership Plugin **********************************/
/*******************************************************************/

#include <stdio.h>

#include "defines.h"
#include "text.h"
#include "hzml.h"
#include "variables.h"
#include "store.h"

#ifndef STATIC_PLUGINS_DISABLE_HAM
#include "ham_sys.h"
#endif

extern bool_t is_valid_inet_email(const char *addr);
extern int    HAM_print_template(const char *fn);
extern void   history_add(char *str);


/*** Definitions required to statically build this plugin.

, STATIC_PLUGINS , STATIC_PLUGINS_DISABLE_HAM , STATIC_PLUGIN_PRE_VALIDATE , STATIC_PLUGIN_PRE_ACTION , STATIC_PLUGIN_POST_ACTION , STATIC_PLUGIN_BIRTH , STATIC_PLUGIN_LOGIN , STATIC_PLUGIN_LOGOUT , STATIC_PLUGIN_CHPASS , STATIC_PLUGIN_ORDER_FINISHED , STATIC_PLUGIN_WELCOME

#ifndef STATIC_PLUGINS_DISABLE_HAM
, STATIC_PLUGIN_INIT
#endif

#define STATIC_PLUGINS
#define STATIC_PLUGINS_DISABLE_HAM

#define STATIC_PLUGIN_PRE_VALIDATE
#define STATIC_PLUGIN_PRE_ACTION
#define STATIC_PLUGIN_POST_ACTION
#define STATIC_PLUGIN_BIRTH
#define STATIC_PLUGIN_LOGIN
#define STATIC_PLUGIN_LOGOUT
#define STATIC_PLUGIN_CHPASS
#define STATIC_PLUGIN_ORDER_FINISHED
#define STATIC_PLUGIN_WELCOME

#ifndef STATIC_PLUGINS_DISABLE_HAM
#define STATIC_PLUGIN_INIT
#endif

***/

/*******************************************************************/
/***** Local Definitions *******************************************/
/*******************************************************************/

#define HAZEL_LOGIN_MEMBER_CHNAME_EMAIL "\nSomeone from %HZH_REMOTE_HOST <%HZH_REMOTE_ADDR> requested\nthe username for this account at %HZM_STORE_NAME be changed.\n\nThe new username is shown below.\n\nUsername: %HZH_MEMBER_USERNAME\n\nIf you did not initiate this action, don't panic!  Only this email\naddress has been sent the new username.\n\nIf you have any questions, please contact us at %HZM_STORE_EMAIL and\nwe'll be happy to help.\n\n--  \n%HZM_STORE_NAME Staff\n"

#define HAZEL_LOGIN_MEMBER_CHPASS_EMAIL "\nSomeone from %HZH_REMOTE_HOST <%HZH_REMOTE_ADDR> requested\nthe password for this account at %HZM_STORE_NAME be changed.\n\nThe new password is shown below.\n\nUsername: %HZE_MEMBER_USERNAME\nPassword: %HZE_MEMBER_NEWPASS\n\nIf you did not initiate this action, don't panic!  Only this email\naddress has been sent the new password.\n\nIf you have any questions, please contact us at %HZM_STORE_EMAIL and\nwe'll be happy to help.\n\n--  \n%HZM_STORE_NAME Staff\n"

#define HAZEL_LOGIN_MEMBER_REPASS_EMAIL "\nSomeone from %HZH_REMOTE_HOST <%HZH_REMOTE_ADDR> requested\nthe password for this account at %HZM_STORE_NAME be changed.\n\nThe new password is shown below.\n\nUsername: %HZH_MEMBER_USERNAME\nPassword: %HZH_MEMBER_NEWPASS\n\nIf you did not initiate this action, don't panic!  Only this email\naddress has been sent the new password.\n\nIf you have any questions, please contact us at %HZM_STORE_EMAIL and\nwe'll be happy to help.\n\n--  \n%HZM_STORE_NAME Staff\n"

#define HAZEL_LOGIN_MEMBER_BIRTH_EMAIL "\nCongratulations on becoming a member of %HZM_STORE_NAME online\nstore!  Your new username and password are shown below.  Do not\nlose them.  We will never ask you to reveal your password.  If\nyou forget your password, you can use our website to have a new\none sent to you.\n\nUsername: %HZE_MEMBER_USERNAME\nPassword: %HZE_MEMBER_NEWPASS\n\nThanks for joining us.  If you have any questions, please contact\nus at %HZM_STORE_EMAIL and we'll be happy to help.\n\nOnce again, welcome!\n\n--  \n%HZM_STORE_NAME Staff\n"

#define HAZEL_LOGIN_MEMBER_SUICIDE_EMAIL "\nSomeone from %HZH_REMOTE_HOST <%HZH_REMOTE_ADDR> logged in\nto the %HZM_STORE_NAME account registered to this address and\nrequested that the account be deleted.  This email is\nconfirmation of the account's deletion.\n\nWe're sorry you chose to delete your account.  If you have\nany questions or comments, please contact us at %HZM_STORE_EMAIL\nand we'll be happy to help.\n\n--  \n%HZM_STORE_NAME Staff\n"

/*******************************************************************/
/***** Local Macros ************************************************/
/*******************************************************************/

#define HAZEL_LOGIN_PW_SEED \
"xNQlouzLfJUevdMnqFTiAEmK1wctGVyRb7sDjSpY5IO4869W03gkXHCaZBr2Ph"
#define HAZEL_LOGIN_PW_BASE 52  /* 52 for b2bgloves! */
#define HAZEL_LOGIN_DEFAULT_USERNAME_CHARS \
"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789@._-"

#define HAZEL_LOGIN_MAX_ALIAS_LEN 40
#define HAZEL_LOGIN_MAX_TOKEN_LEN 40

#define HAZEL_LOGIN_MIN_UID       10000

/*******************************************************************/
/***** Local Structures ********************************************/
/*******************************************************************/

struct Hazel_login__Member {
     char    alias[HAZEL_LOGIN_MAX_ALIAS_LEN];
     int     ahash;
     char    token[HAZEL_LOGIN_MAX_TOKEN_LEN];
     int     uid;
};
typedef struct Hazel_login__Member Hazel_login__Member;

/*******************************************************************/
/***** Local Declarations ******************************************/
/*******************************************************************/

void Hazel_login__login_member(Hazel_login__Member  *member);
Hazel_login__Member *new_Hazel_login__Member(void);
void free_Hazel_login__Member(Hazel_login__Member *member);
Hazel_login__Member *Hazel_login__lookup_alias(const char *alias);
Hazel_login__Member *Hazel_login__lookup_uid(int uid);
Hazel_login__Member *Hazel_login__lookup_token(const char *token);

void  Hazel_login__Member_set_token(Hazel_login__Member *member,
				    const char *token);
void  Hazel_login__Member_set_alias(Hazel_login__Member *member,
				    const char *alias);
void  Hazel_login__Member_set_uid(Hazel_login__Member *member, int uid);

char       *Hazel_login__user_delete(Hazel_login__Member *member);
char       *Hazel_login__user_update(Hazel_login__Member *member);
void        Hazel_login__dossier_save(int uid);
char       *Hazel_login__dossier_save_raw(int uid, Var *namespace);
int         Hazel_login__dossier_load(int uid, Var *namespace);
char       *Hazel_login__dossier_value_as_string(int uid, char *key);
int         Hazel_login__maybe_save_dossier(void);

char       *Hazel_login__allocate_member_directory(int uid);

char       *Hazel_login__random_word(size_t len);

int         Hazel_login__is_authenticated(void);
const char *Hazel_login__password_mismatch(const char *pw_c, const char *pw_e);
bool_t      Hazel_login__allow_theme_access(void);

const char *Hazel_login__username_malformed(const char *username);
const char *Hazel_login__password_malformed(const char *pw);
char       *Hazel_login__encrypt_password(const char *pw_c);
char       *Hazel_login__decrypt_password(const char *pw_e);

void Hazel_login__mail_template_to_member(const char *email,
					  const char *subject,
					  const char *templatefn);

void Hazel_login__mail_password_template_to_member(Var *namespace,
					  const char *subject,
					  const char *templatefn);


int Hazel_login__action_memberserve(void);
int Hazel_login__action_chname(void);
int Hazel_login__action_suicide(void);
int Hazel_login__action_repass(void);
int Hazel_login__action_list_all_members(void);

char *Hazel_login__do_HZML_HAM_Members_Loop(TagDef *tag);

/*******************************************************************/
/***** Plugin Version **********************************************/
/*******************************************************************/

const char *plugin_version(void) {
     return "1.957" " " __DATE__ " " __TIME__ " " __FILE__;

     /** 1.943: Added support for $HzEn02$ prefixed fields in dossier. **/
     /** 1.944: Added Hazel_login__login_member to encapsulate required
      * 	actions for performing a login.
      * 	Added call to said func in plugin_birth if
      * 	MEMBER_BIRTH_VALIDATES: 1 in hazel.config. **/
     /** 1.945: Emailing of passwords fixed (20060126) meb **/
     /** 1.946: Increased HAZEL_LOGIN_MAX_ALIAS_LEN to 128 (20060209) meb **/
     /** 1.946: Backed out of this 128 LEN move cuz aliases.db is fixed-width.
       *          Will come back to it later...  (20060308 meb)           **/
     /** 1.947: render_HZML_Text(): added suppress_on_hash arg (always FALSE).
       *        Hashes don't have special meaning here    **/
	/** 1.948: Added Return-Path header to email msgs    **/
     /** 1.949: Added delete member action for admin-only use (not ready yet).
       *        Hazel_login__HAM_action_admin_delete_member() (20071010 meb)
       *        Fixed bugs: Hazel_login__action_repass was loading into DICT_SHOPPER
       *               when user not authed! Also, we're using client id as the
       *               token cuz random words aren't unique enough, causing
       *               crossed members when things get busy.      (20071021 meb)
       *        Added CL_LOGOUTALL action (only works from command line) to
       *         forceably log everyone out.                      (20071023 meb)
       *        Repass template must use %HZH_MEMBER_USERNAME & %HZH_MEMBER_NEWPASS
       *         and NOT the %HZE_ equivalents.                   (20071023 meb)
       * 1.950: basic admin_delete_member functionality with new admin_delete_member.html 
       *        template completed.                               (20071025 meb)
       * 1.951: More hacks to stop members from seeing other carts.  Code added to boot
       *        user if account_name in user file does not match account_name in dossier.
       *        Sigh.  However, I suspect a bad Apache compile which tweaked the HTTP headers
       *        may have been the culprit all along.  Stewmac's 'YOUR_ACCOUNT' action is
       *        exception.  We assume user is deliberately editing dossier when we see this.
       *                                                                 (20071030 meb) 
       * 1.952: No, problem still here.  Changed copy_var to overwrite any existing vars
       *        because existing vars don't match the curr member sometimes.  Also,
       *        we're clearing any membership data prior to login.  DICT_SHOPPER might
       *        not be set yet (not sure about this)?                          (20071031 meb)
       *        Hazel_login__dossier_load overwrites any existing member tokens in passed
       *        Var *.  Again, attempt to stomp any lingering membership data  (20071031 meb) 
       *
       *        UPDATE:  We suspect the server itself as the cause of the crossed-member
       *                 problems after observing this behavior even with member accounts
       *                 disabled.  Also observed random dumps of memory in Apache headers.
       *                 Memory in server must be b0rked.                      (20071103 meb) **/
     /** 1.953: A little late -- too late to save stewmac hosting :(, but the above about memory 
       *        b0rked was confirmed after I wrote the above.  Members plugin was working fine.
       *        Removed ACCOUNT_NAME check in Hazel_login__authenticate_token() to allow
       *        hazelmember cookie to be used after orders placed or expired hazelcookie.
       *                                                                       (20080115 meb) **/
     /** 1.954: Made sure username and alias checks are done lowercase: added missing lowercase()
       *        call inside Hazel_login__action_chname().  Hazel_login__lookup_alias curr->alias
       *        made lowercase before lookup is done. Also, removed ahash chk inside 
       *        Hazel_login__lookup_alias()                                    (20080303 meb) **/
     /** 1.955: nuke_userfile_client_data() removed from plugin_login().  There is no need for
       *        this as nuking here did not solve the crossed-member problem above.  In fact it
       *        prevented use of client data at the member login stage (%HZE_ vars in DICT_SHOPPER)!
       *                                                                       (20080603 meb) **/
     /** 1.956: Added a Hazel_login__do_HZML_List_All_Members_Loop() function
       *        Also added a Hazel_login__action_list_all_members() driver function.
       * 1.957: UPDATE!, UPDATE! (20080924 meb): Loop functionality put into _action_list_all_members() function!!
       *        There is no longer a _do_HZML_List_All_Members_Loop() function!!
       *        
       *        These function can only be called from the command line and will loop
       *        through all member dossier files and print to stdio member info
       *        gathered from a template file in a specific format.
       *        command line looks like this: 
       *        hazel.cgi -action cl_listallmembers -template template.html
       *        template.html should be in the templates/custom folder under HAZEL-CAT
       *        template should look something like this:
       *            %HZ{'H_MEMBER_USERNAME'}|%HZ{'H_MEMBER_EMAIL'}
       *        Obviously replace the inside with the HZH_MEMBER info that you want
       *        If %HZH_MEMBER_HASHPASS is detected it is decrypted and the result
       *        is placed in %HZH_MEMBER_PASSWORD. Any other encrypted field is 
       *        automatically replaced with the decrypted version.
       *                                                                       (20080916 jfs) **/
}

const char *plugin_token(void) { return "members"; }

/*******************************************************************/
/***** Hazel_login__Member Manipulations ***************************/
/*******************************************************************/

Hazel_login__Member *new_Hazel_login__Member(void)
{
     Hazel_login__Member *member;

     member = my_malloc(sizeof(Hazel_login__Member));

/*      member->alias[0] =  0; */
/*      member->token[0] =  0; */
     member->ahash    =  0;

     memset(member->alias, 0, HAZEL_LOGIN_MAX_ALIAS_LEN);
     memset(member->token, 0, HAZEL_LOGIN_MAX_TOKEN_LEN);

     member->uid      =  0;

     return member;
}

void free_Hazel_login__Member(Hazel_login__Member *member)
{
     if (member)
	  my_free(member);

     return;
}

void Hazel_login__Member_set_token(Hazel_login__Member *member,
				   const char *token)
{
     if (!member)
	  return;

     if (!token || !*token)
	  strncpy(member->token, "", HAZEL_LOGIN_MAX_TOKEN_LEN);
     else
	  strncpy(member->token, token, HAZEL_LOGIN_MAX_TOKEN_LEN);

     return;
}

void Hazel_login__Member_set_alias(Hazel_login__Member *member,
				   const char *alias)
{
     if (!member)
	  return;

     strncpy(member->alias, alias, HAZEL_LOGIN_MAX_ALIAS_LEN);
     member->ahash = my_strhash(alias);

     return;
}

void Hazel_login__Member_set_uid(Hazel_login__Member *member, int uid)
{
     if (!member)
	  return;

     member->uid = uid;

     return;
}

/*******************************************************************/
/***** Alias File Manipulation *************************************/
/*******************************************************************/

char *Hazel_login__aliases_fn(void)
{
     return dupsprintf("%s/members/aliases.db",
		       get_var_as_string(DICT_CONFIG, "CAT_DIR"));
}

char *Hazel_login__user_delete(Hazel_login__Member *member)
{
     char *md, *err = NULL;
     int   result;

     if (!member || !member->uid)
	  return my_strdup("invalid member structure or false uid");

     md = Hazel_login__allocate_member_directory(member->uid);
     result = fn_delete_r(md);
     if (result < 0)
	  err = dupsprintf("failed to delete member directory %s", md);
     my_free(md);

     if (err)
	  return err;

/*      member->alias[0] = 0; */
     memset(member->alias, 0, HAZEL_LOGIN_MAX_ALIAS_LEN);
     Hazel_login__user_update(member);

     return err;
}

char *Hazel_login__user_update(Hazel_login__Member *member)
{
     char   *fn, *err;
     FILE   *fp;
     size_t  membersize;
     int     max_uid = HAZEL_LOGIN_MIN_UID;
     long    pos;
     bool_t  found = FALSE;
     Hazel_login__Member current;

     /*
      * If adding a new user, populate the member structure with alias
      * and token (using the *_set_* accessors!), and set its uid to 0;
      * it will be added with the next available uid.
      *
      * No uid in the aliases file should ever have a value of zero!
      */

     if (!member)
	  return my_strdup("NULL member structure given");

     fn = Hazel_login__aliases_fn();
     fp = fopen(fn, "r+b");
     if (!fp) {
	  fp = fopen(fn, "a+b");
	  if (!fp) {
	       err = dupsprintf("failed to open aliases file %s", fn);
	       my_free(fn);
	       return err;
	  }
     }

     fp_lock_debug(fp, FLOCK_WRITE, fn);

     membersize = sizeof(Hazel_login__Member);

     for (pos=ftell(fp); fread(&current, membersize, 1, fp); pos=ftell(fp)) {
	  if (current.uid > max_uid)
	       max_uid = current.uid;

	  if (current.uid != member->uid)
	       continue;

	  fseek(fp, pos, SEEK_SET);
	  fwrite(member, membersize, 1, fp);
	  hzdebug("Hazel_login__user_update: member %d written to db user %d.  Old token=>%s, New token=>%s",
						member->uid, current.uid, current.token, member->token);
	  found = TRUE;

	  break;
     }

     if (!found) {
	  if (!member->uid)
	       member->uid = max_uid+1;
	  fwrite(member, membersize, 1, fp);
	  hzdebug("added new user #%d %s  token=> %s", member->uid, member->alias, member->token);
     }
     hzdebug("updated user #%d %s <%s>", member->uid, member->alias, member->token);

     fp_lock_debug(fp, FLOCK_UNLOCK, fn);
     fclose(fp);

     my_free(fn);

     return NULL;
}

/*
 * Search the aliases database for the given user alias.
 * Alias should always be lowercased before passing here.
 *
 * Return NULL on failure
 * Return a valid member structure ptr on success.
 */
Hazel_login__Member *Hazel_login__lookup_alias(const char *alias)
{
     char                *fn;
     FILE                *fp;
     bool_t               found = FALSE;
     Hazel_login__Member *curr;
     size_t               membersize;

     /*
      * 20080303 meb - This function used to chk curr->ahash against 
      * a generated ahash based on alias arg but I removed that check.
      * I don't see a need for it. The specific reason was due to 
      * uppercased aliases in the aliases.db file. The lowercase and
      * uppercase versions of the hashes would not match! Of course, 
      * there shouldn't be uppercased aliases in the aliases file,
      * but it happened. Shouldn't happen anymore, though!  Note that
      * 'aliases' in this context refer to email addresses.
      */

     if (strwhite(alias) || !*alias)
          return NULL;

     fn = Hazel_login__aliases_fn();
     fp = fopen(fn, "rb");

     if (!fp) {
	  my_free(fn);
	  return NULL;
     }

     fp_lock_debug(fp, FLOCK_READ, fn);

     curr = new_Hazel_login__Member();
     membersize = sizeof(Hazel_login__Member);

     while (fread(curr, membersize, 1, fp)) {
	  lowercase(curr->alias);
	  if (!strsame(alias, curr->alias))
	       continue;

	  found = TRUE;
	  break;
     }

     if (!found) {
	  free_Hazel_login__Member(curr);
	  curr = NULL;
     }

     fp_lock_debug(fp, FLOCK_UNLOCK, fn);
     fclose(fp);
     my_free(fn);

     return curr;
}

Hazel_login__Member *Hazel_login__lookup_uid(int uid)
{
     char                *fn;
     FILE                *fp;
     bool_t               found = FALSE;
     Hazel_login__Member *curr;
     size_t               membersize;

     /** Search the aliases database for the given user uid.

	 Return NULL for failure, a valid member structure ptr on success.
      **/

     fn = Hazel_login__aliases_fn();
     fp = fopen(fn, "rb");

     if (!fp) {
	  my_free(fn);
	  return NULL;
     }

     fp_lock_debug(fp, FLOCK_READ, fn);

     curr = new_Hazel_login__Member();
     membersize = sizeof(Hazel_login__Member);

     while (fread(curr, membersize, 1, fp)) {
	  if (uid != curr->uid)
	       continue;

	  /** If the alias is blank, then the user has been deleted. **/
	  if (!curr->alias[0])
	       found = FALSE;
	  else
	       found = TRUE;

	  break;
     }

     if (!found) {
	  free_Hazel_login__Member(curr);
	  curr = NULL;
     }

     fp_lock_debug(fp, FLOCK_UNLOCK, fn);
     fclose(fp);
     my_free(fn);

     return curr;
}

Hazel_login__Member *Hazel_login__lookup_token(const char *token)
{
     char                *fn;
     FILE                *fp;
     bool_t               found = FALSE;
     Hazel_login__Member *curr;
     size_t               membersize;

     /** Search the aliases database for the given token.  This is new as
       * of 20071022 where tokens are just client ids.  
       * Return NULL for failure, a valid member structure ptr on success.
      **/

	if (!*token)
		return NULL;

	if (strwhite(token))
		return NULL;

     fn = Hazel_login__aliases_fn();
     fp = fopen(fn, "rb");

     if (!fp) {
	  my_free(fn);
	  return NULL;
     }

     fp_lock_debug(fp, FLOCK_READ, fn);

     curr = new_Hazel_login__Member();
     membersize = sizeof(Hazel_login__Member);

     while (fread(curr, membersize, 1, fp)) {
		if (!curr->token)
			continue;
		if (strwhite(curr->token))
			continue;
		if (!strsame(token, curr->token))
			continue;

		found = TRUE;
		hzdebug("Hazel_login__lookup_token: matched token with [%s] on member #%d during auth", curr->token, curr->uid);
		break;
     }

     if (!found) {
	  free_Hazel_login__Member(curr);
	  curr = NULL;
     }

     fp_lock_debug(fp, FLOCK_UNLOCK, fn);
     fclose(fp);
     my_free(fn);

     return curr;
}

Var *Hazel_login__member_list(int uid, char *uname)
{
     char                *fn, *uidstr;
     FILE                *fp;
     Hazel_login__Member *curr;
     size_t               membersize;
     Var                 *allmembers;
     bool_t              uidsearch = FALSE, unamesearch = FALSE;

     /** Build a dictionary keyed on UID with values of username,
	 for all users currently registered.  If we're passed uid
	 then match on that.  If uname, match on that.  Both?  uid
	 match overrides uname.
      **/

     /* set booleans to determine search type */
     if (uid > 0) uidsearch = TRUE;
     if (!strwhite(uname)) unamesearch = TRUE;

     fn = Hazel_login__aliases_fn();
     fp = fopen(fn, "rb");

     if (!fp) {
	  my_free(fn);
	  return NULL;
     }

     fp_lock_debug(fp, FLOCK_READ, fn);

     curr = new_Hazel_login__Member();
     membersize = sizeof(Hazel_login__Member);

     allmembers = new_var(NULL);

     while (fread(curr, membersize, 1, fp)) {
	  if (uidsearch) {
		if (curr->uid == uid) {
	  		uidstr = dupsprintf("%d", curr->uid);
	  		set_var(allmembers, uidstr, TYPE_STR, my_strdup(curr->alias));
	  		my_free(uidstr);
			break;
		} else {
			continue;
		}
	  } else if (unamesearch) {
		if (my_stristr(curr->alias, uname)) {
	  		uidstr = dupsprintf("%d", curr->uid);
	  		set_var(allmembers, uidstr, TYPE_STR, my_strdup(curr->alias));
	  		my_free(uidstr);
			continue;
		}
	  } else {
  		uidstr = dupsprintf("%d", curr->uid);
  		set_var(allmembers, uidstr, TYPE_STR, my_strdup(curr->alias));
  		my_free(uidstr);
	  }
     }

     free_Hazel_login__Member(curr);

     fp_lock_debug(fp, FLOCK_UNLOCK, fn);
     fclose(fp);
     my_free(fn);

     return allmembers;
}

/* This function logs everyone out -- can only be run from command line */
int Hazel_login__action_logoutall(void)
{
     int                  totcnt = 0, delcnt = 0;
     long                 pos;
     char                *fn;
     FILE                *fp;
     Hazel_login__Member  curr;
     size_t               membersize;

     /* only allow this to be run from command line */
     if (!is_cmdline_action())
          return PLUGIN_PASS;

     fn = Hazel_login__aliases_fn();
     fp = fopen(fn, "r+b");

     if (!fp) {
          my_free(fn);
          return PLUGIN_PASS;
     }
     membersize = sizeof(Hazel_login__Member);
     
     fp_lock_debug(fp, FLOCK_WRITE, fn);
     for (pos=ftell(fp); fread(&curr, membersize, 1, fp); pos=ftell(fp)) {
          fseek(fp, pos, SEEK_SET);
          if (!strwhite(curr.token)) ++delcnt;
          hzdebug("logging out member->uid [%d] member->alias [%s]", curr.uid, curr.alias);
          memset(curr.token, 0, HAZEL_LOGIN_MAX_TOKEN_LEN);
          fwrite(&curr, membersize, 1, fp);
          ++totcnt;
     }

     fp_lock_debug(fp, FLOCK_UNLOCK, fn);
     fclose(fp);
     my_free(fn);
     hzdebug("Logged out %d users out of a total %d users.", delcnt, totcnt);

	printf("Content-type: text/html\n\n");
	printf("Everyone has been logged out.");

     return PLUGIN_HANDLED;
}

int Hazel_login__action_list_all_members(void)
{
     char *template, *fn;
	FILE *fp;
	char fieldbuf[MY_MAX_STRING+1];
     Var  *tmpdossier;
     Var  *p;
	List *elist;
     Hazel_login__Member *member;
     size_t               membersize;
     char *val;
     char *password, *dpassword;
     char *unencrypted;
     char *saltseed;
	char *musername, *malias, *memail;
     int   loaded, i, j;

     /* only allow this to be run from command line */
     if (!is_cmdline_action())
          return PLUGIN_PASS;

     template = get_var_as_string(DICT_SHOPPER, "TEMPLATE");
     if (strsame(template, ""))
          return PLUGIN_FAILED;

	/* read fields from the template */
     fn = get_template_pathname(dupsprintf("custom/%s", template));
	if (!(fp = fopen(fn, "r"))) {
		hzdebug("failed to open list all members template [%s]", fn);
		return PLUGIN_FAILED;
	}

	/* assume this first line is a list of field names */
	my_fgets(fieldbuf, MY_MAX_STRING, fp);
	if (fieldbuf[0] != '%') {
		fputs(fieldbuf, stdout);

		/* now, get the list of fields we want to render for each member */
		my_fgets(fieldbuf, MY_MAX_STRING, fp);
		if (fieldbuf[0] != '%') {
			hzdebug("no fields found in template");
			return PLUGIN_FAILED;
		}
	}

	/* free the file vars so we can use them below */
	fclose(fp); my_free(fn);

	/* open the aliases file */
	fn = Hazel_login__aliases_fn();
	fp = fopen(fn, "rb");
	if (!fp) {
		hzdebug("failed to open aliases db [%s]", fn);
		my_free(fn);
		return PLUGIN_FAILED;
	}

	/* Set up the member structure */
	member = new_Hazel_login__Member();
	membersize = sizeof(Hazel_login__Member);

	/* get the salt seed needed to decrypt from the config file */
	saltseed = my_strdup(get_var_as_string(DICT_CONFIG, "HZEN02_SEED"));

	/* Set up the list to hold emails for checking dups */
	elist = new_list(150000);

	/* Walk through aliases.db (members index file */
	while (fread(member, membersize, 1, fp)) {
		tmpdossier = new_var(NULL);
		loaded = Hazel_login__dossier_load(member->uid, tmpdossier);
		if (loaded <= 0) {
			hzdebug("Could not read dossier for uid [%d].  Skipping.", member->uid);
			nuke_var(tmpdossier);
			continue;
		}
		if ((!*member->alias) || strwhite(member->alias)) {
			hzdebug("Uid [%d] has blank alias.  Skipping.", member->uid);
			nuke_var(tmpdossier);
			continue;
		}
		if (strwhite(get_var_as_string(tmpdossier, "MEMBER_USERNAME"))) {
			hzdebug("MEMBER_USERNAME field is blank.  Skipping.");
			nuke_var(tmpdossier);
			continue;
		}
		if (strwhite(get_var_as_string(tmpdossier, "MEMBER_EMAIL"))) {
			hzdebug("MEMBER_EMAIL field is blank.  Skipping.");
			nuke_var(tmpdossier);
			continue;
		}

		/* MEMBER_EMAIL and MEMBER_USERNAME must match */
		musername = my_strdup(get_var_as_string(tmpdossier, "MEMBER_USERNAME"));
		memail = my_strdup(get_var_as_string(tmpdossier, "MEMBER_EMAIL"));
		lowercase(musername); lowercase(memail);
		if (!strsame(musername, memail)) {
			hzdebug("MEMBER_USERNAME [%s] does not match MEMBER_EMAIL [%s].  Skipping.", musername, memail);
			nuke_var(tmpdossier);
			my_free(musername); my_free(memail);
			continue;
		}

		/* member->alias and MEMBER_USERNAME must match */
		malias = my_strdup(member->alias);
		lowercase(malias);
		if (!strsame(musername, malias)) {
			hzdebug("MEMBER_USERNAME [%s] does not match member->alias [%s].  Skipping.", musername, malias);
			nuke_var(tmpdossier);
			my_free(malias); my_free(musername); my_free(memail);
			continue;
		}


		/* Keep track of email addresses; skip any duplicates */
		for (i = 0, j = 0; list_fetch(elist, i); i++)
			if (strsame(value_as_string(list_fetch(elist, i)), memail)) {
				j = 1;
				break;
			}
		if (j == 1) {
			hzdebug("MEMBER_EMAIL [%s] is a duplicate.  Skipping.", memail);
			nuke_var(tmpdossier);
			my_free(malias); my_free(musername); my_free(memail);
			continue;
		} else {
			list_append(elist, create_value(TYPE_STR, my_strdup(memail)));
		}

		/* Free the email/user temp variables */
		my_free(malias); my_free(memail); my_free(musername);

		/* WARNING: this is dangerous because Hazel has %HZH_ vars for internal use.
		 * We use it here because we have one single purpose -- list all members then
		 * exit.  Don't do this if you want Hazel to anything useful after this
		 * Hazel_login__action_list_all_members() function call.                    */
		nuke_var(DICT_HAZEL);
		DICT_HAZEL      = new_var("[HAZEL]");
		copy_var(tmpdossier, DICT_HAZEL, TRUE);
		hzdebug("dossier for uid [%d] with alias [%s] copied to DICT_HAZEL", member->uid, member->alias);

		password = get_var_as_string(tmpdossier, "MEMBER_HASHPASS");
		if ((!*password) || strwhite(password)) {
			hzdebug("Uid [%d] with alias [%s] has empty password.  Skipping.", member->uid, member->alias);
			nuke_var(tmpdossier);
			continue;
		}

		dpassword = Hazel_login__decrypt_password(password);
		if ((!*dpassword) || strwhite(dpassword)) {
			hzdebug("Could not decrypt uid [%d] with alias [%s]'s password.  Skipping.", member->uid, member->alias);
			nuke_var(tmpdossier);
			continue;
		}

		set_var(DICT_HAZEL, "MEMBER_PASSWORD", TYPE_STR, my_strdup(dpassword));
		hzdebug("password for uid [%d] decrypted and stored", member->uid);
		my_free(dpassword);

		for (p = tmpdossier->next; p; p = p->next) {
			if (strbeg(var_as_string(p), "$HzEn02$")) {
				unencrypted = my_decrypt_string_2(var_as_string(p), saltseed);
				if (unencrypted) {
					set_var(DICT_HAZEL, my_strdup(var_name(p)), TYPE_STR, my_strdup(unencrypted));
					my_free(unencrypted);
				}
			}
		}
		hzdebug("done rendering any encrypted fields for [%d]", member->uid);

		val = render_HZML_Line(fieldbuf);
		fputs(val, stdout);
		nuke_var(tmpdossier);
		my_free(val);
		hzdebug("freed tmpdossier and val for uid [%d]...on to the next!", member->uid);
	}

	free_list(elist);
	free_Hazel_login__Member(member);
	my_free(saltseed);
	fclose(fp);
	my_free(fn);

     return PLUGIN_HANDLED;
}

/*******************************************************************/
/***** Authentication **********************************************/
/*******************************************************************/

Hazel_login__Member *Hazel_login__authenticate_token(char *token)
{
     char  *logintoken;
     int    uid;
     Hazel_login__Member *member = NULL;

     /** If the given encrypted member token corresponds to the token saved
	 on the server for its indicated uid, then return a member structure
	 identifying the user in its member->uid member.
     **/

/*       hzdebug("Hazel_login__authenticate_token: encrypted_token=\"%s\";", encrypted_token); */

     /* Check what type of token this is.  We don't have to decrypt it if it's just a client id 
      * Old cooked tokens are 16 chars.  Client Ids are 32 chars.               (20071022 meb) 
      * 20071024meb: No longer supporting < 32 char tokens!                                       */
	logintoken = my_strdup(token);   /* encrypted_token is no longer encrypted */
	if (!(member = Hazel_login__lookup_token(logintoken))) {
		uid = 0;
	} else {
		uid = member->uid;

		set_var(DICT_HAZEL, "MEMBER_VALIDATED", TYPE_STR,
		my_strdup(member->alias));
		set_var(DICT_HAZEL, "MEMBER_USERNAME", TYPE_STR,
		my_strdup(member->alias));
		set_var(DICT_HAZEL, "MEMBER_USERID", TYPE_INT, uid);
		hzdebug("Hazel_login__authenticate_token: user %s (%d) authenticated", member->alias, uid);
	}

	my_free(logintoken);

     return member;
}

int Hazel_login__is_authenticated(void)
{
     char  *encrypted_token;
     int    uid;
     Hazel_login__Member *member = NULL;

     /** Return integer MEMBER_USERID if the current user has passed
	 a MEMBER_TOKEN which matches the one stored in the aliases
	 database at time of login.

	 Return false/0 otherwise.
     **/

     uid = get_var_as_integer(DICT_HAZEL, "MEMBER_USERID", -1);
     if (uid > 0)
	  return uid;

     encrypted_token = get_var_as_string(DICT_SHOPPER, "MEMBER_TOKEN");

     member = Hazel_login__authenticate_token(encrypted_token);
     if (member) {
	  uid = member->uid;
	  free_Hazel_login__Member(member);
     } else {
	  uid = 0;
     }

     return uid;
}


const char *Hazel_login__password_mismatch(const char *pw_c, const char *pw_e)
{
     char *pw_d;

     if (!pw_c || !*pw_c || strwhite(pw_c))
	  return "no password entered";

	if (strwhite(pw_e))
		return "encrypted password is empty";

     pw_d = Hazel_login__decrypt_password(pw_e);

     if (!pw_d)
	  return "decryption failure";
     else if (strwhite(pw_d))
	  return "decryption failure (empty string)";
     else if (strsame(pw_d, pw_c))
	  return NULL;
     else
	  return "incorrect password";
/* 	  return dupsprintf("[%s][%s]", pw_e, pw_d); */
}

bool_t Hazel_login__allow_theme_access(void)
{
     char       *username, *theme, *fn;
     FILE       *fp;
     Text       *lines;
     TextString *ts;
     bool_t      allowed = TRUE;

     if (!get_var_as_boolean(DICT_CONFIG, "MEMBER_THEME_ACCESS"))
	  return allowed;

     theme = (char *)get_theme();
     hzdebug("Hazel_login__allow_theme_access: theme=%s;", theme);
     if (!*theme)
	  return allowed;

     fn = dupsprintf("%s/%s", get_theme_root(), "members.txt");
     hzdebug("Hazel_login__allow_theme_access: fn=%s;", fn);
     fp = fopen(fn, "r");
     my_free(fn);

     if (!fp)
	  return allowed;

     lines = new_text(NULL);

     if (fp_slurp_file(fp, lines, '#')) {

	  allowed = FALSE;

	  username = get_var_as_string(DICT_HAZEL, "MEMBER_USERNAME");
	  hzdebug("Hazel_login__allow_theme_access: username=%s;", username);

	  if (*username) {
	       for (ts = lines->first; ts; ts = ts->next) {
		    hzdebug("Hazel_login__allow_theme_access: strsame(%s,%s);",
			    ts->v, username);
		    if (!strisame(ts->v, username))
			 continue;
	       
		    allowed = TRUE;
		    break;
	       }
	  } else {
	       allowed = FALSE;
	  }
     } else {
	  allowed = FALSE;
     }

     free_text(lines);
     fclose(fp);

     return allowed;
}


/*******************************************************************/
/***** General Utilities *******************************************/
/*******************************************************************/

void Hazel_login__mail_template_to_member(const char *email,
					  const char *subject,
					  const char *templatefn)
{
     char  *fn;
     Text  *body;
     Var   *headers;

     fn = get_template_pathname(templatefn);
     body = render_HZML_File(fn);
     if (!body) {
	  char  *defaultbody = NULL;
	  Text  *raw;

	  hzerror("no %s template; using default", templatefn);

	  if (strsame(templatefn, "member_chname.txt"))
	       defaultbody = HAZEL_LOGIN_MEMBER_CHNAME_EMAIL;
	  else if (strsame(templatefn, "member_chpass.txt"))
	       defaultbody = HAZEL_LOGIN_MEMBER_CHPASS_EMAIL;
	  else if (strsame(templatefn, "member_repass.txt"))
	       defaultbody = HAZEL_LOGIN_MEMBER_REPASS_EMAIL;
	  else if (strsame(templatefn, "member_birth.txt"))
	       defaultbody = HAZEL_LOGIN_MEMBER_BIRTH_EMAIL;
	  else if (strsame(templatefn, "member_suicide.txt"))
	       defaultbody = HAZEL_LOGIN_MEMBER_SUICIDE_EMAIL;
	  else
	       defaultbody = "";

	  raw = new_text(my_strdup(HAZEL_LOGIN_MEMBER_BIRTH_EMAIL));
	  body = render_HZML_Text(raw, FALSE);
	  free_text(raw);
     }

     headers = new_var(NULL);
     set_var(headers, "Return-Path", TYPE_STR,
	     my_strdup(get_var_as_string(DICT_CONFIG, "STORE_EMAIL")));
     set_var(headers, "From", TYPE_STR,
	     my_strdup(get_var_as_string(DICT_CONFIG, "STORE_EMAIL")));
     set_var(headers, "To", TYPE_STR, my_strdup(email));
     set_var(headers, "Subject", TYPE_STR, my_strdup(subject));

     set_var(DICT_TWEAKS, "NOPIPECOMMENTS", TYPE_INT, 1);
     my_send_mail(headers, body);

     nuke_var(headers);
     free_text(body);

     return;
}

/* Special function to handle mailing of password when user is not usually logged in */
void Hazel_login__mail_password_template_to_member(Var *namespace,
					  const char *subject,
					  const char *templatefn)
{
     char  *fn, *email;
     Text  *body;
     Var   *headers;

     /* Put user/pass from *namespace into DICT_HAZEL */
     set_var(DICT_HAZEL, "ACCOUNT_NAME", TYPE_STR,
          my_strdup(get_var_as_string(namespace, "ACCOUNT_NAME")));
     set_var(DICT_HAZEL, "MEMBER_USERNAME", TYPE_STR,
          my_strdup(get_var_as_string(namespace, "MEMBER_USERNAME")));
     set_var(DICT_HAZEL, "MEMBER_NEWPASS", TYPE_STR,
          my_strdup(get_var_as_string(namespace, "MEMBER_NEWPASS")));

     fn = get_template_pathname(templatefn);
     body = render_HZML_File(fn);
     if (!body) {
	  char  *defaultbody = NULL;
	  Text  *raw;

	  hzerror("no %s template; using default", templatefn);

	  if (strsame(templatefn, "member_chname.txt"))
	       defaultbody = HAZEL_LOGIN_MEMBER_CHNAME_EMAIL;
	  else if (strsame(templatefn, "member_chpass.txt"))
	       defaultbody = HAZEL_LOGIN_MEMBER_CHPASS_EMAIL;
	  else if (strsame(templatefn, "member_repass.txt"))
	       defaultbody = HAZEL_LOGIN_MEMBER_REPASS_EMAIL;
	  else if (strsame(templatefn, "member_birth.txt"))
	       defaultbody = HAZEL_LOGIN_MEMBER_BIRTH_EMAIL;
	  else if (strsame(templatefn, "member_suicide.txt"))
	       defaultbody = HAZEL_LOGIN_MEMBER_SUICIDE_EMAIL;
	  else
	       defaultbody = "";

	  raw = new_text(my_strdup(HAZEL_LOGIN_MEMBER_BIRTH_EMAIL));
	  body = render_HZML_Text(raw, FALSE);
	  free_text(raw);
     }

     headers = new_var(NULL);
     set_var(headers, "Return-Path", TYPE_STR,
          my_strdup(get_var_as_string(DICT_CONFIG, "STORE_EMAIL")));
     set_var(headers, "From", TYPE_STR,
          my_strdup(get_var_as_string(DICT_CONFIG, "STORE_EMAIL")));
     email = get_var_as_string(namespace, "MEMBER_EMAIL");
     /* 20060126 meb: sometimes MEMBER_EMAIL isn't set yet so take BILL_EMAIL */
     if (!*email)
          email = get_var_as_string(namespace, "BILL_EMAIL");
     set_var(headers, "To", TYPE_STR, my_strdup(email));
     set_var(headers, "Subject", TYPE_STR, my_strdup(subject));

     set_var(DICT_TWEAKS, "NOPIPECOMMENTS", TYPE_INT, 1);
     my_send_mail(headers, body);

     nuke_var(headers);
     free_text(body);

     /* Remove these from DICT_HAZEL so they aren't reused outside of this
      * mail password function */
     unset_var(DICT_HAZEL, "ACCOUNT_NAME");
     unset_var(DICT_HAZEL, "MEMBER_USERNAME");
     unset_var(DICT_HAZEL, "MEMBER_NEWPASS");

     return;
}

char *Hazel_login__random_word(size_t len)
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

/*******************************************************************/
/***** Dossier File Manipulation ***********************************/
/*******************************************************************/

int Hazel_login__maybe_save_dossier(void)
{
     int   uid;

     /** Dubious return values should be ignored right now, as they
	 don't represent anything meaningful. Should probably return
	 NULL on success, and an explanation string on failure.
     */

     uid = Hazel_login__is_authenticated();
     if (!uid)
	  return PLUGIN_PASS;

     Hazel_login__dossier_save(uid);
     return PLUGIN_PASS;
}


char *Hazel_login__dossier_save_raw(int uid, Var *namespace)
{
     char  *fn, *md, *err = NULL;
     FILE  *fp;

     /****** Write it out. ******/

     md = Hazel_login__allocate_member_directory(uid);
     fn = dupsprintf("%s/dossier.txt", md);
     fp = fopen(fn, "w");

     if (fp) {	
	  fp_lock_debug(fp, FLOCK_WRITE, fn);
	  fp_write_prefs(fp, namespace);
	  fp_lock_debug(fp, FLOCK_UNLOCK, fn);

	  fclose(fp);
	  fn_protect(fn);
     } else {
	  err = dupsprintf("failed to save member file %s", fn);
     }

     my_free(fn);

     return err;
}

void Hazel_login__dossier_save(int uid)
{
     char  *fn, *md;
     Text  *hzml;
     FILE  *fp;

     /** Uh, what is this next line doing here? **/
     get_var_as_boolean(DICT_CONFIG, "MEMBER_DOSSIER_MERGE");

     /****** Render the template. ******/

     fn = get_template_pathname("member_dossier.txt");
     hzml = render_HZML_File(fn);

     if (!hzml) {
	  hzerror("failed to read member dossier template at %s", fn);
	  my_free(fn);

	  return;
     }

     my_free(fn);

     /****** Write it out. ******/

     md = Hazel_login__allocate_member_directory(uid);
     fn = dupsprintf("%s/dossier.txt", md);
     fp = fopen(fn, "w");

     if (fp) {	
	  fp_lock_debug(fp, FLOCK_WRITE, fn);
	  text_fprint(fp, hzml);
	  fp_lock_debug(fp, FLOCK_UNLOCK, fn);

	  fclose(fp);
	  fn_protect(fn);
     } else {
	  hzerror("failed to save member file %s", fn);
     }

     my_free(fn);
     my_free(hzml);
}

int Hazel_login__dossier_load(int uid, Var *namespace)
{
     char  *fn, *md;
     int    loaded = 0;
     FILE  *fp;

     md = Hazel_login__allocate_member_directory(uid);
     fn = dupsprintf("%s/dossier.txt", md);
     fp = fopen(fn, "r");

     if (fp) {
	  fp_lock_debug(fp, FLOCK_READ, fn);

	  set_var(namespace, FIRST_READ_CLIENT_FIELD, TYPE_NULL);
	  loaded = fp_parse_prefs(fp, namespace, TRUE);
	  /** 20040714: Added to handle $HzEn02$ fields, eg. CCN. **/
	  Hazel_postprocess_prefs(namespace);
	  set_var(namespace, LAST_READ_CLIENT_FIELD, TYPE_NULL);

	  fp_lock_debug(fp, FLOCK_UNLOCK, fn);

	  fclose(fp);
	  fn_protect(fn);
	  hzdebug("Hazel_login__dossier_load: [%d] fields loaded from dossier [%s] into namespace for user [%d]", loaded, fn, uid);
     } else {
          hzerror("failed to load member file %s", fn);
	  hzdebug("failed to load member file %s", fn);
     }

     my_free(fn);

     return loaded;
}

char *Hazel_login__dossier_value_as_string(int uid, char *key)
{
     char  *fn, *md, *account_name = NULL;
     FILE  *fp;
     Var   *namespace;

     md = Hazel_login__allocate_member_directory(uid);
     fn = dupsprintf("%s/dossier.txt", md);
     fp = fopen(fn, "r");

     if (fp) {	
	  fp_lock_debug(fp, FLOCK_READ, fn);
	  namespace = new_var(NULL);
	  (void)fp_parse_prefs(fp, namespace, FALSE);
	  fp_lock_debug(fp, FLOCK_UNLOCK, fn);
	  fclose(fp);
	  account_name = my_strdup(get_var_as_string(namespace, key));
	  nuke_var(namespace);
     } else {
	  hzerror("failed to load member file %s", fn);
     }

     my_free(fn);

     if (*account_name)
          return account_name;

     return NULL;
}

/* 
 * Create the directory which will house the member's dossier
 * file keyed by the passed in uid. Note this function does
 * not create dossier.txt
 *
 * Return NULL on failure
 * Return the complete path to the member directory on success
 */
char *Hazel_login__allocate_member_directory(int uid)
{
     char   *mroot_L1, *mroot_L2, *mroot_L3, *mroot_L4;
     char   *mfn, *user;
     size_t  userlen;

     if (uid < HAZEL_LOGIN_MIN_UID) {
	  hzerror("uid %d less than %d", uid, HAZEL_LOGIN_MIN_UID);
	  return NULL;
     }

     user = dupsprintf("%d", uid);
     userlen = strlen(user);

     mroot_L1 = dupsprintf("%s/members",
          get_var_as_string(DICT_CONFIG, "CAT_DIR"));

     if (!fn_exists(mroot_L1, "r")) {
	  hzerror("root members directory %s does not exist", mroot_L1);
	  return NULL;
     }

     mroot_L2 = dupsprintf("%s/%c", mroot_L1, user[userlen-1]);
     mroot_L3 = dupsprintf("%s/%c", mroot_L2, user[userlen-2]);
     mroot_L4 = dupsprintf("%s/%c", mroot_L3, user[userlen-3]);
     mfn      = dupsprintf("%s/%s", mroot_L4, user);

     if (fn_exists(mfn, "r")) {
	  /* Actual member file already exists */
	  ;
     } else if(fn_exists(mroot_L4, "r")) {
	  /* Terminating root already exists. */
	  fn_mkdir(mfn, FALSE);
     } else if(fn_exists(mroot_L3, "r")) {
	  /* Only need the final level. */
	  if (fn_mkdir(mroot_L4, FALSE) == 0)
	       fn_mkdir(mfn, FALSE);
     } else if (fn_exists(mroot_L2, "r")) {
	  /* Need last two levels. */
	  if (fn_mkdir(mroot_L3, FALSE) == 0)
	       if (fn_mkdir(mroot_L4, FALSE) == 0)
		    fn_mkdir(mfn, FALSE);
     } else {
	  /* Need last three levels. */
	  if (fn_mkdir(mroot_L2, FALSE) == 0)
	       if (fn_mkdir(mroot_L3, FALSE) == 0)
		    if (fn_mkdir(mroot_L4, FALSE) == 0)
			 fn_mkdir(mfn, FALSE);
     }

     my_free(mroot_L1);
     my_free(mroot_L2);
     my_free(mroot_L3);
     my_free(mroot_L4);
     my_free(user);

     if (fn_exists(mfn, "r"))
	  return mfn;

     hzdebug("failed to create member directory %s", mfn);
     hzerror("failed to create member directory %s", mfn);
     my_free(mfn);

     return NULL;
}


/*******************************************************************/
/***** Username and Password Formats *******************************/
/*******************************************************************/

char *Hazel_login__encrypt_password(const char *pw_c)
{
     return my_encrypt_string_2(pw_c, HAZEL_LOGIN_PW_SEED,
				HAZEL_LOGIN_PW_BASE);
}

char *Hazel_login__decrypt_password(const char *pw_e)
{
     return my_decrypt_string_2(pw_e, HAZEL_LOGIN_PW_SEED);
}

const char *Hazel_login__password_malformed(const char *pw)
{
     char *pw2;
     int   pwc = 0;

     if (!pw || !*pw)
	  return "none entered";
     else if (strlen(pw) <
	      get_var_as_integer(DICT_CONFIG, "MEMBER_PASSWORD_MINLEN", 5))
	  return "too short";
     else if (strwhite(pw))
	  return "contains all spaces";

     for (pw2 = (char *)pw; *pw2; pw2++)
	  pwc = (int)*pw2;

	  if (isspace(pwc))
	       return "contains whitespace";
	  else if (!isgraph(pwc))
	       return "contains non-printable ascii character";

     return NULL;
}

const char *Hazel_login__username_malformed(const char *username)
{
     char *u2, *valid;

     if (!username || !*username)
	  return "none entered";
     else if (strwhite(username))
	  return "contains all spaces";
     else if (strlen(username) >= HAZEL_LOGIN_MAX_ALIAS_LEN)
	  return "too long (must be less than 40 characters)";
     else if (get_var_as_boolean(DICT_CONFIG, "MEMBER_USERNAME_IS_EMAIL") &&
	      !is_valid_inet_email(username))
	  return "does not appear to be a valid email address";

     valid = get_var_as_string(DICT_CONFIG, "MEMBER_USERNAME_CHARS");
     if (!*valid)
	  valid = HAZEL_LOGIN_DEFAULT_USERNAME_CHARS;

     for (u2 = (char *)username; *u2; u2++)
	  if (!strchr(valid, *u2))
	       return "contains invalid character";

     return NULL;
}


/*******************************************************************/
/***** Plugin-Specific Actions *************************************/
/*******************************************************************/

int Hazel_login__action_memberserve(void)
{
     int     uid;
     char     *fn;
     char     *tmp = NULL, *page = NULL, *md = NULL;

     uid = Hazel_login__is_authenticated();
     if (!uid)
	  return PLUGIN_PASS;

     tmp = get_var_as_string(DICT_SHOPPER, "ITEM");
     if (*tmp)
	  page = my_strdup(tmp);
     else
	  cgidie("No page item given to serve.");

     if (!accept_template_filename(page))
	  cgidie("Hazel refuses to serve the given item.");

     md = Hazel_login__allocate_member_directory(uid);
     fn = dupsprintf("%s/%s", md, page);
     my_free(md);

     if (fn_exists(fn, "r"))
	  print_template(fn);
     else
	  cgidie("Failed to open \"%s\" for serving.", fn);

     /* We have successfully served a requested page, so clear any non-Hazel
	referer which might be used to handle a BACK action.
     */
     clear_previous_non_hazel_referer();
     history_add(dupsprintf("memberserve&item=%s", page));

     my_free(fn);
     my_free(page);

     return PLUGIN_HANDLED;
}

int Hazel_login__action_suicide(void)
{
     int                  uid;
     char                *err;
     Hazel_login__Member *member;

     uid = Hazel_login__is_authenticated();
     if (!uid)
	  croak_custom_message("MEMBER_SUICIDE_BADAUTH", "custom/member_suicide_failed.html", "You must be logged in to your account to delete it.", TRUE, NULL);

     if (!get_var_as_boolean(DICT_INPUT, "MEMBER_SUICIDE_CONFIRM"))
	  croak_custom_message("MEMBER_SUICIDE_NOCONFIRM", "custom/member_suicide_failed.html", "You must confirm the account deletion.", TRUE, NULL);

     member = new_Hazel_login__Member();
     Hazel_login__Member_set_uid(member, uid);

     err = Hazel_login__user_delete(member);
     if (err) {
	  croak_custom_message("MEMBER_SUICIDE_FAILED",
			       "error",
			       "Account deletion failed: %s",
			       TRUE, "%s", err, NULL);
     } else {
	  char  *subject = NULL;

	  speak_custom_message("MEMBER_SUICIDE", "message",
			  "Your account has been deleted.", TRUE, NULL);

	  subject = get_var_as_string(DICT_CONFIG,
				      "MEMBER_SUICIDE_SUBJECT");
	  if (*subject) {
	       char  *email;
	       
	       subject = hzmlsub(subject);

	       email = get_var_as_string(DICT_SHOPPER, "MEMBER_EMAIL");
   	       /* 20060126 meb: sometimes MEMBER_EMAIL isn't set yet so take BILL_EMAIL */
	       if (!*email)
	          email = get_var_as_string(DICT_SHOPPER, "BILL_EMAIL");

  	       Hazel_login__mail_template_to_member(email,
						 subject,
						 "member_suicide.txt");
	  }
     }

     free_Hazel_login__Member(member);

     if (get_var_as_boolean(DICT_ARGS, "SUICIDE_FORGETME")) {
	  hzdebug("SUICIDE_FORGETME");
	  forget_client();
     } else {
	  if (get_var_as_boolean(DICT_ARGS, "SUICIDE_EMPTY_CART")) {
	       hzdebug("SUICIDE_EMPTY_CART");
	       nuke_selected();
	  }

	  if (get_var_as_boolean(DICT_ARGS, "SUICIDE_CLEAR_INFO")) {
	       hzdebug("SUICIDE_CLEAR_INFO");
	       nuke_userfile_client_data();
	  }
     }

     return PLUGIN_HANDLED;
}

int Hazel_login__action_chname(void)
{
     int    uid;
     char  *newname, *newname2, *errmsg;
     Hazel_login__Member  *member;

     uid = Hazel_login__is_authenticated();
     if (!uid)
	  croak_custom_message("MEMBER_CHNAME_BADAUTH", "custom/member_chname_failed.html", "You must be logged in before changing your username.",TRUE, NULL);

     newname = get_var_as_string(DICT_INPUT, "MEMBER_NEWNAME");
     if (!*newname)
	  croak_custom_message("MEMBER_CHNAME_NONAME", "custom/member_chname_failed.html", "You did not enter a new username.", TRUE, NULL);

     newname2 = get_var_as_string(DICT_INPUT, "MEMBER_NEWNAME2");
     if (!*newname)
	  croak_custom_message("MEMBER_CHNAME_NONAME2", "custom/member_chname_failed.html", "You did not confirm your new username.", TRUE, NULL);

     if (!strsame(newname, newname2))
	  croak_custom_message("MEMBER_CHNAME_BADNAME2", "custom/member_chname_failed.html", "Your new username and its confirmation do not match.", TRUE, NULL);

     errmsg = (char *)Hazel_login__username_malformed(newname);
     if (errmsg)
	  croak_custom_message("MEMBER_CHNAME_BADNAME", "custom/member_chname_failed.html", "The username you entered is invalid: %why", TRUE, "%why", errmsg, NULL);

     lowercase(newname);
     member = Hazel_login__lookup_alias(newname);
     free_Hazel_login__Member(member);
     /** We're only checking if `member' is non-NULL below, regardless of **/
     /** whether or not we freed it above. **/
     if (member)
	  croak_custom_message("MEMBER_CHNAME_DUPNAME", "custom/member_chname_failed.html", "Sorry, but a user with that name already exists.", TRUE, NULL);

     member = Hazel_login__lookup_uid(uid);
     if (!member)
	  croak_custom_message("MEMBER_CHNAME_BADUSER", "custom/member_chname_failed.html", "Sorry, but your userid could not be found.  This is probably due to a server misconfiguration; please contact the webmaster at %HZM_STORE_EMAIL.", TRUE, NULL);

     Hazel_login__Member_set_alias(member, newname);
     Hazel_login__user_update(member);

     set_var(DICT_HAZEL, "MEMBER_USERNAME", TYPE_STR, my_strdup(newname));

     if (get_var_as_boolean(DICT_CONFIG, "MEMBER_USERNAME_IS_EMAIL")) {
	  set_var(DICT_SHOPPER, "MEMBER_EMAIL", TYPE_STR, my_strdup(newname));
	  set_var(DICT_SHOPPER, "BILL_EMAIL", TYPE_STR, my_strdup(newname));
	  /** This one is a special case for Stewmac, but it's nonstandard **/
	  /** I hope nobody else minds, haheehaw. **/
	  set_var(DICT_SHOPPER, "SHIP_EMAIL", TYPE_STR, my_strdup(newname));
     }

     speak_custom_message("MEMBER_CHNAME", "message", "Your username has been changed to %s.", TRUE, "%s", newname, NULL);

     free_Hazel_login__Member(member);

     if (1) {
	  char  *subject, *email;

	  subject = get_var_as_string(DICT_CONFIG, "MEMBER_CHNAME_SUBJECT");
	  if (!*subject)
	       subject = "New %HZM_STORE_NAME Username";
	  subject = hzmlsub(subject);

	  email = get_var_as_string(DICT_SHOPPER, "MEMBER_EMAIL");
	  /* 20060126 meb: sometimes MEMBER_EMAIL isn't set yet so take BILL_EMAIL */
	  if (!*email)
	       email = get_var_as_string(DICT_SHOPPER, "BILL_EMAIL");

          Hazel_login__mail_template_to_member(email,
					    subject,
					    "member_chname.txt");
     }

     return PLUGIN_HANDLED;
}

/*******************************************************************/
/***** Plugin Entry Points *****************************************/
/*******************************************************************/

int plugin_pre_validate(Var *parms)
{
     /** Check that the current user is "logged in." **/
     /** This is called for every hit to Hazel. **/
     Hazel_login__is_authenticated();

     return PLUGIN_PASS;
}

int plugin_pre_action(Var *parms)
{
     char  *action;

/*     hzdebug("memberallowtheme: %s", */
/*     Hazel_login__allow_theme_access() ? "Yes" : "No"); */

     action = get_var_as_string(DICT_SHOPPER, "ACTION");
     if (strisame(action, "memberserve"))
	  return Hazel_login__action_memberserve();
     else if (strisame(action, "chname"))
	  return Hazel_login__action_chname();
     else if (strisame(action, "suicide") || strisame(action, "memberdel"))
	  return Hazel_login__action_suicide();
     else if (strisame(action, "repass"))
	  return Hazel_login__action_repass();
     else if (strisame(action, "cl_logoutall"))
	  return Hazel_login__action_logoutall();
     else if (strisame(action, "cl_listallmembers"))
          return Hazel_login__action_list_all_members();

     return PLUGIN_PASS;
}

int plugin_post_action(Var *parms)
{
     bool_t  doit;

     doit = get_var_as_boolean(DICT_INPUT, "MEMBER_DOSSIER_FORCE_SAVE")
	  || get_var_as_boolean(DICT_CONFIG, "MEMBER_DOSSIER_FORCE_SAVE");
     if (!doit)
	  return PLUGIN_PASS;

     /* Clear the flag so it isn't saved to userfile, thus forcing dossier */
     /* to be saved with every subsequent action. */
     set_var(DICT_SHOPPER, "MEMBER_DOSSIER_FORCE_SAVE", TYPE_NULL);

     /* Pass to Hazel_login__maybe_save_dossier to do authentication before */
     /* saving the items. */
     Hazel_login__maybe_save_dossier();
     return PLUGIN_PASS;
}

void Hazel_login__login_member(Hazel_login__Member  *member)
{
	char  *logintoken;

	set_var(DICT_HAZEL, "MEMBER_VALIDATED", TYPE_STR,
			my_strdup(member->alias));
	set_var(DICT_HAZEL, "MEMBER_USERNAME", TYPE_STR,
			my_strdup(member->alias));
	set_var(DICT_HAZEL, "MEMBER_USERID", TYPE_INT, member->uid);

/*	logintoken = Hazel_login__random_word(16);
	Hazel_login__Member_set_token(member, logintoken);
	cookedtoken = dupsprintf("%d:%s", member->uid, logintoken);
	my_free(logintoken);
	set_var(DICT_SHOPPER, "MEMBER_TOKEN", TYPE_STR,
			Hazel_login__encrypt_password(cookedtoken));
	my_free(cookedtoken);
*/

	/* Using unique client id for login token now.
	 * We no longer need to 'cook' it.  We like our
	 * tokens raw.                       (20071022 meb) */
	logintoken = my_strdup(get_client_id());
	Hazel_login__Member_set_token(member, logintoken);
	set_var(DICT_SHOPPER, "MEMBER_TOKEN", TYPE_STR, my_strdup(logintoken));
	my_free(logintoken);

	Hazel_login__user_update(member);
	hzdebug("User #%d <%s> logged in with token=> %s", member->uid, member->alias, member->token);
}

int plugin_login(Var *parms)
{
     int    uid = -1;
     char  *username, *hashed_pw, *clear_pw, *mismatch;
     Var   *tmp_space;
     Hazel_login__Member  *member;

     /* There's a bug here somewhere.  DICT_SHOPPER sometimes not set?  Sometimes user will have someone else's ACCOUNT_NAME
      * in their user file so make sure it's completely clean of membership data before we attempt a login  (20071031 meb)  */
     unset_var(DICT_HAZEL, "MEMBER_VALIDATED");
     unset_var(DICT_HAZEL, "MEMBER_USERNAME");
     unset_var(DICT_HAZEL, "MEMBER_USERID");
     unset_var(DICT_SHOPPER, "MEMBER_TOKEN");
     unset_var(DICT_SHOPPER, "ACCOUNT_NAME");

     /* (20080603 meb) I went a little too far with this.  It's not necessary to nuke all client data as we may want to make
      * use of it during this login phase!  This is why next line has been commented out.                                   */
     /*nuke_userfile_client_data(); */

     username = get_var_as_string(DICT_INPUT, "MEMBER_USERNAME");
     if (!*username)
	  croak_custom_message("MEMBER_LOGIN_NOUSER", "custom/member_login_failed.html", "To login, enter your username and password.", TRUE, NULL);

     lowercase(username);
     member = Hazel_login__lookup_alias(username);
     if (!member)
	  croak_custom_message("MEMBER_LOGIN_BADUSER", "custom/member_login_failed.html", "Sorry, but no such username is registered.  Double-check and try again.", TRUE, NULL);
     uid = member->uid;

     tmp_space = new_var(NULL);
     Hazel_login__dossier_load(uid, tmp_space);
     hzdebug("plugin_login: before auth: MEMBER_USERNAME is [%s], user ACCOUNT_NAME [%s], dossier ACCOUNT_NAME [%s]", username,
					get_var_as_string(DICT_SHOPPER, "ACCOUNT_NAME"),
					get_var_as_string(tmp_space, "ACCOUNT_NAME"));

     hashed_pw = get_var_as_string(tmp_space, "MEMBER_HASHPASS");
     if (!*hashed_pw)
	  hzerror("user %s has no password", username);
/* 	  speak_custom_message("MEMBER_LOGIN_OPENPASS", "custom/member_login.html", "That account has no password set!  You should send yourself a password immediately to prevent others from using your account.", TRUE, NULL); */

     /* Use DICT_INPUT here to be sure we don't use a saved password. */
     clear_pw = get_var_as_string(DICT_INPUT, "MEMBER_PASSWORD");
     mismatch = (char *)Hazel_login__password_mismatch(clear_pw, hashed_pw);
     if (mismatch) {
	  croak_custom_message("MEMBER_LOGIN_BADAUTH", "custom/member_login_failed.html", "Sorry, but that password is incorrect ($reason); please try again.", TRUE, "$reason", mismatch, NULL);
     }
     else {
	Hazel_login__login_member(member);
	/* Overwrite any lingering membership data to rid ourselves of any corruption when doing this copy */
	copy_var(tmp_space, DICT_SHOPPER, TRUE);
	hzdebug("plugin_login: success auth: MEMBER_USERNAME is [%s], user ACCOUNT_NAME [%s], dossier ACCOUNT_NAME [%s]", username,
					get_var_as_string(DICT_SHOPPER, "ACCOUNT_NAME"),
					get_var_as_string(tmp_space, "ACCOUNT_NAME"));

	if (strisame(get_var_as_string(DICT_CONFIG, "LOGIN_ACTION"),
				"checkout")) {
		char *templatefn;

		templatefn = get_template_pathname("checkout");
		print_template(templatefn);
		my_free(templatefn);
	}
	else
		speak_custom_message("MEMBER_LOGIN", "message",
				"Welcome back!", TRUE, NULL);
     }

     free_Hazel_login__Member(member);


     return PLUGIN_HANDLED;
}

int plugin_birth(Var *parms)
{
     char  *email, *username, *newpass, *newpass2, *errmsg, *subject, *md;
     int    uid;
     Hazel_login__Member  *member;

/*      hzdebug("members::plugin_birth"); */

     username = get_var_as_string(DICT_INPUT, "MEMBER_USERNAME");
     if (!*username)
	  croak_custom_message("MEMBER_BIRTH_NOUSER", "custom/member_birth_failed.html", "We require a nickname or alias for use as your username.", TRUE, NULL);

     email = get_var_as_string(DICT_INPUT, "MEMBER_EMAIL");
     trimr_ws(email);

     if (!*email) {
	  if (is_valid_inet_email(username))
	       email = username;
	  else
	       croak_custom_message("MEMBER_BIRTH_NOEMAIL", "custom/member_birth_failed.html", "We require an email address to complete registration.", TRUE, NULL);
     } else if (!is_valid_inet_email(email))
	  croak_custom_message("MEMBER_BIRTH_BADEMAIL", "custom/member_birth_failed.html", "The email address you entered does not appear valid.", TRUE, NULL);


     if ((errmsg = (char *)Hazel_login__username_malformed(username)))
	  croak_custom_message("MEMBER_BIRTH_BADUSER", "custom/member_birth_failed.html", "The username you entered is invalid: %why", TRUE, "%why", errmsg, NULL);

     newpass  = get_var_as_string(DICT_INPUT, "MEMBER_NEWPASS");
     if (!*newpass)
	  croak_custom_message("MEMBER_BIRTH_NOPASS", "custom/member_birth_failed.html", "You didn't enter a password for your member account.", TRUE, NULL);
     else if ((errmsg = (char *)Hazel_login__password_malformed(newpass)))
	  croak_custom_message("MEMBER_BIRTH_BADPASS", "custom/member_birth_failed.html", "The password you entered is invalid: %why", TRUE, "%why", errmsg, NULL);

     newpass2 = get_var_as_string(DICT_INPUT, "MEMBER_NEWPASS2");
     if (!*newpass2)
	  croak_custom_message("MEMBER_BIRTH_NOPASS2", "custom/member_birth_failed.html", "You didn't confirm your chosen password.", TRUE, NULL);
     else if (!strsame(newpass, newpass2))
	  croak_custom_message("MEMBER_BIRTH_BADPASS2", "custom/member_birth_failed.html", "Your new password and confirmation entry do not match.", TRUE, NULL);

     lowercase(username);
     member = Hazel_login__lookup_alias(username);
     if (member) {
	  Var   *tmp_space;
	  char  *hashed_pw, *mismatch;

	  uid = member->uid;
	  tmp_space = new_var(NULL);
	  Hazel_login__dossier_load(uid, tmp_space);
	  hashed_pw = get_var_as_string(tmp_space, "MEMBER_HASHPASS");
	  mismatch = (char *)Hazel_login__password_mismatch(newpass,hashed_pw);
	  nuke_var(tmp_space);
	  free_Hazel_login__Member(member);

	  if (!mismatch) {
	       set_var(DICT_INPUT, "MEMBER_PASSWORD", TYPE_STR,
		       my_strdup(newpass));
	       return plugin_login(parms);
	  }
/* 	  hzdebug("mismatch = \"%s\";", mismatch); */

	  croak_custom_message("MEMBER_BIRTH_DUPUSER", "custom/member_birth_failed.html", "Sorry, but a user with that name already exists.", TRUE, NULL);
     }

     member = new_Hazel_login__Member();
     Hazel_login__Member_set_alias(member, username);


     errmsg = Hazel_login__user_update(member);
     if (errmsg) {
	  /** YYY: leaking errmsg here **/
	  croak_custom_message("MEMBER_BIRTH_FAILED", "custom/member_birth_failed.html", "Failed to update local user aliases file: %why.  This is likely the result of a server misconfiguration; please contact the webmaster.", TRUE, "%why", errmsg, NULL);
     }
     uid = member->uid;

     md = Hazel_login__allocate_member_directory(uid);
     if (!md || !fn_exists(md, "r"))
	  croak_custom_message("MEMBER_BIRTH_FAILED", "custom/member_birth_failed.html", "Failed to access your user directory %md.  This is likely the result of a server misconfiguration; please contact the webmaster.", TRUE, "%md", md, NULL);

     if (get_var_as_boolean(DICT_CONFIG, "MEMBER_BIRTH_VALIDATES"))
	     Hazel_login__login_member(member);

     if (strisame(get_var_as_string(DICT_CONFIG, "BIRTH_ACTION"),
		  "checkout")) {
	  char *templatefn;

	  templatefn = get_template_pathname("checkout");
	  print_template(templatefn);
	  my_free(templatefn);
     } else {
	  speak_custom_message("MEMBER_BIRTH", "message", "Thank you for taking the time to become a member.  A confirmation email is on its way.", TRUE, NULL);
     }

     if (!get_var_as_boolean(DICT_SHOPPER, "BILL_EMAIL"))
	  set_var(DICT_SHOPPER, "BILL_EMAIL", TYPE_STR, my_strdup(email));
     if (!get_var_as_boolean(DICT_SHOPPER, "MEMBER_EMAIL"))
	  set_var(DICT_SHOPPER, "MEMBER_EMAIL", TYPE_STR, my_strdup(email));

     /** Save both fields into %HZE tree for later authentication. */
     set_var(DICT_SHOPPER, "MEMBER_HASHPASS", TYPE_STR,
	     Hazel_login__encrypt_password(newpass));

     subject = get_var_as_string(DICT_CONFIG, "MEMBER_BIRTH_SUBJECT");
     if (!*subject)
	  subject = "Welcome to %HZM_STORE_NAME!";
     subject = hzmlsub(subject);

     if (*email)
	  Hazel_login__mail_template_to_member(email,
					       subject,
					       "member_birth.txt");

     Hazel_login__dossier_save(uid);

     return PLUGIN_HANDLED;
}


int plugin_logout(Var *parms)
{
     int                   uid;
     Hazel_login__Member  *member;
     
     uid = Hazel_login__is_authenticated();
     if (!uid) {
	  speak_custom_message("MEMBER_LOGOUT_BADAUTH", "member_logout_failed",
			       "You aren't logged in.", TRUE, NULL);
	  return PLUGIN_HANDLED;
     }

     member = Hazel_login__lookup_uid(uid);
     if (!member) {
	  speak_custom_message("MEMBER_LOGOUT_BADUSER", "member_logout_failed",
			       "You don't exist.", TRUE, NULL);
	  return PLUGIN_HANDLED;
     }

     /** Save the dossier before we logout. **/
     Hazel_login__maybe_save_dossier();

     /** Unset the tokens which specify the user as logged in. **/
     unset_var(DICT_HAZEL, "MEMBER_VALIDATED");
     unset_var(DICT_HAZEL, "MEMBER_USERNAME");
     unset_var(DICT_HAZEL, "MEMBER_USERID");

     Hazel_login__Member_set_token(member, NULL);
     unset_var(DICT_SHOPPER, "ACCOUNT_NAME");
     unset_var(DICT_SHOPPER, "MEMBER_TOKEN");
     Hazel_login__user_update(member);
     free_Hazel_login__Member(member);

     if (get_var_as_boolean(DICT_ARGS, "LOGOUT_FORGETME")) {
	  hzdebug("LOGOUT_FORGETME");
	  forget_client();
     } else {
	  if (get_var_as_boolean(DICT_ARGS, "LOGOUT_EMPTY_CART")) {
	       hzdebug("LOGOUT_EMPTY_CART");
	       nuke_selected();
	  }

	  if (get_var_as_boolean(DICT_ARGS, "LOGOUT_CLEAR_INFO")) {
	       hzdebug("LOGOUT_CLEAR_INFO");
	       nuke_userfile_client_data();
	  }
     }


     speak_custom_message("MEMBER_LOGOUT", "message",
			  "You have been logged out.", TRUE, NULL);

     return PLUGIN_HANDLED;
}

int plugin_chpass(Var *parms)
{
     int    uid = 0, isauthed = 0;
     char  *username, *newpass, *errmsg;
     Hazel_login__Member  *member;

/*      hzdebug("members::plugin_chpass"); */

     username = get_var_as_string(DICT_INPUT, "MEMBER_USERNAME");

     if (*username)
	  ;
     else if (!get_var_as_boolean(DICT_CONFIG, "MEMBER_CHPASS_ALLOW_AUTHED"))
	  isauthed = 0;
     else if ((isauthed = Hazel_login__is_authenticated()))
	  username = get_var_as_string(DICT_HAZEL, "MEMBER_USERNAME");
     else
	  croak_custom_message("MEMBER_CHPASS_NOUSER", "custom/member_chpass_failed.html", "You must enter your registered username.", TRUE, NULL);

     lowercase(username);
     member = Hazel_login__lookup_alias(username);
     if (!member)
	  croak_custom_message("MEMBER_CHPASS_BADUSER", "custom/member_chpass_failed.html", "Sorry, but no such username is registered.  Double-check and try again.", TRUE, NULL);
     uid = member->uid;
     free_Hazel_login__Member(member);

     newpass = get_var_as_string(DICT_INPUT, "MEMBER_NEWPASS");
     if (*newpass) {
	  char  *newpass2, *mismatch;

	  if (isauthed == uid)
	       ; /** we allow authenticated users to change password **/
	  else {
	       char *hashed_pw, *clear_pw;

	       hashed_pw = get_var_as_string(DICT_SHOPPER, "MEMBER_HASHPASS");
	       clear_pw  = get_var_as_string(DICT_INPUT, "MEMBER_PASSWORD");

	       mismatch = (char *)Hazel_login__password_mismatch(
		    clear_pw, hashed_pw);
	       if (mismatch)
		    croak_custom_message("MEMBER_CHPASS_BADAUTH", "custom/member_chpass_failed.html", "Sorry, but you must login with your current password if you wish to specify a new one.  If you don't remember your old password, leave the new password fields blank to be mailed a new one.", TRUE, NULL);
	  }

	  if ((errmsg = (char *)Hazel_login__password_malformed(newpass)))
	       croak_custom_message("MEMBER_CHPASS_BADPASS", "custom/member_chpass_failed.html", "The password you entered is invalid: %why", TRUE, "%why", errmsg, NULL);

	  newpass2 = get_var_as_string(DICT_INPUT, "MEMBER_NEWPASS2");
	  if (!*newpass2)
	       croak_custom_message("MEMBER_CHPASS_NOPASS2", "custom/member_chpass_failed.html", "You didn't confirm your new password.", TRUE, NULL);
	  else if (!strsame(newpass, newpass2))
	       croak_custom_message("MEMBER_CHPASS_BADPASS2", "custom/member_chpass_failed.html", "Your new password and confirmation entry do not match.", TRUE, NULL);

	  newpass = my_strdup(newpass);

	  /** must LOAD dossier here lest we save an empty record below! */
	  Hazel_login__dossier_load(uid, DICT_SHOPPER);
	  set_var(DICT_SHOPPER, "MEMBER_NEWPASS", TYPE_STR, newpass);
	  set_var(DICT_SHOPPER, "MEMBER_HASHPASS", TYPE_STR,
		  Hazel_login__encrypt_password(newpass));

/* 	  hzdebug("ChPass: MEMBER_NEWPASS = \"%s\";", get_var_as_string(DICT_SHOPPER, "MEMBER_NEWPASS")); */
/* 	  hzdebug("ChPass: MEMBER_HASHPASS = \"%s\";", get_var_as_string(DICT_SHOPPER, "MEMBER_HASHPASS")); */
     }
     else
	  croak_custom_message("MEMBER_CHPASS_NOPASS", "custom/member_chpass_failed.html", "You didn't enter a new password.", TRUE, NULL);

     if (strisame(get_var_as_string(DICT_CONFIG, "CHPASS_ACTION"),
		  "checkout")) {
	  char *templatefn;

	  templatefn = get_template_pathname("checkout");
	  print_template(templatefn);
	  my_free(templatefn);
     } else {
	  speak_custom_message("MEMBER_CHPASS", "message", "Your new password will be emailed to your registered address.", TRUE, NULL);
     }

     if (1) {
	  char  *subject, *email;

	  subject = get_var_as_string(DICT_CONFIG, "MEMBER_CHPASS_SUBJECT");
	  if (!*subject)
	       subject = "New %HZM_STORE_NAME Password";
	  subject = hzmlsub(subject);

	  email = get_var_as_string(DICT_SHOPPER, "MEMBER_EMAIL");
	  /* 20060126 meb: sometimes MEMBER_EMAIL isn't set yet so take BILL_EMAIL */
	  if (!*email)
	       email = get_var_as_string(DICT_SHOPPER, "BILL_EMAIL");

          Hazel_login__mail_template_to_member(email,
					    subject,
					    "member_chpass.txt");
     }

     Hazel_login__dossier_save(uid);

     return PLUGIN_HANDLED;
}

int Hazel_login__action_repass(void)
{
     int    uid;
     char  *username, *newpass;
     Hazel_login__Member  *member;
     Var *tmpdossier;

     /* hzdebug("members::plugin_repass"); */

     username = get_var_as_string(DICT_INPUT, "MEMBER_USERNAME");
     if (!*username)
	  croak_custom_message("MEMBER_REPASS_NOUSER", "custom/member_repass_failed.html", "You must enter your registered username.", TRUE, NULL);

     lowercase(username);
     member = Hazel_login__lookup_alias(username);

     if (!member)
	  croak_custom_message("MEMBER_REPASS_BADUSER", "custom/member_repass_failed.html", "Sorry, but no such username is registered.  Double-check and try again.", TRUE, NULL);
     uid = member->uid;

     hzdebug("member username: [%s]", username);
     hzdebug("member found #%d %s <%s>", member->uid,member->alias,member->token);

     free_Hazel_login__Member(member);

     tmpdossier = new_var(NULL);
     Hazel_login__dossier_load(uid, tmpdossier);

     if (get_var_as_boolean(DICT_CONFIG, "MEMBER_REMEMBER_FORGOTTEN")) {
	  char  *hashed_pw;

	  hashed_pw = get_var_as_string(tmpdossier, "MEMBER_HASHPASS");
	  newpass = Hazel_login__decrypt_password(hashed_pw);

	  if (!newpass) {
	       set_var(DICT_HAZEL, "MEMBER_NEEDS_NEWPASS", TYPE_INT, 1);
	       newpass = Hazel_login__random_word(get_var_as_integer(DICT_CONFIG, "MEMBER_PASSWORD_MINLEN", 5));
	  }

	  set_var(tmpdossier, "MEMBER_NEWPASS", TYPE_STR, newpass);
	  set_var(tmpdossier, "MEMBER_HASHPASS", TYPE_STR,
		  Hazel_login__encrypt_password(newpass));
     } else {
	  set_var(DICT_HAZEL, "MEMBER_NEEDS_NEWPASS", TYPE_INT, 1);
	  newpass = Hazel_login__random_word(
	       get_var_as_integer(DICT_CONFIG, "MEMBER_PASSWORD_MINLEN", 5));
	  set_var(tmpdossier, "MEMBER_NEWPASS", TYPE_STR, newpass);
	  set_var(tmpdossier, "MEMBER_HASHPASS", TYPE_STR,
		  Hazel_login__encrypt_password(newpass));
     }


     speak_custom_message("MEMBER_REPASS", "message", "Your new password will be emailed to your registered address.", TRUE, NULL);

     if (1) {
	  char  *subject, *email;

	  subject = get_var_as_string(DICT_CONFIG, "MEMBER_REPASS_SUBJECT");
	  if (!*subject)
	       subject = "New %HZM_STORE_NAME Password";

	  subject = hzmlsub(subject);

	  email = get_var_as_string(tmpdossier, "MEMBER_EMAIL");

	  /* 20060126 meb: sometimes MEMBER_EMAIL isn't set yet so take BILL_EMAIL */
	  if (!*email)
	       email = get_var_as_string(tmpdossier, "BILL_EMAIL");

	  Hazel_login__mail_password_template_to_member(tmpdossier,
				    subject,
				    "member_repass.txt");

     }

     Hazel_login__dossier_save_raw(uid, tmpdossier);
     nuke_var(tmpdossier);

     return PLUGIN_HANDLED;
}

/* Save the end-game shopper data back to the membership dossier
 * file.  Perhaps this should be done after every action with
 * a plugin_post_action?
 *
 * Return PLUGIN_PASS
 */
int plugin_order_finished(Var *parms)
{
     Hazel_login__maybe_save_dossier();
     return PLUGIN_PASS;
}

/* If no user file has been found, then check for a hazelmember
 * cookie.  If it exists and its value is validated, then we
 * load up the user's dossier.
 *
 * Note that as of 20071022 'encrypted_token' may not be encrypted 
 * if it's just a client id but we still need to support the old way.
 *
 * Return Plugin Status
 */
int plugin_welcome(Var *parms)
{
     char  *encrypted_token;
     int    uid;
     Hazel_login__Member *member = NULL;

     encrypted_token = get_var_as_string(DICT_COOKIES, "HAZELMEMBER");
     if (!*encrypted_token)
	  return PLUGIN_PASS;

	if (strwhite(encrypted_token))
		return PLUGIN_PASS;

     member = Hazel_login__authenticate_token(encrypted_token);
     if (!member)
	  return PLUGIN_PASS;

     /* This check should NEVER be true */
     if (strwhite(member->token)) {
          hzdebug("plugin_welcome: user %d authenticated, but they have a blank token!", member->uid);
          unset_var(DICT_HAZEL, "MEMBER_VALIDATED");
          unset_var(DICT_HAZEL, "MEMBER_USERNAME");
          unset_var(DICT_HAZEL, "MEMBER_USERID");
          unset_var(DICT_SHOPPER, "MEMBER_TOKEN");

          return PLUGIN_PASS;
     }

     /*
      * This check should also NEVER be true, but we're still 
      * experiencing members logging in as others
      * so I want to see if we're getting some kind of mismatch 
      * here (20071024 meb)
      */
     if (!strsame(member->token, encrypted_token)) {
          hzdebug("plugin_welcome: user %d authenticated, but member token [%s] doesn't match cookie token [%s]!", member->uid, member->token, encrypted_token);
          unset_var(DICT_HAZEL, "MEMBER_VALIDATED");
          unset_var(DICT_HAZEL, "MEMBER_USERNAME");
          unset_var(DICT_HAZEL, "MEMBER_USERID");
          unset_var(DICT_SHOPPER, "MEMBER_TOKEN");

          return PLUGIN_PASS;
     }

     uid = member->uid;
     free_Hazel_login__Member(member);

     set_var(DICT_SHOPPER, "MEMBER_TOKEN", TYPE_STR,
          my_strdup(encrypted_token));

     hzdebug("plugin_welcome: before dossier loaded:  We have determined this is uid [%d] based on cookied member_token.  Current ACCOUNT_NAME in user file is [%s]", uid, get_var_as_string(DICT_SHOPPER, "ACCOUNT_NAME"));

     Hazel_login__dossier_load(uid, DICT_SHOPPER);

     hzdebug("plugin_welcome: after dossier loaded:  We have determined this is uid [%d] based on cookied member_token.  Current ACCOUNT_NAME in user file is [%s]", uid, get_var_as_string(DICT_SHOPPER, "ACCOUNT_NAME"));
     
/*     hzdebug("members.c::plugin_welcome: cookie login succeeded"); */

     return PLUGIN_HANDLED;
}

#ifndef STATIC_PLUGINS_DISABLE_HAM

/*******************************************************************/
/***** HAM Functions ***********************************************/
/*******************************************************************/

int Hazel_login__HAM_HZML_load_member_tokens(Hazel_login__Member *member)
{
     Var  *dossierspace, *ev;
     char *keyname;
     int   readfields = 0, uid;

     if (!member)
	  return -1;

     /** Set the uid variable to the one we found. **/
     uid = member->uid;

     set_var(DICT_HAZEL, "HAM_MEMBER_USERID", TYPE_INT, uid);
     set_var(DICT_HAZEL, "HAM_MEMBER_USERNAME", TYPE_STR,
	     my_strdup(member->alias));
     set_var(DICT_HAZEL, "HAM_MEMBER_PATH", TYPE_STR,
	     Hazel_login__allocate_member_directory(uid));

     dossierspace = new_var(NULL);
     Hazel_login__dossier_load(uid, dossierspace);

     /** This block inserts each dossier value into the
	 %HZH_HAM_MEMBER_* namespace, which is greedier,
	 but arguably better. **/

     for (ev = dossierspace->next; ev; ev = ev->next) {
	  keyname = dupsprintf("HAM_MEMBER_%s", var_name(ev));
	  UPPERCASE(keyname);

	  /** Only write it if it doesn't already exist. **/
	  if (!var_exists(DICT_HAZEL, keyname))
	       set_var(DICT_HAZEL, keyname, TYPE_STR,
		       my_strdup(var_as_string(ev)));

	  readfields++;
	  my_free(keyname);
     }

     nuke_var(dossierspace);
     return readfields;
}

char *Hazel_login__HAM_HZML_save_member_tokens(Hazel_login__Member *member)
{
     Var  *dossierspace, *ev;
     char *inputname, *keyname;
     int    wrotefields = 0, uid;
     char  *inputprefix, *err = NULL;
     int    inputskipahead;

     if (!member)
	  return my_strdup("null member");

     inputprefix = "HAM_MEMBER_";
     inputskipahead = strlen(inputprefix);

     /** Set the uid variable to the one we found. **/
     uid = member->uid;

     dossierspace = new_var(NULL);
     Hazel_login__dossier_load(uid, dossierspace);

     for (ev = DICT_ARGS->next; ev; ev = ev->next) {
	  inputname = var_name(ev);
	  if (!stribeg(inputname, inputprefix))
	       continue;

	  inputname += inputskipahead;
	  keyname = my_strdup(inputname);
	  UPPERCASE(keyname);

	  set_var(dossierspace, keyname, TYPE_STR,
		  my_strdup(var_as_string(ev)));

	  wrotefields++;
	  my_free(keyname);
     }

     err = Hazel_login__dossier_save_raw(uid, dossierspace);
     nuke_var(dossierspace);

     return err;
}

int Hazel_login__HAM_action_birth_member(void)
{
     char  *email, *username, *newpass, *newpass2, *fn, *md;
     char  *err = NULL, *suberr = NULL;
     int    uid = -1;
     Var   *dossierspace;
     Hazel_login__Member  *member = NULL;
     char  *subject = NULL;

     HAM_challenge_user("members:a", TRUE);

     username = get_var_as_string(DICT_ARGS, "USERNAME");
     lowercase(username);  /** canonicalize **/
     email = get_var_as_string(DICT_ARGS, "EMAIL");
     newpass  = get_var_as_string(DICT_ARGS, "NEWPASS");
     newpass2 = get_var_as_string(DICT_ARGS, "NEWPASS2");

     if (!*newpass && !*newpass2) {
	  char  *randpass;

	  /** If neither NEWPASS nor NEWPASS2 were sent, generate a **/
	  /** new random password at birth. **/

	  randpass = Hazel_login__random_word(get_var_as_integer(DICT_CONFIG, "MEMBER_PASSWORD_MINLEN", 5));
	  set_var(DICT_ARGS, "NEWPASS", TYPE_STR, my_strdup(randpass));
	  set_var(DICT_ARGS, "NEWPASS2", TYPE_STR, my_strdup(randpass));
	  my_free(randpass);

	  newpass  = get_var_as_string(DICT_ARGS, "NEWPASS");
	  newpass2 = get_var_as_string(DICT_ARGS, "NEWPASS2");
     }

     dossierspace = new_var(NULL);

     if (!*username)
	  err = dupsprintf("No new username entered.");
     else if (!*email)
	  err = dupsprintf("No email address entered.");
     else if ((suberr = (char *)Hazel_login__username_malformed(username)))
	  err = dupsprintf("New username is not allowed: %s", suberr);
     else if (!*newpass)
	  err = dupsprintf("No new password entered.");
     else if ((suberr = (char *)Hazel_login__password_malformed(newpass)))
	  err = dupsprintf("New password is not allowed: %s", suberr);
     else if (!*newpass2)
	  err = dupsprintf("No confirmation password entered.");
     else if (!strsame(newpass, newpass2))
	  err = dupsprintf("New passwords do not match.");
     else if ((member = Hazel_login__lookup_alias(username))) {
	  err = dupsprintf("A member with that username already exists.");
	  member = NULL;
     } else {
	  member = new_Hazel_login__Member();
	  Hazel_login__Member_set_alias(member, username);

	  suberr = Hazel_login__user_update(member);
	  if (suberr) {
	       err = dupsprintf("Failed to add new member: %s", suberr);
	  } else {
	       uid = member->uid;

	       md = Hazel_login__allocate_member_directory(uid);
	       if (!md || !fn_exists(md, "r")) {
		    err = dupsprintf("Failed to create member directory %s", md);
	       } else if (get_var_as_boolean(DICT_ARGS, "SENDMAIL")) {

		    subject = get_var_as_string(DICT_CONFIG,
						"MEMBER_BIRTH_SUBJECT");
		    if (!*subject)
			 subject = "Welcome to %HZM_STORE_NAME!";
		    subject = hzmlsub(subject);

		    /** set these for use in the email template **/
		    set_var(DICT_SHOPPER, "MEMBER_USERNAME", TYPE_STR,
			    my_strdup(username));
		    set_var(DICT_SHOPPER, "MEMBER_NEWPASS", TYPE_STR,
			    my_strdup(newpass));

		    set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
		         dupsprintf("<div class=\"okmsg\"><p>New member %s created with password %s; email sent to %s.</p></div>", username, newpass, email));
	       } else {
		    set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, 
		         dupsprintf("<div class=\"okmsg\"><p>New member %s created with password %s.</p></div>", username, newpass));
	       }

	       set_var(dossierspace, "BILL_EMAIL", TYPE_STR, 
	            my_strdup(email));
	       set_var(dossierspace, "MEMBER_EMAIL", TYPE_STR, 
	            my_strdup(email));

	       set_var(dossierspace, "MEMBER_HASHPASS", TYPE_STR,
		    Hazel_login__encrypt_password(newpass));

	       Hazel_login__dossier_save_raw(uid, dossierspace);
	  }
     }

     nuke_var(dossierspace);

     if (member)
	  Hazel_login__HAM_HZML_load_member_tokens(member);

     if (err)
	  set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, dupsprintf("<div class=\"errmsg\"><p>%s</p></div>", err));

     fn = HAM_get_system_pathname("templates/detail_member.html");
     HAM_print_template(fn);
     my_free(fn);

     /*
      * Send email down here to avoid a premature header dump
      * from my_send_mail's comments around a mail attempt. 
      */
     if (subject)
	  Hazel_login__mail_template_to_member(email, subject, 
	       "member_birth.txt");

     HAM_log_action("add_member(%d)", uid);

     return PLUGIN_HANDLED;
}

int Hazel_login__HAM_action_update_member(void)
{
     int                  uid = 0;
     char                *alias, *fn;
     Hazel_login__Member *member = NULL;
     char                *err = NULL;

     HAM_challenge_user("members:w", TRUE);

     uid = get_var_as_integer(DICT_ARGS, "USERID", 0);
     if (uid > 0) {
	  member = Hazel_login__lookup_uid(uid);
	  if (!member)
	       err = dupsprintf("<div class=\"errmsg\"><p>Given userid was not found.</p></div>");
     } else {
	  alias = get_var_as_string(DICT_ARGS, "USERNAME");
	  lowercase(alias);
	  if (!*alias)
	       err = dupsprintf("<div class=\"errmsg\"><p>No userid or username specification given.</p></div>");
	  else if ((member = Hazel_login__lookup_alias(alias)))
	       ; /* got it! */
	  else
	       err = dupsprintf("<div class=\"errmsg\"><p>Given username was not found.</p></div>");
     }

     if (member) {
	  char  *suberr;
	  suberr = Hazel_login__HAM_HZML_save_member_tokens(member);
	  if (suberr)
	       err = dupsprintf("<div class=\"errmsg\"><p>%s</p></div>",
				suberr);
	  else
	       err = dupsprintf("<div class=\"okmsg\"><p>Member saved.</p></div>");

	  Hazel_login__HAM_HZML_load_member_tokens(member);
     } else {
	  err = dupsprintf("<div class=\"errmsg\"><p>No matching member found.</p></div>");
     }

     if (err)
	  set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, err);

     fn = HAM_get_system_pathname("templates/detail_member.html");
     HAM_print_template(fn);
     my_free(fn);

     HAM_log_action("update_member(%d)", uid);

     return PLUGIN_HANDLED;
}

int Hazel_login__HAM_action_detail_member(void)
{
     int                  uid = 0;
     char                *alias, *fn;
     Hazel_login__Member *member = NULL;
     char                *err = NULL;

     HAM_challenge_user("members:r", TRUE);

     uid = get_var_as_integer(DICT_ARGS, "USERID", 0);
     if (uid > 0) {
	  member = Hazel_login__lookup_uid(uid);
	  if (!member)
	       err = dupsprintf("<div class=\"errmsg\"><p>Given userid was not found.</p></div>");
     } else {
	  alias = get_var_as_string(DICT_ARGS, "USERNAME");
	  lowercase(alias);
	  if (!*alias)
	       err = dupsprintf("<div class=\"errmsg\"><p>No userid or username specification given.</p></div>");
	  else if ((member = Hazel_login__lookup_alias(alias)))
	       ; /* got it! */
	  else
	       err = dupsprintf("<div class=\"errmsg\"><p>Given username was not found.</p></div>");
     }

     if (member)
	  Hazel_login__HAM_HZML_load_member_tokens(member);
     else
	  err = dupsprintf("<div class=\"errmsg\"><p>No matching member found.</p></div>");

     if (err)
	  set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, err);

     fn = HAM_get_system_pathname("templates/detail_member.html");
     HAM_print_template(fn);
     my_free(fn);

     HAM_log_action("detail_member(%d)", uid);

     return PLUGIN_HANDLED;
}

int Hazel_login__HAM_action_admin_delete_member(void)
{
     int                  uid = 0;
     char                *alias, *fn;
     Hazel_login__Member *member = NULL;
     char                *err = NULL;
     bool_t              delconfirm = FALSE, delques = FALSE;

     HAM_challenge_user("members:w", TRUE);

     /* I read in flags as ARG_ fields and set them as %HZH_ tokens */
     delconfirm = get_var_as_boolean(DICT_ARGS, "DELETE_CONFIRM");
     delques = get_var_as_boolean(DICT_ARGS, "DELETE_QUESTION");

     /* set special page flags -- they may be unset below  */
     if (delconfirm)
	  set_var(DICT_HAZEL, "DELETE_CONFIRM", TYPE_INT, 1);
     if (delques)
	  set_var(DICT_HAZEL, "DELETE_QUESTION", TYPE_INT, 1);

     uid = get_var_as_integer(DICT_ARGS, "USERID", 0);
     alias = get_var_as_string(DICT_ARGS, "USERNAME");

     if ((uid == 0) && strwhite(alias)) {
          /* unset flags and drop through */
          unset_var(DICT_HAZEL, "DELETE_QUESTION");
          unset_var(DICT_HAZEL, "DELETE_CONFIRM");
     } else {
          if (uid > 0) {
                member = Hazel_login__lookup_uid(uid);
                set_var(DICT_HAZEL, "USERID", TYPE_INT, uid);
                if (member)
                      set_var(DICT_HAZEL, "USERNAME", TYPE_STR, my_strdup(member->alias));
          } else if (*alias) {
                lowercase(alias);
                member = Hazel_login__lookup_alias(alias);
                set_var(DICT_HAZEL, "USERNAME", TYPE_STR, my_strdup(alias));
                if (member)
                      set_var(DICT_HAZEL, "USERID", TYPE_INT, member->uid);
	  }
          if (member)
                Hazel_login__HAM_HZML_load_member_tokens(member);
          else
                err = dupsprintf("<div class=\"errmsg\"><p>No matching member found.</p></div>");

          if (err) {
               set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, err);
               unset_var(DICT_HAZEL, "DELETE_QUESTION");
          }
     }

     if (delconfirm && member) {
          char *errdel;
          errdel = Hazel_login__user_delete(member);
          if (errdel)
          	err = dupsprintf("<div class=\"errmsg\"><p>There was a problem deleting member (%d) %s: %s</p></div>", uid, alias, errdel);
          else 
          	err = dupsprintf("<div class=\"errmsg\"><p>Member (%d) %s deleted</p></div>", uid, alias);
          set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, my_strdup(err));
          my_free(errdel);
          unset_var(DICT_HAZEL, "DELETE_QUESTION");
          unset_var(DICT_HAZEL, "DELETE_CONFIRM");
     }

     fn = HAM_get_system_pathname("templates/admin_delete_member.html");
     HAM_print_template(fn);
     my_free(fn);

     HAM_log_action("admin_delete_member(%d)", uid);

     return PLUGIN_HANDLED;
}

int Hazel_login__HAM_action_admin_delete_member_cancel(void)
{
     char                *fn;

     HAM_challenge_user("members:w", TRUE);

     unset_var(DICT_HAZEL, "DELETE_QUESTION");
     unset_var(DICT_HAZEL, "DELETE_CONFIRM");
     unset_var(DICT_HAZEL, "USERID");
     unset_var(DICT_HAZEL, "USERNAME");

     set_var(DICT_HAZEL, "MESSAGE", TYPE_STR, "<div class=\"errmsg\"><p>Member Deletion Canceled</p></div>");
     fn = HAM_get_system_pathname("templates/admin_delete_member.html");
     HAM_print_template(fn);
     my_free(fn);

     HAM_log_action("admin_delete_member");

     return PLUGIN_HANDLED;
}

int Hazel_login__HAM_action_list_members(void)
{
     char                *fn;

     HAM_challenge_user("members:r", TRUE);

     fn = HAM_get_system_pathname("templates/list_members.html");
     HAM_print_template(fn);
     my_free(fn);

     HAM_log_action("list_members()");

     return PLUGIN_HANDLED;
}

/* Rewrote Members_Loop to take in Search Parameters (meb 20071014) */
char *Hazel_login__do_HZML_HAM_Members_Loop(TagDef *tag)
{
     Var   *all, *each, *fields;
     char  *uname, *val;
     Text  *item;
     int    i = 1, uid;
     Text  *full;

     /** Hazel-HAM-Members-Loop
	 Each iteration is %HZH_WORD1=uid,%HZH_WORD2=username.
     */

     fields = new_var(NULL);
     to_fields(tag->def_done, fields, TRUE, 0);
     HZMLify_fields(fields);

     /* look for any args to HAM_Members_Loop */
     uid = get_var_as_integer(fields, "USERID", 0);
     uname = get_var_as_string(fields, "USERNAME");

     all = Hazel_login__member_list(uid, uname);
     if (!all)
	  return my_strdup("");

     full = new_text(NULL);

     for (each = all->next; each; each = each->next) {
	  set_var(DICT_HAZEL, "LOOP_COUNT", TYPE_INT, i);
	  set_var(DICT_HAZEL, "WORD1", TYPE_STR, my_strdup(var_name(each)));
	  set_var(DICT_HAZEL, "WORD2", TYPE_STR, my_strdup(var_as_string(each)));

	  item = render_HZML_Text(tag->body, FALSE);
	  text_addstring(full, text_tostring(item));
	  free_text(item);
	  i++;
     }

     set_var(DICT_HAZEL, "LOOP_TOTAL", TYPE_INT, i);

     val = text_tostring(full);
     free_text(full);
     nuke_var(all);

     return val;
}

int HAM_plugin_authed_action(Var *parms)
{
     char  *action;

     action = get_var_as_string(DICT_SHOPPER, "ACTION");

     if (strisame(action, "detail_member")) {
/* 	  "arg_userid = userid"; */
/* 	  "arg_username = username"; */
          return Hazel_login__HAM_action_detail_member();
     } else if (strisame(action, "birth_member")) {
/* 	  "arg_username = new user name"; */
/* 	  "arg_email = new user email"; */
/* 	  "?arg_newpass = new user password"; */
/* 	  "?arg_newpass2 = (confirmed)"; */
/* 	  "?arg_sendmail = true to send mail to new user"; */
          return Hazel_login__HAM_action_birth_member();
     } else if (strisame(action, "update_member")) {
/* 	  "arg_userid = userid"; */
/* 	  "arg_ham_member_* = dossier fields"; */
          return Hazel_login__HAM_action_update_member();
     } else if (strisame(action, "list_members")) {
          return Hazel_login__HAM_action_list_members();
     } else if (strisame(action, "admin_delete_member")) {
          return Hazel_login__HAM_action_admin_delete_member();
     } else if (strisame(action, "admin_delete_member_cancel")) {
          return Hazel_login__HAM_action_admin_delete_member_cancel();
     }

     return PLUGIN_PASS;
}

int plugin_init(void)
{
     register_HZML_function("/HAZEL_HAM_MEMBERS_LOOP",
          Hazel_login__do_HZML_HAM_Members_Loop);

     return PLUGIN_PASS;
}

#endif /* STATIC_PLUGINS_DISABLE_HAM */
