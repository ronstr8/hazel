
#ifndef HAZEL_CONFIG_H
#define HAZEL_CONFIG_H

#define HAZEL_CONFIG_STRING \
"########################################################################\n"\
"# ==================================================================== #\n"\
"# ===== hazel.config ================================================= #\n"\
"# ===== For more detailed information on each of these options, see  = #\n"\
"# ===== the Hazel documentation at http://hazel.netsville.com/docs/. = #\n"\
"# ==================================================================== #\n"\
"########################################################################\n"\
"\n"\
"########################################################################\n"\
"# ===== Registration Data ============================================ #\n"\
"########################################################################\n"\
"\n"\
"# HAZEL_SERNO is your catalog's serial number.  HARDGOODS_KEY is the key\n"\
"# you were given when you registered Hazel.\n"\
"HAZEL_SERNO:\n"\
"\n"\
"H3_HARDGOODS_KEY:\n"\
"H3_SOFTGOODS_KEY:\n"\
"SEARCH_KEY:\n"\
"OPTIONS_KEY:\n"\
"\n"\
"H4_HARDGOODS_KEY:\n"\
"\n"\
"########################################################################\n"\
"# ===== File Paths =================================================== #\n"\
"########################################################################\n"\
"\n"\
"# CAT_DIR is the location of your support files. (rules, templates, etc.)\n"\
"# DOC_DIR is the location of your HTML files.\n"\
"# CGI_DIR is the location of your program files. (hazel.cgi, hazel.config)\n"\
"CAT_DIR:\n"\
"DOC_DIR:\n"\
"CGI_DIR:\n"\
"\n"\
"########################################################################\n"\
"# ===== URL ========================================================== #\n"\
"########################################################################\n"\
"\n"\
"# HTTP_CGI_BIN is the URL for your Hazel CGI files.\n"\
"# HTTP_DOC_ROOT is the URL for your catalog's HTML directory.\n"\
"HTTP_DOC_ROOT:\n"\
"HTTP_CGI_BIN:\n"\
"\n"\
"# If you're using a secure server, set HTTPS_ENABLED to 1 and enter the\n"\
"# secure URL for your CGI and HTML files.\n"\
"HTTPS_ENABLED:0\n"\
"HTTPS_DOC_ROOT:\n"\
"HTTPS_CGI_BIN:\n"\
"\n"\
"# Set HTTPS_AUTO to 1 if you'd like Hazel to automatically switch\n"\
"# shoppers into secure mode when they reach the checkout stage.\n"\
"HTTPS_AUTO:1\n"\
"\n"\
"# Set HTTPS_ALWAYS to 1 if you want to serve your entire catalog through\n"\
"# a secure server. This is useful only when the corresponding HTTP and\n"\
"# HTTPS fields above are the same.  It prevents Hazel from redirecting\n"\
"# to nonsecure mode when the shopper is merely browsing the catalog.\n"\
"HTTPS_ALWAYS:0\n"\
"\n"\
"########################################################################\n"\
"# ===== E-mail ======================================================= #\n"\
"########################################################################\n"\
"\n"\
"# ORDER_RECIPIENTS receive e-mail from Hazel when an order is submitted. You\n"\
"# may specify more than one address, separated by spaces. ORDER_SUBJECT is\n"\
"# the subject of all e-mail sent by Hazel.  Set MAIL_SHOPPER to 1 if you'd\n"\
"# like confirmation e-mail sent to shoppers.\n"\
"\n"\
"ORDER_RECIPIENTS:\n"\
"ORDER_SUBJECT: %HZM_STORE_NAME HAZEL ORDER \n"\
"MAIL_SHOPPER:1\n"\
"\n"\
"# If you're using Hazel on a UNIX system, enter the path to the `sendmail`\n"\
"# program in MAIL_PATH.  If you're using Hazel on a Windows system, enter\n"\
"# the hostname of your mail server in MAIL_HOST.\n"\
"\n"\
"MAIL_HOST:\n"\
"MAIL_PATH:\n"\
"\n"\
"########################################################################\n"\
"# ===== Store Information ============================================ #\n"\
"########################################################################\n"\
"\n"\
"# STORE_EMAIL should be a single e-mail address.  It will be used as\n"\
"# the Reply-to for mail sent to customers.\n"\
"STORE_EMAIL:\n"\
"\n"\
"# STORE_NAME is accessed as %HZM_STORE_NAME for the default title on\n"\
"# all of your Hazel templates.  Likewise, STORE_PHONE is given as a\n"\
"# contact number if shoppers have a problem.  STORE_HOMEPAGE is used\n"\
"# on the receipt template as a link back to your homepage.\n"\
"STORE_NAME:\n"\
"STORE_PHONE:\n"\
"STORE_HOMEPAGE:\n"\
"\n"\
"# These STORE_* fields are used only on Hazel's printout template\n"\
"# as address and fax information for mailed orders, but you can of\n"\
"# course use them elsewhere as %HZM_* tokens.\n"\
"STORE_FAX:\n"\
"STORE_ADDRESS1:\n"\
"STORE_ADDRESS2:\n"\
"\n"\
"\n"\
"########################################################################\n"\
"# ===== Miscellaneous Options ======================================== #\n"\
"########################################################################\n"\
"\n"\
"# START_PAGE is the default file shown to new shoppers.  This is NOT a URL; it\n"\
"# is the name of a file in your DOC_DIR directory.\n"\
"START_PAGE:start.html\n"\
"\n"\
"# Hazel will append a record of each order to a file named in ORDERS_DB\n"\
"# in your CAT_DIR directory.\n"\
"ORDERS_DB:orders.txt\n"\
"\n"\
"# If you change the name of your hazel.cgi, be sure to set the field below.\n"\
"# We suggest you don't change the name unless your system requires it.  The\n"\
"# name must contain the string Hazel (any case).\n"\
"HAZEL_NAME:hazel.cgi\n"\
"\n"\
"\n"\
"########################################################################\n"\
"# ==================================================================== #\n"\
"# ===== You shouldn't have to edit anything beyond this point. ======= #\n"\
"# ==================================================================== #\n"\
"########################################################################\n"\
"\n"\
"########################################################################\n"\
"# ===== Tweaks ======================================================= #\n"\
"########################################################################\n"\
"\n"\
"# These options apply dubiously useful tweaks to your catalog.  These\n"\
"# and many more are documented at http://hazel.netsville.com/docs/.\n"\
"\n"\
"CHECK_CCN: 1\n"\
"CHECK_CCD: 1\n"\
"CHECK_EMAIL: 1\n"\
"SUBST_BASE: 1\n"\
"HZML_RULES: field.rules\n"\
"\n"\
"PRODUCTS_FILE: products.txt\n"\
"OPTIONS_FILE: options.txt\n"\
"TEMPLATE_NAME_FORMAT: %s.html\n"

#endif

