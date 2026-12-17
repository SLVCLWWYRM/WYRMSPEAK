/* WYRMWORDS.C - see WYRMWORDS.H.  SilverClaw Gaming - WYRMSPEAK (GPLv3) */
#include <ctype.h>
#include <string.h>
#include "wyrmwords.h"

static const struct { const char *word, *say; } LIST[] = {
    { "WYRM486M", "WYRM four-eighty-six M" },   /* Neil, Dec 13 2026: like the word 486, not "four hundred..." */
    /* more WYRM words go here as Neil names them - one line each */
};

static int is_word_char(int c) { return isalnum(c) || c == '_'; }

size_t wyrm_words(const char *t, char *out, size_t outsz)
{
    size_t o = 0;
    if (!outsz) return 0;
    while (*t && o + 1 < outsz) {
        int hit = -1; size_t wl = 0;
        if (o == 0 || !is_word_char((unsigned char)t[-1]))
            for (size_t i = 0; i < sizeof LIST / sizeof LIST[0]; i++) {
                wl = strlen(LIST[i].word);
                size_t k = 0;
                while (k < wl && t[k] && toupper((unsigned char)t[k]) == LIST[i].word[k]) k++;
                if (k == wl && !is_word_char((unsigned char)t[wl])) { hit = (int)i; break; }
            }
        if (hit >= 0) {
            for (const char *s = LIST[hit].say; *s && o + 1 < outsz; s++) out[o++] = *s;
            t += wl;
        } else out[o++] = *t++;
    }
    out[o] = 0;
    return o;
}
