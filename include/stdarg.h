#ifndef _EC_STDARG_H
#define _EC_STDARG_H

#ifndef _VA_LIST
#define _VA_LIST
typedef char *va_list;
typedef va_list __gnuc_va_list;
typedef va_list __builtin_va_list;
#endif

#define va_start(ap, last) ((ap) = (va_list)&(last) + sizeof(last))
#define va_arg(ap, type)   (*(type *)(((ap) += ((sizeof(type) + 7) & ~7)) - ((sizeof(type) + 7) & ~7)))
#define va_copy(dest, src) ((dest) = (src))
#define va_end(ap)         ((void)0)

#endif
