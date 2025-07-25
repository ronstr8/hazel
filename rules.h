
#ifndef RULES_H

#define RULES_H 1

#include <time.h>
#include <stdio.h>
#include <math.h>

#include "defines.h"
#include "cgi.h"
#include "os.h"

/* rulecmp functions */
double rulecmp_zip(Var *constant, char *x);
int    rulecmp_int(Var *constant, char *x);
double rulecmp_num(Var *constant, char *x);

double rulecmp_string(Var *c, char *x);
double rulecmp_search_string(Var *c, char *x);
double rulecmp_weekday(char *x);
double rulecmp_datetime(char *range, char *current);

#define rulecmp_date(a)   rulecmp_datetime((a), my_strdate(NULL))
#define rulecmp_time(a)   rulecmp_datetime((a), my_strtime(NULL))

/* tally functions */
double tally_order(bool_t force);
double tally_subtotal(bool_t force);
double tally_surcharge(void);
double tally_tax(void);
double tally_shipping(void);
double tally_credit(void);

/* validation functions */
void validate_fields(const char *action);
void revalidate_fields(const char *action);
int maybe_get_custom_rules(void);

const char *field_rules_required_field(const char *fieldname);
bool_t field_rules_save_field(const char *fieldname);

int maybe_get_currency_rules(void);
double convert_currency(double base, char *dst);

double my_roundup(double flt);

double get_rule_float(const char *line);
const char *get_rule_note(const char *line);

int Hazel_parse_prefs_from_text(Text *raw, Var *namespace, bool_t overwrite);
int fp_parse_prefs(FILE *fp, Var *namespace, bool_t overwrite);
int fp_write_prefs(FILE *fp, Var *namespace);
int fp_slurp_file(FILE *fp, Text *list, char comment);
int fp_to_text(FILE *fp, Text *list);
int Hazel_postprocess_prefs(Var *namespace);

Text *get_possibly_HZMLified_Rules(const char *fn, bool_t HZMLify);

void get_tweaked(Var *requested);

bool_t addnote(char *note);
int  collect_coupons(bool_t die);
int  confirm_coupon(const char *id, Var *coupon);
int  write_coupon(const char *id, Var *coupon);
void redeem_coupons(void);

char *Hazel_possibly_decode_value(const char *rawvalue);

#endif
