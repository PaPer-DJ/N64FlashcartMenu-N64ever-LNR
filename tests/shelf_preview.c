/* Reference frames with the real header, tab, footer and file-list code.
 * The RDP, controller state, file system and time are simulated on the PC. */
#define main skip_text
#include "inspect_text_test.c"
#undef main
#undef ui_margin_x
#undef ui_margin_y
#undef ui_offset_x
#undef ui_offset_y
#undef RGBA32
#include "settings.h"
#define RGBA32(r,g,b,a) (((unsigned)(r)<<16)|((g)<<8)|(b))
enum { STL_DEFAULT,STL_GREEN,STL_BLUE,STL_YELLOW,STL_ORANGE,STL_RED,STL_GRAY,STL_KEY_INK=14 };
#include "capture.inc"
typedef struct {int width,height; void *buffer; int fmt;} surface_t;
enum { FMT_I4, FMT_RGBA16, FMT_CART, FMT_CI8 };
#define surface_get_format(p) ((p)->fmt)
#define rdpq_mode_tlut(...) ((void)0)
#define rdpq_tex_upload_tlut(...) ((void)0)
typedef struct {float scale_x,scale_y; bool filtering;} rdpq_blitparms_t;
static surface_t art[15],texture;
static unsigned ink;
static int brand_x,brand_y,pad_x;
static void pixel16(int x,int y,int c) {
    if(c&1) pix(x,y,RGBA32(((c>>11)&31)*255/31,((c>>6)&31)*255/31,((c>>1)&31)*255/31,255),255);
}
static void fill(int l,int t,int r,int b,unsigned col) {
    for(int y=t;y<b;y++)for(int x=l;x<r;x++)pix(x,y,col,255);
}
static void blit(const surface_t *src,int x,int y,const rdpq_blitparms_t *p) {
    if(src->fmt==FMT_RGBA16 && src->width!=80 && src->width!=120 && src->width!=128) {
        assert(src->width==100 && src->height==26);
        brand_x=x;brand_y=y;
    }
    float scale=p?p->scale_x:1;
    for(int j=0;j<(int)(src->height*scale);++j)for(int i=0;i<(int)(src->width*scale);++i){
        int k=(int)((j+.5f)/scale)*src->width+(int)((i+.5f)/scale);
        int c=src->fmt==FMT_CART?u16((uint8_t*)src->buffer+2*k):((uint16_t*)src->buffer)[k];
        pixel16(x+i,y+j,c);
    }
}
static void host_paragraph(const rdpq_paragraph_t *p,int x,int y) {
    for(int i=0;i<p->nchars;i++) {
        rdpq_paragraph_char_t c=p->chars[i];
        glyph_t *g=font.glyphs+c.glyph;
        const uint8_t *spr=data+u32(data+u32(data+88)+g->natlas*12);
        int l=x+c.x+p->x0,t=y+c.y+p->y0;
        raster(l+g->xoff,t+g->yoff,l+g->xoff2,t+g->yoff2,g->s,g->t,g->xoff2-g->xoff,g->yoff2-g->yoff,c.style_id,spr);
    }
}
static bool testing_status;
static bool testing_fit;
static int right_count,right_x[3];
static const void *right_icons[3];
static int number_x[4],number_style[4],ram_x,clock_x,fps_x,logo_x;
static int pak_x[4],pak_count;
static void print_label(const rdpq_textparms_t *par,int face,int x,int y,const char *label) {
    if(testing_status) {
        if(*label>='1' && *label<='4' && !label[1]) {
            number_x[*label-'1']=x;
            number_style[*label-'1']=par->style_id;
        }
        if(!strcmp(label,"4M")||!strcmp(label,"8M")) ram_x=x;
        if(strstr(label," FPS")) fps_x=x;
    }
    int n=strlen(label);
    /* Match rdpq_text_printn, including the final character slot. */
    rdpq_paragraph_t *layout=calloc(1,sizeof(*layout)+(n+1)*sizeof(rdpq_paragraph_char_t));
    assert(layout);
    layout->capacity=n+1;
    if(testing_fit && par && par->width>0 && n>12) {
        int bytes=n;
        rdpq_textparms_t wide={.style_id=par->style_id};
        rdpq_paragraph_t *natural=__rdpq_paragraph_build(&wide,face,label,&bytes,layout);
        assert(natural==layout);
        if(natural->advance_x>par->width) {
            fprintf(stderr,"Text too wide (%d px > %d): %s\n",(int)natural->advance_x,(int)par->width,label);
            abort();
        }
        layout->nchars=0;
    }
    rdpq_paragraph_t *p=__rdpq_paragraph_build(par,face,label,&n,layout);
    assert(p==layout && p->nchars<p->capacity);
    host_paragraph(p,x,y);
    free(layout);
}
#define rdpq_text_print print_label
#define rdpq_set_scissor(...) ((void)0)
#define ui_components_box_draw fill
#define rdpq_mode_push() ((void)0)
#define rdpq_mode_pop() ((void)0)
#define rdpq_set_mode_standard() ((void)0)
#define rdpq_mode_combiner(...) ((void)0)
#define rdpq_mode_alphacompare(...) ((void)0)
#define rdpq_mode_filter(...) ((void)0)
#define rdpq_set_prim_color(c) (ink=(c))
#define surface_make_linear(ptr,f,w,h) ((surface_t){w,h,ptr,f})
#define rdpq_tex_upload(t,s,p) (texture=*(s))
#define rdpq_tex_blit blit
static void icon_blit(int x,int y){
    uint32_t *v=texture.buffer;
    if(testing_status && x<VISIBLE_AREA_X0+24) pad_x=x;
    else if(testing_status && x<DISPLAY_CENTER_X) {
        assert(pak_count<4);
        pak_x[pak_count++]=x;
    } else if(testing_status) {
        assert(right_count<3);
        right_icons[right_count]=texture.buffer;
        right_x[right_count++]=x;
    }
    for(int j=0;j<16;j++)for(int i=0;i<16;i++)
        pix(x+i,y+j,ink,17*((v[2*j+i/8]>>(4*(7-i%8)))&15));
}
#define rdpq_texture_rectangle(t,x,y,...) icon_blit(x,y)
static int libs,players,ram_profile=8,states=-1;
static struct {char name[32];} lib[8]={{"Arcade"},{"Carreras"},{"Aventura"},{"Acción"},{"Deportes"},{"Nintendo"},{"Japón"},{"USA"}};
#define library_count() libs
#define library_get(i) (&lib[i])
#define library_title(p) ((p)->name)
#define bgm_playing() 1
static uint32_t ticks;
#define get_ticks_ms() ticks
#define display_get_fps() 30
#define get_memory_size() (ram_profile<<20)
#define JOYPAD_PORT_FOREACH(p) for(int p=0;p<4;p++)
#define joypad_is_connected(i) (states<0 ? (i)<players : ((states>>(2*(i)))&3)!=0)
typedef enum { JOYPAD_ACCESSORY_TYPE_NONE, JOYPAD_ACCESSORY_TYPE_RUMBLE_PAK, JOYPAD_ACCESSORY_TYPE_CONTROLLER_PAK } joypad_accessory_type_t;
#define joypad_get_accessory_type(i) (states<0 ? 1+(i)%2 : ((states>>(2*(i)))&3)-1)
typedef enum {ENTRY_TYPE_DIR,ENTRY_TYPE_DISK,ENTRY_TYPE_EMULATOR,ENTRY_TYPE_IMAGE,ENTRY_TYPE_MUSIC,ENTRY_TYPE_OTHER,ENTRY_TYPE_ROM,ENTRY_TYPE_ROM_CHEAT,ENTRY_TYPE_ROM_PATCH,ENTRY_TYPE_SAVE,ENTRY_TYPE_TEXT,ENTRY_TYPE_ARCHIVE,ENTRY_TYPE_ARCHIVED,ENTRY_TYPE_ROM_META,ENTRY_TYPE_LNRA} entry_type_t;
typedef struct {char *name;entry_type_t type;int size;} entry_t;
#include <time.h>
#define RTC_SOURCE_NONE 0
static int host_clock=1;
#define rtc_get_source() host_clock
typedef struct {time_t current_time;settings_t settings;struct {entry_t *list,*entry;int entries,selected;char *directory;int folder_slot;bool folder_missing;} browser;struct { bool go_down,go_up; } actions;struct {struct {struct {unsigned session;} settings;} rom_info;} load;} menu_t;
void hub_literal(char *out,int capacity,const char *src);
static void host_clock_run(const rdpq_paragraph_t *p,int x,int y) {
    assert(p->nchars==5 && p->chars[2].glyph==__rdpq_font_glyph(&font,':'));
    for(int i=0;i<5;i++) {
        glyph_t *g=font.glyphs+p->chars[i].glyph;
        int left=x+p->x0+p->chars[i].x+g->xoff;
        int right=x+p->x0+p->chars[i].x+g->xoff2;
        assert(left>=x+p->bbox.x0 && right<=x+p->bbox.x1);
        if(i==2) {
            clock_x=(left+right)/2;
            assert(left+right==2*(VISIBLE_AREA_X1-27));
        }
        assert(left>=VISIBLE_AREA_X1-74 && right<=VISIBLE_AREA_X1-2);
    }
    host_paragraph(p,x,y);
}
#define rdpq_paragraph_render host_clock_run
#include "market.h"
#include "shelf.inc"
#undef rdpq_paragraph_render
#define rdpq_paragraph_render host_paragraph
#include "ui_components/title_line.h"
static int sel_fav=6,jump_selection=6,fav_count=15;
static char jump_letter;
static uint32_t jump_tick;
#include "jump.inc"
static void check_marquee(void) {
    assert(!title_offset(999,20) && !title_offset(0,0) && !title_offset(99999,-1));
    assert(title_offset(1030,20)==1 && title_offset(1600,20)==20);
    assert(title_offset(3099,20)==20 && !title_offset(3100,20));
    char text[768]="";
    for(int i=0;i<13;i++) strcat(text,"Edición de prueba $88 ^99 [Rev 1] ¡España! ");
    memset(grid_work.draw.focus.bytes,0x55,sizeof(grid_work.draw.focus.bytes));
    ticks=UINT32_MAX-900;
    for(int i=0;i<220;i++) {
        title_line(grid_work.draw.next.bytes,text,92,424,420,STL_YELLOW,1,true);
        ticks+=950;
    }
    for(int i=0;i<COVER_WORK_BYTES;i++) assert(grid_work.draw.focus.bytes[i]==0x55);
    memset(rgb,0,sizeof(rgb));
}
static void progressive(const char *folder) {
    /* Approximate the VI half-row phase using an average of each pair.
       This is a readability preview, never a capture from a console. */
    char path[512];
    snprintf(path,sizeof path,"%s/Modern-240p.ppm",folder);
    FILE *f=fopen(path,"wb"); assert(f);
    fprintf(f,"P6\n640 480\n255\n");
    for(int y=0;y<480;y+=2) {
        uint8_t line[640][3];
        for(int x=0;x<640;x++) for(int c=0;c<3;c++)
            line[x][c]=(rgb[y][x][c]+rgb[y+1][x][c]+1)/2;
        for(int i=0;i<2;i++) fwrite(line,1,sizeof(line),f);
    }
    fclose(f);
}
#undef LINE
static void ui_components_actions_bar_buttons_draw(const char *a,const char *b,const char *s,const char *c,const char *z) {
    key_bar_t bar={0};
    const char *labels[]={a,b,s,c,z};
    key_bar_layout(&bar,labels,1);
    int y=VISIBLE_AREA_Y1-28;
    for(int k=0;k<bar.count;k++){
        key_hint_t *h=bar.hints+k;
        for(int j=0;j<24;++j)for(int i=0;i<24;i++) {
            int alpha=key_disc[j*12+i/2]>>(i%2?0:4);
            pix(h->x+i,y+j,key_color(*h->label),(alpha&15)*17);
        }
        char label[2]={*h->label,0};
        print_label(&(rdpq_textparms_t){.style_id=(*label=='Z'||*label=='C'||*label=='R')?STL_KEY_INK:0},1,h->x+h->key_dx,y+h->key_dy,label);
        const char *txt=h->label+3;
        if(*label=='B' && strstr(txt," *")){
            char t[48];snprintf(t,sizeof(t),"%.*s",(int)strlen(txt)-2,txt);
            print_label(NULL,1,h->x+28-h->left,y+bar.baseline,t);
            shelf_icon(GL_STAR,h->x+28+h->width-14,y+4,RGBA32(255,215,58,255));
        }else print_label(NULL,1,h->x+28-h->left,y+bar.baseline,txt);
    }
}
#define POPUP_MAX_VIS 11
#define strip_fs_prefix(a) a
#define path_get(a) a
static int popup_hscroll,popup_hscroll_sel,popup_scroll,link_pick_active,link_pick_src_is_disc;
static char link_pick_name[64];
static struct {char title[21],code[5];surface_t image;int index;}preview;
static bool file_star(menu_t *m,int i){return m->browser.list[i].type==ENTRY_TYPE_ROM && i==m->browser.selected;}
static int entry_is_favoritable(int t){return t==ENTRY_TYPE_ROM;}
#include "file_frame.inc"
static void check(const char *folder,int t,int f) {
    for(int y=0;y<480;y++) for(int x=0;x<640;x++)
        if(x<VISIBLE_AREA_X0||x>=VISIBLE_AREA_X1||y<VISIBLE_AREA_Y0||y>=VISIBLE_AREA_Y1)
            assert(!(rgb[y][x][0]|rgb[y][x][1]|rgb[y][x][2]));
    if(folder) {
        char file[512];
        static const char *names[]={"Favoritos","Archivos","4P","AZ","Solo","1y3","Rumble","Mixto","Paks","NES","Portada","Mix2","SinMedios","Buscar","UnaBiblioteca","Fijada","ArchivosFijada","Ocultos","Filtrados","Perdida","Wheel","Wheel-Archivos","Guia","Guia-en","Mover","Historial"};
        snprintf(file,sizeof(file),"%s/%s-%s%s.ppm",folder,((const char*[]){"Modern","Classic","Premium","Retrowave"})[t],names[f],ram_profile==4?"-4M":"");
        FILE *out=fopen(file,"wb"); assert(out);
        fprintf(out,"P6\n640 480\n255\n");fwrite(rgb,1,sizeof(rgb),out);fclose(out);
    }
    memset(rgb,0,sizeof(rgb));
}
#include "preview_150.inc"
static void check_status(void) {
    menu_t m={.current_time=1767225600+67500,.settings={.margin_x=32,.margin_y=24}};
    testing_status=true;
    for(int mb=4;mb<=8;mb+=4) for(int bits=0;bits<16;bits++) {
        m.settings.show_hardware=bits&1;
        m.settings.show_audio=bits&2;
        m.settings.show_fps=bits&4;
        m.settings.show_clock=bits&8;
        for(states=0;states<256;states++) {
            for(int i=0;i<4;i++) number_x[i]=-1;
            ram_x=clock_x=fps_x=brand_x=brand_y=pad_x=-1;
            m.settings.offset_x=(states%3-1)*32;
            m.settings.offset_y=(states%3-1)*24;
            ram_profile=mb;
            pak_count=0; right_count=0;
            host_clock=states%7!=0;
            ticks+=510;
            shelf_configure(&m.settings);
            status(&m);
            int l=VISIBLE_AREA_X0,r=VISIBLE_AREA_X1;
            logo_x=DISPLAY_CENTER_X-50;
            assert(brand_x==logo_x && brand_y==VISIBLE_AREA_Y0);
            assert(pad_x==(bits&1?l+4:-1));
            int seen=0;
            for(int i=0;i<4;i++) {
                int state=(states>>(2*i))&3;
                int x=l+31+31*i+19*seen;
                assert(number_x[i]==(bits&1?x:-1));
                if(!(bits&1)) continue;
                assert(number_style[i]==(state?STL_DEFAULT:STL_GRAY));
                if(state>=2) {
                    assert(seen<pak_count && pak_x[seen]==x+22);
                    seen++;
                }
                assert(x+(state>=2?41:22)+2<logo_x);
            }
            assert(seen==pak_count);
            bool fps=bits&4,clock=!fps && (bits&8) && host_clock;
            assert(fps_x==(fps?r-82:-1) && clock_x==(clock?r-27:-1));
            int end=r-(fps?80:clock?65:0);
            bool audio=!!(bits&2);
            if(audio) {
                assert(right_x[0]==end-18 && right_icons[0]==glyph[GL_SOUND]);
                assert(right_x[1]==end-48 && right_icons[1]==glyph[GL_NOTE]);
                end-=60;
            }
            if(bits&1) {
                assert(right_x[audio?2:0]==end-47 && right_icons[audio?2:0]==glyph[GL_RAM]);
            }
            assert(right_count==(audio?2:0)+!!(bits&1));
            assert(ram_x==(bits&1?end-29:-1));
            assert(logo_x+100<end-47);
        }
    }
    host_clock=1;states=-1;testing_status=false;
    int last_pixel=0;
    for(int i=0;i<1440;i++) {
        clock_x=-1;
        int r=VISIBLE_AREA_X1,top=VISIBLE_AREA_Y0;
        for(int y=top;y<top+28;y++) memset(&rgb[y][r-56],0,56*3);
        draw_clock(r-27,top+13,clock_label(1767225600+60*i));
        assert(clock_x==r-27);
        for(int y=top;y<top+28;y++) for(int x=r-12;x<r;x++)
            if(rgb[y][x][0]>96 && x>last_pixel) last_pixel=x;
    }
    int inset=VISIBLE_AREA_X1-1-last_pixel;
    assert(inset>=3 && inset<12);
    printf("1440 clock readings: colon on the tab/R gap. Minimum bright-pixel inset: %d px.\n",inset);
    memset(rgb,0,sizeof(rgb));
    puts("8192 header states: 4/8 MiB, empty/bare/Rumble/Pak, compact numbers and accessory positions, centered logo, audio/RAM, exclusive clock/FPS, invalid RTC and CRT offsets OK.");
}
static void capture(char **argv){
    check_status();
    check_marquee();
    char literal[32];
    hub_literal(literal,sizeof(literal),"日本^$Á");assert(!strcmp(literal,"日本__Á"));
    hub_literal(literal,5,"日本");assert(!strcmp(literal,"日"));
    hub_literal(literal,5,"\xe2");assert(!strcmp(literal,"?"));
    static uint8_t source[15][65536];
    for(int i=0;i<15;i++){
        FILE *f=fopen(argv[i+3],"rb"); assert(f);
        uint8_t *p=source[i]; size_t n=fread(p,1,65536,f); fclose(f);
        assert(n>=8+u16(p)*u16(p+2)*2 && p[5]==130);
        art[i]=(surface_t){u16(p),u16(p+2),p+8,FMT_CART};
    }
    entry_t entries[24]={{"Game Boy",0},{"Game Boy Color",0},{"NES",0},{"Saves",0},{"SNES",0},
        {"Banjo-Kazooie (USA).z64",ENTRY_TYPE_ROM,16<<20},{"Diddy Kong Racing (USA).z64",ENTRY_TYPE_ROM,12<<20},
        {"F-Zero X (USA).z64",ENTRY_TYPE_ROM,16<<20},{"GoldenEye 007 (USA).z64",ENTRY_TYPE_ROM,12<<20},
        {"Link's Awakening DX.gbc",ENTRY_TYPE_EMULATOR,1<<20},{"Metroid.nes",ENTRY_TYPE_EMULATOR,128<<10}};
    menu_t m={.current_time=1767225600+67500,.settings={.show_clock=true,.margin_x=16,.margin_y=12,.show_hardware=true,.show_audio=true,.soundfx_enabled=true,.show_file_size=true},
        .browser={entries,entries+8,24,8,"/Juegos/"}};
    assert(!clock_label(0) && !clock_label(-1));
    assert(!strcmp(clock_label(1767225600),"00:00") && !strcmp(clock_label(1767311999),"23:59"));
    host_clock=0;assert(!clock_label(1767225610));host_clock=1;
    strcpy(preview.title,"GOLDENEYE 007"); strcpy(preview.code,"NGEE");preview.image=art[6];preview.index=8;
    /* Two bits per port. Keep the rest of the Modern frame identical. */
    const int ports[]={1,17,2,54,238};
    for(int t=0;t<4;t++) for(int scene=0;scene<(t?6:12);scene++) {
        int pass=scene<6?scene:0;
        states=scene<6||scene==11?-1:ports[scene-6];
        ram_profile=(pass==4||scene==7||scene==8)?4:8;
        m.current_time=1767225600+60*(scene==7?671:scene==8?1208:1125);
        players=pass==0?2:pass==4?1:4; libs=pass==0||pass>=4?0:8;
        ticks+=1500;
        ui_spanish=pass!=3;
        m.settings.soundfx_enabled=pass!=4;
        m.settings.show_fps=pass!=0;
        m.settings.show_clock=pass==0;
        bool crt=pass==1||scene>=6;
        m.settings.margin_x=crt?32:pass==2?8:16;
        m.settings.margin_y=crt?24:pass==2?6:12;
        m.settings.theme=t;
        shelf_configure(&m.settings);
        shelf_header(&m,libs?pass:0);
        if(!pass) {
            int x=VISIBLE_AREA_X0+30,top=VISIBLE_AREA_Y0;
            /* The cyan border and the active underline start in the same column. */
            assert(rgb[top+2][x][2]==255 && rgb[top+2][x-1][2]<255);
            assert(rgb[SHELF_TOP-4][x][0]==255 && rgb[SHELF_TOP-4][x-1][0]<255);
            for(int y=top+26;y<top+28;y++) for(int u=DISPLAY_CENTER_X-50;u<DISPLAY_CENTER_X+50;u++)
                assert(rgb[y][u][0]==(shelf->base>>16));
        }
        for(int k=0;k<15;k++) {
            int i=(k+7)%15;
            int x=VISIBLE_AREA_X0+8+i%5*((VISIBLE_AREA_WIDTH-16-5*104)/4+104);
            int y=(SHELF_TOP+SHELF_BOTTOM)/2+(i/5-1)*((SHELF_BOTTOM-SHELF_TOP+5)/3)-37;
            int grow=i==6?32:0;
            int w=104+grow*2,h=74+grow*2;
            if(grow) {cover_rect_t rect=cover_rect(art[i].width,art[i].height,w,h);w=rect.w;h=rect.h;}
            x-=(w-104)/2;y-=(h-74)/2;
            shelf_tile(x,y,w,h,i==6,scene==11 && i==6);
            cover_fit_t fit=cover_fit(art[i].width,art[i].height,w,h);
            blit(art+i,x+fit.x,y+fit.y,&(rdpq_blitparms_t){fit.scale,fit.scale});
            draw_badges(x+w,y,libs&&(i==1||i==6||i==10||i==13),i==1||i==4||i==6||i==12);
        }
        shelf_footer(NULL,"USA",7,15);
        title_line(grid_work.draw.next.bytes,"GoldenEye 007",VISIBLE_AREA_X0+85,SHELF_BOTTOM+14,
                   VISIBLE_AREA_WIDTH-188,STL_YELLOW,sel_fav,true);
        if(scene==11) {
            ui_components_actions_bar_buttons_draw("A: Colocar","B: Cancelar","S: Colocar",NULL,"R: Quitar (mant.)");
            check(argv[2],t,24);continue;
        }
        if(pass==5) {
            jump_letter='G';jump_tick=ticks;
            draw_letter_jump();
            ui_components_actions_bar_buttons_draw("A: Ver",NULL,"S: Jugar","C: ▲▼ Pág. ◀▶ A/Z","Z: Menú");
            check(argv[2],t,3);
            ticks+=1000;
            draw_letter_jump();
            assert(!jump_letter);
            continue;
        }
        if(libs) ui_components_actions_bar_buttons_draw("A: Ver","B: Quitar *","S: Jugar","C: ▲▼ Pág. ◀▶ A/Z","Z: Menú");
        else
        ui_components_actions_bar_buttons_draw("A: Ver","B: Mover","S: Jugar","C: ▲▼ Pág. ◀▶ A/Z","Z: Menú");
        if(scene>=6) {
            check(argv[2],t,scene-2);
            continue;
        }
        if(!pass && !t) {
            progressive(argv[2]);
            uint8_t *copy=malloc(sizeof(rgb)); assert(copy); memcpy(copy,rgb,sizeof(rgb));
            libs=1; shelf_header(&m,0);
            memcpy(rgb[SHELF_TOP],copy+sizeof(rgb[0])*SHELF_TOP,sizeof(rgb[0])*(480-SHELF_TOP));
            check(argv[2],t,14);
            libs=0; m.settings.folders.history=true;
            shelf_header(&m,HISTORY_TAB_ID);
            memcpy(rgb[SHELF_TOP],copy+sizeof(rgb[0])*SHELF_TOP,sizeof(rgb[0])*(SHELF_BOTTOM-SHELF_TOP));
            shelf_footer(NULL,"USA",7,15);
            title_line(grid_work.draw.next.bytes,"GoldenEye 007",VISIBLE_AREA_X0+85,SHELF_BOTTOM+14,
                   VISIBLE_AREA_WIDTH-188,STL_YELLOW,sel_fav,true);
            ui_components_actions_bar_buttons_draw("A: Ver","B: Añadir *","S: Jugar","C: ▲▼ Pág. ◀▶ A/Z","Z: Menú");
            check(argv[2],t,25);
            m.settings.folders.history=false;
            libs=0; memcpy(rgb,copy,sizeof(rgb)); free(copy);
        }
        if(pass==1) check(argv[2],t,2);
        else check(libs?NULL:argv[2],t,0);
        draw_file_popup(&m);
        check(libs?NULL:argv[2],t,1);
    }
}
int main(int argc,char **argv) {
    assert(argc==18); read_font(argv[1]);capture(argv);more_views(argv[2]);
    puts("Host frames with real font, file-list and dashboard routines, both locales, 1/2/4 pads, 4/8 MiB, 0/8 libraries, 4 themes. Margins and logo gap OK.");
}
