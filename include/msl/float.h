#ifndef _MSL_FLOAT_H_
#define _MSL_FLOAT_H_

/* MSL float.h: the limits are read through int arrays (float.c's .sdata words). */

#ifdef __cplusplus
extern "C" {
#endif
extern int __double_max[];
extern int __float_min[];
extern int __float_max[];
extern int __float_epsilon[];
extern int __float_nan[];
extern int __float_huge[];
extern int __double_huge[];
#ifdef __cplusplus
}
#endif

#define FLT_MIN (*(float*) __float_min)
#define FLT_MAX (*(float*) __float_max)
#define FLT_EPSILON (*(float*) __float_epsilon)
#define DBL_MAX (*(double*) __double_max)

/* math.h names in MSL; here because C game units including math.h declare the two float words as f32 arrays */
#define NAN (*(float*) __float_nan)
#define INFINITY (*(float*) __float_huge)
#define HUGE_VALF (*(float*) __float_huge)
#define HUGE_VAL (*(double*) __double_huge)

#endif
