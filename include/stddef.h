#ifndef _EC_STDDEF_H
#define _EC_STDDEF_H

#ifndef _SIZE_T
#define _SIZE_T
#ifndef __SIZE_T__
#define __SIZE_T__
typedef unsigned long size_t;
#endif
#endif

#ifndef _PTRDIFF_T
#define _PTRDIFF_T
#ifndef __PTRDIFF_T__
#define __PTRDIFF_T__
typedef long ptrdiff_t;
#endif
#endif

#ifndef _WCHAR_T
#define _WCHAR_T
#ifndef __WCHAR_T__
#define __WCHAR_T__
typedef int wchar_t;
#endif
#endif

typedef typeof(nullptr) nullptr_t;

typedef struct {
    long long __max_align_ll;
    double __max_align_d;
} max_align_t;

#ifndef NULL
#define NULL ((void *)0)
#endif

#define offsetof(type, member) ((size_t)&(((type *)0)->member))

#endif
