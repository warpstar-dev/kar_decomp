#ifndef _KAR_MSL_LOCALE_H_
#define _KAR_MSL_LOCALE_H_

/* MSL locale.h: the C library's lconv (the member names are the C standard's, the order is MSL's) */

struct lconv {
    /* 0x00 */ char* decimal_point;
    /* 0x04 */ char* thousands_sep;
    /* 0x08 */ char* grouping;
    /* 0x0C */ char* mon_decimal_point;
    /* 0x10 */ char* mon_thousands_sep;
    /* 0x14 */ char* mon_grouping;
    /* 0x18 */ char* positive_sign;
    /* 0x1C */ char* negative_sign;
    /* 0x20 */ char* currency_symbol;
    /* 0x24 */ char frac_digits;
    /* 0x25 */ char p_cs_precedes;
    /* 0x26 */ char n_cs_precedes;
    /* 0x27 */ char p_sep_by_space;
    /* 0x28 */ char n_sep_by_space;
    /* 0x29 */ char p_sign_posn;
    /* 0x2A */ char n_sign_posn;
    /* 0x2C */ char* int_curr_symbol;
    /* 0x30 */ char int_frac_digits;
    /* 0x31 */ char int_p_cs_precedes;
    /* 0x32 */ char int_n_cs_precedes;
    /* 0x33 */ char int_p_sep_by_space;
    /* 0x34 */ char int_n_sep_by_space;
    /* 0x35 */ char int_p_sign_posn;
    /* 0x36 */ char int_n_sign_posn;
};

extern struct lconv __lconv;

char* setlocale(int category, const char* locale);

#endif
