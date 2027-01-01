#ifndef _MSL_STDDEF_H_
#define _MSL_STDDEF_H_

/* MSL C <stddef.h>: size_t and wchar_t. The guards let ansi_files.h-era units keep their order of inclusion. */

#ifndef _KAR_SIZE_T
#define _KAR_SIZE_T
typedef unsigned long size_t;
#endif
#if !defined(_KAR_WCHAR_T) && !defined(__cplusplus) /* a C++ keyword */
#define _KAR_WCHAR_T
typedef unsigned short wchar_t;
#endif

#endif
