/* N64ever IGR. No menu fonts, heap, floating point or RDP state in a game.
 * Work in logical pixels, scaling the two axes independently for 640x240. */
#define IG(en,es) ((hook_cfg.spare & 0x01000000u) ? (es) : (en))
enum { IG_BG, IG_ROW, IG_LINE, IG_BLUE, IG_SKY, IG_GOLD, IG_INK, IG_DIM, IG_MINT, IG_WARN };
typedef struct {
    const struct ov_screen *s;
    uint32_t x,y,w,h,sy,colors[10],shown;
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
    ig_box(u,x-3,21,86,u->h-57,IG_BG);
    if(!live && u->h>=177 && hook_cfg.combo_save) {
        y-=17;
        ig_label(u,x,y+83,x+80,IG_DIM,IG("In game","En el juego"));
        /* { and } are the up and down glyphs on this font. */
        ig_label(u,x,y+94,x+80,IG_SKY,hook_cfg.combo_save&8?"L+R+C{":"L+R+{");
        ig_label(u,x,y+105,x+80,IG_SKY,hook_cfg.combo_save&8?"L+R+C}":"L+R+}");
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
static uint32_t card_empties(uint32_t n,uint32_t except);
static void ig_action(ig_panel_t *u,unsigned page,unsigned grow,unsigned gdel,
                      unsigned cur,unsigned count,unsigned top,unsigned rows,unsigned vrows,
                      unsigned confirm,uint32_t cst,uint32_t *head,const char *note) {
    unsigned w=u->w,h=u->h,split=w-98,body=h-59;
    unsigned pitch=body/(page?rows:vrows);
    if(pitch>23)pitch=23;
    ig_box(u,w-128,2,128,18,IG_ROW);
    ig_box(u,w-(page?60:111),3,50,16,IG_BLUE);
    ig_box(u,w-(page?60:111),18,50,2,IG_GOLD);
    ig_label(u,w-123,7,w-114,IG_SKY,"L");
    ig_label(u,w-107,7,w-61,page?IG_DIM:IG_INK,IG("States","Estados"));
    ig_label(u,w-51,7,w-12,page?IG_INK:IG_DIM,IG("Game","Juego"));
    ig_label(u,w-9,7,w,IG_SKY,"R");
    ig_box(u,3,21,split-4,body+2,IG_BG);
    ig_box(u,split,23,1,body-2,IG_LINE);
    ig_preview(u,cur,cst,page && grow!=3 && grow!=gdel,head);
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
            if(k>=count) break;
            card_info(k,&st,&d,&t);
            char *p=buf;
            if(k<9)*p++='0';
            p=ov_dec(p,k+1);
            *p++=' ';
            if(!(st&255u)) {
                ov_cat(p,IG("Empty","Libre"));
                if(!active)ink=IG_DIM;
            } else {
                if(d) {
                    p=ov_num2(p,d); *p++='/'; p=ov_num2(p,d>>8); *p++='/'; p=ov_num2(p,d>>16);
                    *p++=' '; p=ov_num2(p,t>>16); *p++=':'; p=ov_num2(p,t>>8); *p=0;
                } else ov_cat(p,IG("No date","Sin fecha"));
                star=st&SLX_RESIDENT;
            }
        } else {
            if(i==0) {
                name=IG("Speed","Velocidad");
                val=speed_sel==4?IG("Step","Paso"):speed_names[speed_sel];
                if(active)help=speed_sel==4?IG("Press L to advance one frame.","Pulsa L para avanzar un cuadro."):
                    IG("Change the speed of the game.","Cambia la velocidad del juego.");
            } else if(i==1) {
                name=IG("Sound","Sonido");
                val=slow_sound?IG("Gaps","Cortes"):IG("Pitch","Tono");
                if(active)help=slow_sound?IG("Normal pitch with pauses.","Tono normal con pausas."):
                    IG("Audio slows with the game.","El sonido cambia de velocidad.");
            } else if(i==2) {
                name=IG("Exit to menu","Volver al menú");
                if(active)help=IG("Exit without saving a state.","Vuelve al menú sin guardar.");
            } else if(i==3) {
                name=IG("Save & exit","Guardar y salir");
                if(active)help=IG("Resume here on next launch.","Al iniciar volverás a este punto.");
            } else if(i==gdel) {
                name=IG("Delete state","Borrar estado");
                if(!used) ink=active?IG_WARN:IG_DIM;
                if(active)help=used?IG("Delete only this saved state.","Elimina solo el estado elegido."):
                    IG("This slot is already empty.","Esta ranura ya está vacía.");
            } else if(i==gdel+1) {
                name=IG("Free camera","Cámara libre");
                if(active)help=hook_cfg.shot_sectors?IG("START takes a shot. B returns.","START hace una captura. B vuelve."):
                    IG("Explore the scene. B exits.","Explora la escena. B para salir.");
            } else {
                name=IG("Virtual Pak","Pak virtual");
                if(vpak_in) {ov_dec(ov_cat(value,"P"),vpak_ch+1);val=value;}
                else val="Off";
                if(active)help=IG("Pick a port or the physical Pak.","Elige puerto o usa el Pak físico.");
            }
            if(i<2 && locked) { ink=IG_DIM; val="Off"; }
            if(i==3 || i==gdel) {ov_dec(value,cur+1);val=value;}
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
    unsigned action=(grow<2 || (grow>=4 && grow<gdel));
    if(!page) help=!count?IG("Enable states from the Z menu.","Activa los estados en el menú Z."):
        used?((cst&SLX_RESIDENT)&&locked?IG("Needs Slow motion to load.","Activa Cámara lenta para cargar."):
               IG("C-right loads in camera mode.","C derecha carga y abre la cámara.")):
        IG("Press Z to save the game here.","Pulsa Z para guardar aquí.");
    if(!page && used && cur+1==count && !card_empties(count,cur))
        help=hook_cfg.card_flags&1?IG("Card full. No free slots.","Tarjeta llena. Sin ranuras."):
            IG("Relaunch to add free slots.","Reinicia para añadir ranuras.");
    if(confirm==1)help=IG("Overwrite this state?","¿Sobrescribir este estado?");
    if(confirm==2)help=IG("Exit without saving?","¿Salir sin guardar?");
    if(confirm==3)help=used?IG("Overwrite and exit?","¿Sobrescribir y salir?"):IG("Save here and exit?","¿Guardar aquí y salir?");
    if(confirm==4)help=IG("Use the last empty slot?","¿Usar la última ranura libre?");
    if(confirm==5)help=IG("Permanently delete this state?","¿Borrar este estado para siempre?");
    if(confirm==6)help=IG("Enable Slow motion in the Z menu.","Activa Cámara lenta desde Z.");
    ig_box(u,4,h-35,w-8,17,IG_ROW);
    ig_box(u,4,h-35,2,17,confirm?IG_WARN:IG_SKY);
    ig_label(u,11,h-30,18,confirm?IG_WARN:IG_SKY,confirm?"!":"i");
    ig_label(u,23,h-30,w-7,confirm?IG_WARN:IG_INK,confirm?help:note?note:help);
    ig_box(u,4,h-18,w-8,16,IG_BG);
    if(confirm && confirm!=6)ig_button(u,10,IG_MINT,"A",IG("Confirm","Confirmar"));
    else if(!confirm) {
        if((page && ((grow!=3 && grow!=gdel) || (grow==3?count:used))) || (!page && used))ig_button(u,10,IG_MINT,"A",!page?IG("Load","Cargar"):action?IG("Change","Cambiar"):IG("Select","Elegir"));
        if(!page && count)ig_button(u,10+w/3,IG_SKY,"Z",IG("Save","Guardar"));
        if(page && action)ig_label(u,10+w/3,h-14,w-83,IG_SKY,"<  >");
    }
    ig_button(u,w-72,IG_WARN,"B",confirm && confirm!=6?IG("Cancel","Cancelar"):IG("Back","Volver"));
}
