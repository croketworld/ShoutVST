/* Stands in for libshout's os.h with the types that Visual Studio lacks. */
#ifndef CRKWSHOUT_SHOUT_OS_H
#define CRKWSHOUT_SHOUT_OS_H

#include <stdint.h>

#ifndef _SSIZE_T_DEFINED
#define _SSIZE_T_DEFINED
typedef intptr_t ssize_t;
#endif

#endif
