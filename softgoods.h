
#ifndef SOFTGOODS_H

#define SOFTGOODS_H 1

#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>

#include "defines.h"
#include "cgi.h"
#include "store.h"
#include "os.h"

#define SOFTGOODS_DEFAULT_EXPIRE_PERIOD   3600

#define SOFTGOODS_PICKUP_FIELD            "PICKUP_FN"
#define SOFTGOODS_EXPIRE_FIELD            "PICKUP_EXPIRES"
#define SOFTGOODS_EXPIRE_FIELD_DEFAULT    "DEFAULT_PICKUP_EXPIRES"
#define SOFTGOODS_INLINE_FIELD            "PICKUP_INLINE"
#define SOFTGOODS_INLINE_FIELD_DEFAULT    "DEFAULT_PICKUP_INLINE"


#define DEFAULT_SOFTGOODS_PICKUP_SEED     "MGCDFlmRefrvXa9QB41bqIjdxsASutipUyN0wnZ2P3gJocTOKz6hHVEWL87Yk5"

#define PICKUP_DATE_STRLEN 14

typedef struct Pickup Pickup;

struct Pickup {
  char      *fn;
  char      *id;
  char       expires[PICKUP_DATE_STRLEN+1];
  bool_t     is_inline;
};

Pickup  *new_pickup(const char *id, const char *fn, const char *exp, bool_t is_inline);
void     free_pickup(Pickup *pu);

void     initialize_pickups(void);
Pickup  *verify_pickup(const char *id);
char *Hazel_pickup_url_extended(Pickup *pu);

/* Pickup  *retrieve_pickup(const char *id);  What is this??? */

int      pickup_file(const char *fn, bool_t is_inline);
int      purge_pickups(void);

/** General way to deliver any filename over HTTP. **/
int      deliver_file(const char *fn, const char *suggested_name);

#endif

