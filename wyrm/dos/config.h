/* CONFIG.H - WYRMSPEAK DOS build settings (Open Watcom, DOS/4GW) */
#define HAVE_MKSTEMP 0
#define HAVE_NBTOOL_CONFIG_H 0
#define HAVE_DECL_OPTRESET 0
#define HAVE_SYS_ENDIAN_H 0
#define HAVE_ISWBLANK 1

#define USE_ASYNC 0
#define USE_KLATT 1
#define USE_LIBPCAUDIO 0
#define USE_LIBSONIC 0
#define USE_MBROLA 0
#define USE_SPEECHPLAYER 0

#define PLATFORM_DOS 1
#define PACKAGE_VERSION "1.53.0-wyrm"

/* Open Watcom gaps */
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
/* Watcom has no __has_include; skip the valgrind probe in speech.h */
#define MAKE_MEM_UNDEFINED(addr, len) ((void) ((void) addr, len))

/* Watcom's C library has strerror but not strerror_r; DOSSHIM.C fills it in */
#include <stddef.h>
int strerror_r(int errnum, char *buf, size_t len);

/* default data folder if the hero's program passes none */
#define PATH_ESPEAK_DATA "DATA"
