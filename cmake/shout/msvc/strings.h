/* The POSIX names of two functions that Visual Studio calls otherwise. */
#ifndef CRKWSHOUT_STRINGS_H
#define CRKWSHOUT_STRINGS_H

#include <os.h>
#include <string.h>

#define strcasecmp _stricmp
#define strncasecmp _strnicmp

#endif
