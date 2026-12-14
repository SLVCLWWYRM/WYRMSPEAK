/* DOSSHIM.C - small C library gaps for the WYRMSPEAK DOS build */
#include <string.h>
#include <stdio.h>
#include "config.h"

int strerror_r(int errnum, char *buf, size_t len)
{
    if (len == 0) return 0;
    snprintf(buf, len, "%s", strerror(errnum));
    return 0;
}
