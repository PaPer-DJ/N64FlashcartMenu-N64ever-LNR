#ifndef LNR_UI_LANGUAGE_H
#define LNR_UI_LANGUAGE_H
#include <stdbool.h>

/* Both strings are immutable, with program lifetime. No per-frame table
   walks, allocation, SD access or changes to file / configuration keys. */
extern bool ui_spanish;
#define UI(en, es) (ui_spanish ? (es) : (en))
#endif
