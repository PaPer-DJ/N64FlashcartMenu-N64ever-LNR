#ifndef LNR_INSPECT_PAKS_H
#define LNR_INSPECT_PAKS_H
/* Game support comes from the matched cartridge, independently of the
   accessories plugged into the console. Negative answers require a match. */
typedef struct {
    bool known,rumble,memory;
    rom_expansion_pak_t expansion;
} inspect_paks_t;

static void inspect_pak_mark(int x,int y,bool known,bool supported) {
    int icon=!known?GL_UNKNOWN:supported?GL_YES:GL_NO;
    color_t ink=!known?RGBA32(173,184,199,255):
        supported?RGBA32(106,244,154,255):RGBA32(255,104,105,255);
    shelf_icon(icon,x,y-8,ink);
}

static void inspect_pak_row(inspect_paks_t p,int x,int y,int w,unsigned players) {
    shelf_icon(GL_RUMBLE,x+1,y-8,RGBA32(255,206,62,255));
    int edge=inspect_line("Rumble Pak",x+22,y-12,112,24,STL_DEFAULT,ALIGN_LEFT,false);
    inspect_pak_mark(edge+5,y,p.known,p.rumble);
    shelf_icon(GL_MEMORY,x+170,y-8,RGBA32(98,204,255,255));
    edge=inspect_line("Controller Pak",x+191,y-12,136,24,STL_DEFAULT,ALIGN_LEFT,false);
    inspect_pak_mark(edge+5,y,p.known,p.memory);
    if (players>=1 && players<=4) {
        const char *label=players==1 ? UI("1 player","1 jugador") :
            players==2 ? UI("Up to 2 players","Hasta 2 jugadores") :
            players==3 ? UI("Up to 3 players","Hasta 3 jugadores") :
                         UI("Up to 4 players","Hasta 4 jugadores");
        shelf_icon(GL_PAD,x+360,y-8,RGBA32(255,215,58,255));
        inspect_line(label,x+382,y-12,w-382,24,STL_DEFAULT,ALIGN_LEFT,false);
    }
}

/* Follow the last visible line, or the logo if there is no synopsis.
   For long text the reserved row keeps the hint above the divider. */
static int inspect_ram_center(int row_top,int content_bottom) {
    int limit=row_top+INSPECT_RAM_H/2-1;
    return content_bottom+22<limit ? content_bottom+22 : limit;
}

static void inspect_ram_hint(inspect_paks_t p,int x,int row_top,int w,int content_bottom) {
    bool expanded=p.known && p.expansion!=EXPANSION_PAK_NONE && p.expansion!=EXPANSION_PAK_FAULTY;
    const char *label="4 MB OK";
    int style=STL_DEFAULT;
    if(!p.known) {
        label="Expansion Pak ?";
        style=STL_GRAY;
    } else switch(p.expansion) {
        case EXPANSION_PAK_REQUIRED:
            label=UI("8 MB required","8 MB obligatorios");
            style=STL_YELLOW;
            break;
        case EXPANSION_PAK_RECOMMENDED:
            label=UI("8 MB advised","8 MB recomendados");
            style=STL_GREEN;
            break;
        case EXPANSION_PAK_SUGGESTED:
            label=UI("8 MB optional","8 MB opcionales");
            style=STL_GREEN;
            break;
        case EXPANSION_PAK_FAULTY:
            label=UI("8 MB conflict","Conflicto con 8 MB");
            style=STL_RED;
            break;
        default: break;
    }
    /* Shape the label once in the idle decoder lane. Center the icon
       and the measured text together, including after a font change. */
    rdpq_paragraph_t *span=title_span(grid_work.draw.next.bytes,label,strlen(label),style);
    int y=inspect_ram_center(row_top,content_bottom);
    int width=22+(int)span->advance_x;
    int l=x+(width<w ? w/2-width/2 : 0);
    shelf_icon(GL_RAM,l,y-8,expanded?RGBA32(255,94,83,255):RGBA32(172,182,199,255));
    if(width<=w)
        rdpq_paragraph_render(span,l+22,y+5);
    else /* Oversized external font. */
        inspect_line(label,x+22,y-12,w-22,24,style,ALIGN_LEFT,false);
}

static void inspect_file_row(int x,int y,int w,const char *filename,int slot) {
    shelf_icon(GL_DOC,x+1,y-8,RGBA32(112,188,255,255));
    title_line(grid_work.draw.next.bytes,filename,x+22,y,w-22,STL_BLUE,slot,false);
}
#endif
