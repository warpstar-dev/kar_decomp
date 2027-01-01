#ifndef MSL_ANSI_FP_H
#define MSL_ANSI_FP_H

/*
 * MSL ansi_fp.c decimal (the decimal form of a double used by printf/strtod): sig.text holds
 * sig.length digits.
 */

typedef struct decimal {
    char sign;
    char unk1;
    short exp;
    struct decimal_sig {
        unsigned char length;
        unsigned char text[36];
        unsigned char unk41;
    } sig;
} decimal;

/* the printf number format (style, digits) of ansi_fp.c. */
typedef struct decform {
    char style;
    char unk1;
    short digits;
} decform;

/* the ansi_fp.c entry points (MSL ansi_fp.h, refs/smstrikers-decomp); definitions in src/lib/ansi_fp.c */
void __num2dec(const decform* form, double x, decimal* d);
double __dec2num(const decimal* d);


#endif
