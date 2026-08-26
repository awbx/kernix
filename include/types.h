/* include/types.h -- kernel types, no host headers allowed. */

#ifndef TYPES_H
# define TYPES_H

typedef unsigned char       u8;
typedef signed char         i8;
typedef unsigned short      u16;
typedef signed short        i16;
typedef unsigned int        u32;
typedef signed int          i32;
typedef unsigned long long  u64;
typedef signed long long    i64;

/* i386: pointers and object sizes are 32 bits wide. */
typedef u32                 size_t;
typedef i32                 ssize_t;
typedef u32                 uintptr_t;

typedef _Bool               bool;

# define true  1
# define false 0

# define NULL ((void *)0)

#endif
