/* N64ever IGR. No menu fonts, heap, floating point or RDP state in a game.
 * Work in logical pixels, scaling the two axes independently for 640x240. */
/* Keep one address per bilingual caption in the small resident panel.
 * No lookup table in game RAM. Labels are only resolved on redraw. */
static __attribute__((noinline)) const char *ig_local(const char *text) {
    if(hook_cfg.spare & 0x01000000u) while(*text++) {}
    return text;
}
#define IG(en,es) ig_local(en "\0" es)
enum { IG_BG, IG_ROW, IG_LINE, IG_BLUE, IG_SKY, IG_GOLD, IG_INK, IG_DIM, IG_MINT, IG_WARN };
typedef struct {
    const struct ov_screen *s;
    uint32_t x,y,w,h,sy,colors[10],shown,gap;
} ig_panel_t;
static void ig_box(const ig_panel_t *u,uint32_t x,uint32_t y,uint32_t w,uint32_t h,int color) {
    uint32_t sx=u->s->scale;
    ov_rect(u->s,u->x+x*sx,u->y+y*u->sy,w*sx,h*u->sy,u->colors[color]);
}
/* ASCII and the Spanish glyphs used by this panel. Clip before each glyph. */
static void ig_label(const ig_panel_t *u,uint32_t x,uint32_t y,uint32_t end,int color,const char *label) {
    for(const uint8_t *p=(const uint8_t *)label; *p && x+5<=end; x+=6) {
        uint32_t c=*p++;
        if(c==195 && *p) {
            const uint8_t codes[]={161,169,173,179,186,177};
            unsigned i=0;
            while(i<6 && codes[i]!=*p) ++i;
            ++p; c=127+i;
        } else if(c==194 && *p==191) { c=133; ++p; }
        else if(c<32 || c>126)c='?';
        ov_glyph(u->s,u->x+x*u->s->scale,u->y+y*u->sy,u->sy,c,u->colors[color]);
    }
}
static void ig_begin(ig_panel_t *u,const struct ov_screen *s) {
    static const uint8_t pal[][3]={
        {9,14,25},{18,31,51},{44,63,92},{23,66,142},{86,192,255},
        {255,222,72},{241,247,255},{159,178,201},{88,237,182},{255,130,94}
    };
    u->s=s;
    u->sy=s->height>=320u?2u:1u;
    u->x=s->vis/20u; u->y=s->height/18u;
    u->w=(s->vis-2*u->x)/s->scale;
    u->h=(s->height-2*u->y)/u->sy;
    for(unsigned i=0;i<10;i++) u->colors[i]=ov_rgb(s,pal[i][0],pal[i][1],pal[i][2]);
    u->shown=SLX_NONE;
    ig_box(u,0,0,u->w,u->h,IG_BG);
    ig_box(u,0,0,u->w,2,IG_SKY);
    ig_box(u,0,2,u->w,18,IG_ROW);
    ig_label(u,6,7,26,IG_GOLD,"IGR");
    char title[24];
    menu_rom_title(title);
    ig_label(u,30,7,u->w-131,IG_DIM,title);
}
static void ig_progress(const ig_panel_t *u,const char *msg) {
    ig_box(u,3,u->h-34,u->w-6,31,IG_ROW);
    ig_label(u,11,u->h-22,u->w-7,IG_GOLD,msg);
}
static void ig_button(const ig_panel_t *u,unsigned x,int color,const char *key,const char *label) {
    ig_box(u,x,u->h-16,11,11,color);
    ig_label(u,x+3,u->h-14,x+10,IG_BG,key);
    ig_label(u,x+15,u->h-14,u->w-3,IG_INK,label);
}
/* Stable, framed 4:3 image. Cache only the identity, not a second framebuffer. */
static void ig_preview(ig_panel_t *u,uint32_t cur,uint32_t st,uint32_t live,uint32_t *head) {
    unsigned x=u->w-89, y=23+(u->h-59-76)/2;
    uint32_t key=live?0:cur+1;
    if(key==u->shown)return;
    u->shown=key;
    /* Clear the entire space after the divider, including modal text. */
    ig_box(u,x-8,21,94,u->h-57,IG_BG);
    if(!live && u->h>=177 && hook_cfg.combo_save) {
        y-=17;
        ig_label(u,x,y+83,x+80,IG_DIM,IG("In game","En el juego"));
        /* { and } are the up and down glyphs on this font. */
        ig_label(u,x,y+94,x+80,IG_SKY,hook_cfg.combo_save&4?"L+R+C}":"L+R+{");
        ig_label(u,x,y+105,x+80,IG_SKY,hook_cfg.combo_save&4?"L+R+C{":"L+R+}");
        ig_label(u,x+38,y+94,x+80,IG_INK,IG("Save","Guardar"));
        ig_label(u,x+38,y+105,x+80,IG_INK,IG("Load","Cargar"));
    }
    ig_box(u,x-3,y-2,86,80,IG_ROW);
    ig_box(u,x-1,y-1,82,62,IG_LINE);
    uint32_t src=0;
    if(!live && (st&2u)) {
        uint32_t p=((st>>8)&255u)-1u;
        if(p<hook_cfg.slots_n) src=hook_cfg.slots[p];
        if(!src) {
            if(*head!=cur) *head=sd_read_head(cur)?cur:SLX_NONE;
            if(*head==cur) src=SLOT_SCRATCH_PI;
        }
    }
    if(!((live?thumb_ready:src) && thumb_draw(u->s,src,u->x+x*u->s->scale,u->y+y*u->sy,u->sy))) {
        ig_box(u,x,y,80,60,IG_BG);
        ig_label(u,x+9,y+26,x+80,IG_DIM,(st&255)||live?IG("No image","Sin imagen"):IG("Empty slot","Sin estado"));
    }
    char buf[24];
    ov_dec(ov_cat(buf,IG("Slot ","Ranura ")),cur+1);
    ig_label(u,x+3,y+65,x+80,IG_SKY,live?IG("Game now","Juego actual"):buf);
}
static uint32_t card_gap(uint32_t n,uint32_t except);
static uint32_t pair_offer(uint32_t n,uint32_t slot);
static void ig_action(ig_panel_t *u,unsigned page,unsigned grow,unsigned speed_at,
                      unsigned cur,unsigned count,unsigned top,unsigned rows,unsigned vrows,
                      unsigned confirm,uint32_t cst,uint32_t *head,const char *note) {
    unsigned w=u->w,h=u->h,split=w-98,body=h-59;
    unsigned pitch=body/(page?rows:vrows);
    if(pitch>23)pitch=23;
    unsigned inactive=count && cur>=count, later=cur>=count+2;
    u->gap=inactive && !later && !(hook_cfg.card_flags&2u) ? card_gap(count,SLX_NONE) : SLX_NONE;
    if(confirm==7u) {
        unsigned x=12,y=21+(h-101)/2;
        u->shown=SLX_NONE;
        ig_box(u,3,21,w-6,h-24,IG_BG);
        ig_box(u,5,y,w-10,58,IG_ROW);
        ig_box(u,5,y,2,58,IG_GOLD);
        ig_label(u,x,y+5,w-7,IG_GOLD,IG("Activate two slots","Activar dos slots"));
        ig_label(u,x,y+18,w-7,IG_INK,IG("Return to the console menu.","Vuelve al menú de la consola."));
        ig_label(u,x,y+31,w-7,IG_SKY,u->gap==count?
             IG("Open Saves and select Activate.","En Saves, elige Activar."):
             IG("Restart this game to enable them.","Entra de nuevo en este juego."));
        ig_label(u,x,y+44,w-7,IG_WARN,IG("8 MB each. Free space required.","8 MB por slot. Deja espacio libre."));
        ig_button(u,10,IG_MINT,"A",IG("Exit to menu","Salir al menú"));
        ig_button(u,w-72,IG_WARN,"B",IG("Back","Volver"));
        return;
    }
    ig_box(u,w-128,2,128,18,IG_ROW);
    ig_box(u,w-(page?60:111),3,50,16,IG_BLUE);
    ig_box(u,w-(page?60:111),18,50,2,IG_GOLD);
    ig_label(u,w-123,7,w-114,IG_SKY,"L");
    ig_label(u,w-107,7,w-61,page?IG_DIM:IG_INK,IG("States","Estados"));
    ig_label(u,w-59,7,w-10,page?IG_INK:IG_DIM,IG("Options","Opciones"));
    ig_label(u,w-9,7,w,IG_SKY,"R");
    /* Very narrow NTSC frames need the full width for the option labels. */
    if(page && w<280)split=w-3;
    ig_box(u,3,21,split-3,body+2,IG_BG);
    ig_box(u,split,23,1,body-2,IG_LINE);
    if(page && w<280)u->shown=SLX_NONE;
    else if(inactive && (!page || grow==1 || grow==2)) {
        u->shown=SLX_NONE;
        ig_box(u,split+1,21,w-split-3,body+2,IG_BG);
        ig_box(u,w-92,23+(body-60)/2,86,60,IG_ROW);
        /* Pair numbers in the thumbnail area. The numbers are never used
           as SD indices or passed to the save/load paths. */
        char pair[12];
        unsigned a=count+1u+(later?2u:0u);
        ov_dec(ov_cat(ov_dec(pair,a)," + "),a+1);
        ig_label(u,w-(a<10?64:a<100?70:76),23+body/2-20,w-6,IG_SKY,pair);
        ig_label(u,w-73,23+body/2-5,w-6,IG_DIM,IG("Inactive","Inactivo"));
        ig_label(u,w-84,23+body/2+11,w-6,IG_DIM,IG("8 MB each","8 MB / slot"));
    } else ig_preview(u,cur,cst,page && grow!=1 && grow!=2,head);
    const char *help=0;
    unsigned used=cst&255u;
    unsigned locked=borrowed_mode();
    if(!page && !count)ig_label(u,10,26,split,IG_DIM,IG("States disabled","Estados inactivos"));
    for(unsigned i=0;i<(page?rows:vrows);i++) {
        unsigned y=23+i*pitch;
        unsigned active=page?i==grow:top+i==cur;
        unsigned ink=active?IG_GOLD:IG_INK,star=0;
        char buf[32],value[16];
        const char *name=buf,*val=0;
        if(!page) {
            uint32_t st=0,d=0,t=0,k=i+top;
            if(k>=slot_rows(count)) break;
            if(k<count)card_info(k,&st,&d,&t);
            char *p=buf;
            if(k<9)*p++='0';
            p=ov_dec(p,k+1);
            *p++=' ';
            if(k>=count) {
                ov_cat(p,IG("Inactive slot","Slot Inactivo"));
                ink=IG_DIM;
            } else if(!(st&255u)) {
                ov_cat(p,IG("Available slot","Slot Disponible"));
                if(!active)ink=IG_SKY;
            } else {
                if(d) {
                    p=ov_num2(p,d); *p++='/'; p=ov_num2(p,d>>8); *p++='/'; p=ov_num2(p,d>>16);
                    *p++=' '; p=ov_num2(p,t>>16); *p++=':'; p=ov_num2(p,t>>8); *p=0;
                } else ov_cat(p,IG("No date","Sin fecha"));
                star=st&SLX_RESIDENT;
            }
        } else {
            if(i==speed_at && i+1<rows) {
                name=IG("Speed","Velocidad");
                val=speed_sel==4?IG("Step","Paso"):speed_names[speed_sel];
                if(active)help=speed_sel==4?IG("L advances one frame.","L avanza un fotograma."):
                    IG("Change game speed.","Cambia la velocidad.");
            } else if(i==speed_at+1) {
                name=IG("Sound","Sonido");
                val=slow_sound?IG("Gaps","Cortes"):IG("Pitch","Tono");
                if(active)help=slow_sound?IG("Normal pitch with pauses.","Tono normal con pausas."):
                    IG("Audio slows with the game.","El sonido cambia de velocidad.");
            } else if(i==0) {
                name=IG("Menu (EXIT)","Volver al menú (EXIT)");
                if(active)help=IG("Exit without saving.","Vuelve al menú sin guardar.");
            } else if(i==1) {
                name=IG("Save & exit","Guardar y salir");
                if(active)help=IG("Resume on next start.","Al iniciar volverás aquí.");
            } else if(i==2) {
                name=IG("Delete state","Borrar estado");
                if(!used) ink=active?IG_WARN:IG_DIM;
                if(active)help=used?IG("Delete this state only.","Borra solo este estado."):
                    IG("This slot is already empty.","Esta ranura ya está vacía.");
            } else if(i==3) {
                name=IG("Digital D-pad","Activar Cruceta Digital");
                val=*digital_switch()?"ON":"OFF";
                if(active)help=w<280?IG("D-pad as stick.","La cruceta mueve el stick."):IG("Map the stick to the D-pad.","Asigna el control analógico a la cruceta.");
            } else if(i+1==rows) {
                name=IG("Free camera","Cámara libre");
                if(active)help=hook_cfg.shot_sectors?IG("START takes a shot. B returns.","START hace una captura. B vuelve."):
                    IG("Explore the scene. B exits.","Explora la escena. B para salir.");
            } else {
                name=IG("Virtual Pak","Pak virtual");
                if(vpak_in) {ov_dec(ov_cat(value,"P"),vpak_ch+1);val=value;}
                else val="Off";
                if(active)help=IG("Pick a port or the physical Pak.","Elige puerto o usa el Pak físico.");
            }
            if(i==1 || i==2) {
                if(cur<count) {ov_dec(value,cur+1);val=value;}
                else {ink=IG_DIM;if(active)help=IG("Select an active slot.","Elige un slot activo en Estados.");}
            }
        }
        if(active || (i&1))ig_box(u,5,y,split-9,pitch-1,active?IG_BLUE:IG_ROW);
        y+=(pitch-8)/2;
        if(active){
            ig_box(u,5,23+i*pitch,split-9,1,IG_SKY);
            ig_label(u,8,y,14,IG_GOLD,">");
        }
        if(star)ig_label(u,split-12,y,split-5,IG_SKY,"*");
        unsigned vx=split-(star?13:8);
        if(val) {
            unsigned n=0;while(val[n])++n;vx-=6*n;
            ig_label(u,vx,y,split-5,ink==IG_DIM?ink:IG_SKY,val);
        }
        ig_label(u,16,y,vx-1,ink,name);
    }
    unsigned action=grow>=3 && grow+1<rows;
    if(!page) help=!count?IG("Enable states in Z.","Activa los estados en Z."):
        used?((cst&SLX_RESIDENT)&&locked?IG("Needs Slow motion to load.","Activa Cámara lenta para cargar."):
               IG("C-right loads in camera mode.","C derecha carga y abre la cámara.")):
        IG("Press Z to save the game here.","Pulsa Z para guardar aquí.");
    if(!page && inactive)
        help=later?IG("Activate the previous pair first.","Activa antes la pareja anterior."):
             u->gap==SLX_NONE || (hook_cfg.card_flags&1u)?IG("Check free space on the card.","Revisa el espacio de la microSD."):
             u->gap<count?IG("Use the available slots first.","Usa antes los slots disponibles."):
             IG("Exit to menu and restart game.","Sal al menú y vuelve al juego.");
    if(!page && used && (cst&8u) && card_gap(count,SLX_NONE)==count+1)
        help=IG("+2 on restart if space allows.","+2 al reiniciar si hay espacio.");
    if(!page && used && cur+1==count && (hook_cfg.card_flags&1u))
        help=IG("Could not add slots. Check SD.","Sin slots nuevos. Revisa la SD.");
    if(!page && !used && !inactive && pair_offer(count,cur))
        help=IG("+2 on restart. 8 MB each.","+2 al reiniciar. 8 MB por slot.");
    if(confirm==1)help=IG("Overwrite this state?","¿Sobrescribir este estado?");
    if(confirm==2)help=IG("Exit game without saving?","¿Salir del juego sin guardar?");
    if(confirm==3)help=used?IG("Overwrite and exit?","¿Sobrescribir y salir?"):
        pair_offer(count,cur)?IG("Save & exit? +2 if space.","¿Guardar y salir? +2 si caben."):IG("Save here and exit?","¿Guardar aquí y salir?");
    if(confirm==4)help=IG("Use the last empty slot?","¿Usar la última ranura libre?");
    if(confirm==5)help=IG("Permanently delete this state?","¿Borrar este estado para siempre?");
    if(confirm==6)help=IG("Enable slow motion in Z.","Activa Cámara lenta desde Z.");
    ig_box(u,4,h-35,w-8,17,IG_ROW);
    ig_box(u,4,h-35,2,17,confirm?IG_WARN:IG_SKY);
    ig_label(u,11,h-30,18,confirm?IG_WARN:IG_SKY,confirm?"!":"i");
    ig_label(u,23,h-30,w-7,confirm?IG_WARN:IG_INK,confirm?help:note?note:help);
    ig_box(u,4,h-18,w-8,16,IG_BG);
    if(confirm && confirm!=6)ig_button(u,10,IG_MINT,"A",confirm==2?IG("/ START  Exit","/ START  Salir"):IG("Confirm","Confirmar"));
    else if(!confirm) {
        if((page && ((grow!=1 && grow!=2) || (grow==1?cur<count:used))) || (!page && used))ig_button(u,10,IG_MINT,"A",!page?IG("Load","Cargar"):action?IG("Change","Cambiar"):IG("Select","Elegir"));
        if(!page && inactive && u->gap!=SLX_NONE)ig_button(u,10,IG_MINT,"A",u->gap<count?IG("Go to free slot","Ir al libre"):IG("Activate","Activar"));
        if(!page && cur<count)ig_button(u,10+w/3,IG_SKY,"Z",IG("Save","Guardar"));
        if(page && action)ig_label(u,10+w/3,h-14,w-83,IG_SKY,"<  >");
    }
    ig_button(u,w-72,IG_WARN,"B",confirm==2?IG("IGR menu","Menú IGR"):confirm && confirm!=6?IG("Cancel","Cancelar"):IG("Back","Volver"));
}
