#ifndef LNR_SHELF_H
#define LNR_SHELF_H
#include "../ui_components.h"
#include "constants.h"
typedef struct { color_t base,panel,tab,edge,active,accent,focus; } shelf_palette_t;
extern const shelf_palette_t *shelf;
enum { GL_STAR, GL_FOLDER, GL_GAME, GL_DOC, GL_NOTE, GL_SOUND, GL_PAD, GL_RUMBLE, GL_MEMORY, GL_RAM, GL_DISK, GL_HANDHELD, GL_PHOTO, GL_ARCHIVE, GL_L, GL_R, GL_YES, GL_NO, GL_UNKNOWN, GL_CLOCK, GL_SAVE };
void shelf_configure(const settings_t *s);
void shelf_header(menu_t *m,int selected);
void shelf_tab_hint(menu_t *m,int id,int ms);
void shelf_library_guide(void);
void shelf_tile(int x,int y,int w,int h,bool focus,bool moving);
void shelf_footer(const char *title,const char *region,int current,int total);
void shelf_icon(int glyph,int x,int y,color_t color);
void shelf_shoulder(int x,int y,int w,int h,bool right);
void shelf_label(int x,int y,int w,int align,int style,const char *label);
void shelf_rate(int x,int y);
const char *shelf_region(char market);
#endif
