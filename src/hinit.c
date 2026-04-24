
#include "defines.h"

char  *bytemark;
char   HZML_Tag_Open  = '<';
char   HZML_Tag_Close = '>';
int    fast_fgets     = 0;
int    flock_sleep_seconds = -1;
int    flock_max_tries     = -1;

extern void register_standard_HZML_functions(void);
extern void register_search_HZML_functions(void);

/*******************************************************************/
/* Global Hash Definition and Initialization ***********************/
/*******************************************************************/

Var   *DICT_AISLE;
Var   *DICT_ARGS;
Var   *DICT_CONFIG;
Var   *DICT_COOKIES;
Var   *DICT_CURRENCY;
Var   *DICT_CURRENT_ORDER;
Var   *DICT_FIELDS;
Var   *DICT_HAZEL;
Var   *DICT_INPUT;
Var   *DICT_LOOPNAMES;
Var   *DICT_MATCHES;
Var   *DICT_MESSAGES;
Var   *DICT_MIMETYPES;
Var   *DICT_MIVS;
Var   *DICT_NAMES;
Var   *DICT_NOTES;
Var   *DICT_OPTIONS;
Var   *DICT_PICKUPS;
Var   *DICT_PLUGINS;
Var   *DICT_PRODUCTS;
Var   *DICT_SELECTED;
Var   *DICT_SELECTED_PR;
Var   *DICT_SHOPPER;
Var   *DICT_SHOPPER_PR;
Var   *DICT_SHOPPER_RAW;
Var   *DICT_TOTALS;
Var   *DICT_TWEAKS;
Var   *DICT_URL;
Var   *DICT_VARIABLES;

void Hazel_initialize(void)
{
    /* The current page of matching products in an aisle */
    DICT_AISLE         = new_var("[AISLE]"); 

    /* command line `arguments' passed to hazel */
    DICT_ARGS          = new_var("[ARGS]"); 

    /* hazel.config file data */
    DICT_CONFIG        = new_var("[CONFIG]"); 

    /* passed HTTP cookies and their values */
    DICT_COOKIES       = new_var("[COOKIES]"); 

    /* currency conversion rates from currency.rules */
    DICT_CURRENCY      = new_var("[CURRENCY]"); 

    /* the currently selected order */
    DICT_CURRENT_ORDER = NULL;

    /* field rules */
    DICT_FIELDS        = new_var("[FIELDS]"); 

    /* read-only fields used internally by hazel */
    DICT_HAZEL         = new_var("[HAZEL]");

    /* raw CGI query input */
    DICT_INPUT         = new_var("[INPUT]");

    /* %HZE_FOO_NAME => loop file table */
    DICT_LOOPNAMES     = new_var("[LOOPNAMES]"); 

    /* search action matches */
    DICT_MATCHES       = new_var("[MATCHES]"); 

    /* custom/locale messages */
    DICT_MESSAGES      = new_var("[MESSAGES]"); 

    /* mime extension to type translation table, from mime.rules */
    DICT_MIMETYPES     = new_var("[MIMETYPES]"); 

    /* multiple input values */
    DICT_MIVS          = new_var("[MIVS]");

    /* custom pretty names for field values */
    DICT_NAMES         = new_var("[NAMES]"); 

    /* order notes */
    DICT_NOTES         = new_var("[NOTES]");

    /* product option information */
    DICT_OPTIONS       = new_var("[OPTIONS]");

    /* softgoods products registered for pickup */
    DICT_PICKUPS       = new_var("[PICKUPS]"); 

    /* pre-opened plugins */
    DICT_PLUGINS       = new_var("[PLUGINS]"); 

    /* product information */
    DICT_PRODUCTS      = new_var("[PRODUCTS]"); 

    /* items selected by the shopper */
    DICT_SELECTED      = new_var("[SELECTED]"); 

    /* pre-read user file dictionaries, defined on demand */
    DICT_SELECTED_PR   = NULL; 

    /* shopper entered data (sanitized) */
    DICT_SHOPPER       = new_var("[QUERY]"); 

    /* pre-read user file dictionaries, defined on demand */
    DICT_SHOPPER_PR    = NULL; 

    /* raw untouched shopper entered data */
    DICT_SHOPPER_RAW   = new_var("[RAW]"); 

    /* order totals */
    DICT_TOTALS        = new_var("[TOTALS]"); 

    /* merchant-defined inline customization of hazel behaviour */
    DICT_TWEAKS        = new_var("[TWEAKS]"); 

    /* url information from the hazel.config file */
    DICT_URL           = new_var("[URL]"); 

    /* hzml created variables */
    DICT_VARIABLES     = new_var("[VARIABLES]"); 

#ifdef WIN32
    StartWinsock();
#endif

    /* Associate standard set of HZML tags with their handler functions. */
    register_standard_HZML_functions();
    register_search_HZML_functions();
}

void Hazel_deinitialize(void)
{
    if (DICT_AISLE)         { nuke_var(DICT_AISLE);         }
    if (DICT_ARGS)          { nuke_var(DICT_ARGS);          }
    if (DICT_CONFIG)        { nuke_var(DICT_CONFIG);        }
    if (DICT_COOKIES)       { nuke_var(DICT_COOKIES);       }
    if (DICT_CURRENCY)      { nuke_var(DICT_CURRENCY);      }
    if (DICT_CURRENT_ORDER) { nuke_var(DICT_CURRENT_ORDER); }
    if (DICT_FIELDS)        { nuke_var(DICT_FIELDS);        }
    if (DICT_HAZEL)         { nuke_var(DICT_HAZEL);         }
    if (DICT_INPUT)         { nuke_var(DICT_INPUT);         }
    if (DICT_LOOPNAMES)     { nuke_var(DICT_LOOPNAMES);     }
    if (DICT_MATCHES)       { nuke_var(DICT_MATCHES);       }
    if (DICT_MESSAGES)      { nuke_var(DICT_MESSAGES);      }
    if (DICT_MIMETYPES)     { nuke_var(DICT_MIMETYPES);     }
    if (DICT_MIVS)          { nuke_var(DICT_MIVS);          }
    if (DICT_NAMES)         { nuke_var(DICT_NAMES);         }
    if (DICT_NOTES)         { nuke_var(DICT_NOTES);         }
    if (DICT_OPTIONS)       { nuke_var(DICT_OPTIONS);       }
    if (DICT_PICKUPS)       { nuke_var(DICT_PICKUPS);       }
    if (DICT_PLUGINS)       { nuke_var(DICT_PLUGINS);       }
    if (DICT_PRODUCTS)      { nuke_var(DICT_PRODUCTS);      }
    if (DICT_SELECTED)      { nuke_var(DICT_SELECTED);      }
    if (DICT_SELECTED_PR)   { nuke_var(DICT_SELECTED_PR);   }
    if (DICT_SHOPPER)       { nuke_var(DICT_SHOPPER);       }
    if (DICT_SHOPPER_PR)    { nuke_var(DICT_SHOPPER_PR);    }
    if (DICT_SHOPPER_RAW)   { nuke_var(DICT_SHOPPER_RAW);   }
    if (DICT_TOTALS)        { nuke_var(DICT_TOTALS);        }
    if (DICT_TWEAKS)        { nuke_var(DICT_TWEAKS);        }
    if (DICT_URL)           { nuke_var(DICT_URL);           }
    if (DICT_VARIABLES)     { nuke_var(DICT_VARIABLES);     }
}
