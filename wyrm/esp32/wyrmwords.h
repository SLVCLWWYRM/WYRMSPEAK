/* WYRMWORDS.H - the WYRM word list: say our names the way Neil says them.
 * SilverClaw Gaming - WYRMSPEAK (GPLv3).  Same list on the PC (DOS) and on FLAMEMOTE.
 * Whole words only, any case.  Add a line to WYRMWORDS.C to teach it a new word. */
#ifndef WYRMWORDS_H
#define WYRMWORDS_H
#include <stddef.h>
/* Copy text into out (size outsz) with every listed word swapped for how it is said.
 * Always NUL-ends out; returns the length written (cuts off cleanly if out is too small). */
size_t wyrm_words(const char *text, char *out, size_t outsz);
#endif
