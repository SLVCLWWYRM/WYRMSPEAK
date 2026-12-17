/* CONFIG.H - WYRMSPEAK ESP32 build settings (ESP-IDF, chip 2 of FLAMEMOTE) */
#define HAVE_MKSTEMP 0
#define HAVE_NBTOOL_CONFIG_H 0
#define HAVE_DECL_OPTRESET 0
#define HAVE_SYS_ENDIAN_H 0
#define HAVE_ISWBLANK 1

#define USE_ASYNC 0          /* one speech task; no pthreads inside the engine */
#define USE_KLATT 1
#define USE_LIBPCAUDIO 0     /* we hand samples to I2S ourselves */
#define USE_LIBSONIC 0
#define USE_MBROLA 0
#define USE_SPEECHPLAYER 0

#define PLATFORM_ESP32 1
#define PACKAGE_VERSION "1.53.0-wyrm"

/* ESP-IDF's picolibc already provides the GNU (char*) strerror_r, so use the
   system one. This also keeps the DOS config's own "int strerror_r(...)"
   declaration from ever applying on ESP32 (that mismatch is the build error). */
#define HAVE_STRERROR_R   1
#define STRERROR_R_CHAR_P 1

/* default data folder if the caller passes none (we mount the FAT image here) */
#define PATH_ESPEAK_DATA "/wspk"
