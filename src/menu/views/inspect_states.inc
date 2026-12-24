/* State browser for the active card. The SD side is read-only. Work after
   drawing, in short steps, only for the settled ROM and only with 8 MiB. */
#include <libcart/cart.h>
#include "../session.h"
#include "../sharpness.h"
#include "../resume.h"
#include "../state_id.h"
#include "../lnr_paths.h"
#include "../../boot/hook_blob.h"
typedef struct {
    DIR dir;
    bool scanning,open,preview,error;
    /* count = saved games, total = verified ST64 + STFR files. */
    unsigned count,total,row,queued;
    bool activate,incomplete;
    char prefix[24],folder[LNR_DIR_CAP];
    resume_request_t slots[RESUME_LIMIT];
    uint16_t *thumb;
} card_states_t;
static card_states_t *cards;
static uint64_t card_id;
static char card_title[20];
static uint32_t card_tick;
static bool card_wait;
static int card_profile,card_mode;

static void card_clear(void) {
    if(cards) {
        if(cards->scanning) f_closedir(&cards->dir);
        if(cards->thumb) { rspq_wait(); free(cards->thumb); }
        free(cards);
        cards=NULL;
    }
    card_id=0;
    card_wait=false;
}

static void card_setup(menu_t *menu,path_t *path,rom_info_t *info,unsigned bytes) {
    card_profile=rom_inspect_options(path,info);
    card_mode=sharp_global(info->settings.sharpness==SHARP_INHERIT?
                           menu->settings.game_sharpness:info->settings.sharpness);
    if(get_memory_size()<(8<<20) || cart_type!=CART_SC || strcmp(menu->storage_prefix,"sd:/") ||
       !bytes || bytes>64u*1024*1024 || info->features.disk_conversion ||
       (bytes>SC64SS_FRAME_STASH_PI-0x10000000u && (!(info->settings.session&SX_DIRECT)||info->libdragon)) ||
       info->features.combo_rom_disk_game || info->settings.patches_enabled) return;
    memcpy(card_title,info->title,sizeof(card_title));
    card_id=(uint64_t)info->check_code;
    card_wait=true;
    card_tick=get_ticks_ms();
}

/* n is one-based. A new read at confirmation catches replacement, truncation,
   or removal since the listing. Never issue reads based on file offsets. */
static bool state_read_header(const char *folder,const char *prefix,uint64_t id,unsigned n,resume_request_t *out,bool preview) {
    char name[112];
    snprintf(name,sizeof(name),"sd:%s/%s%u",folder,prefix,n-1);
    FILE *f=fopen(name,"rb");
    if(!f) return false;
    setbuf(f,NULL);
    struct stat st;
    uint32_t *h=view_grid_idle_scratch();
    bool read_ok=!fstat(fileno(f),&st) && st.st_size==RESUME_BYTES &&
        fread(h,1,RESUME_HEADER,f)==RESUME_HEADER;
    /* Only the first directory scan can accept an empty slot. Badge,
       preview and launch always require a real, matching saved state. */
    if(read_ok && out && !out->slot && !preview && resume_empty(h,id>>32,(uint32_t)id,n-1)) {
        *out=(resume_request_t){.slot=n};
        return fclose(f)==0;
    }
    bool ok=read_ok && resume_header(h,n,id);
    if(!out) return fclose(f)==0 && ok;
    if(ok && out->slot) ok=resume_match(out,n,h);
    if(ok) {
        *out=(resume_request_t){h[5],h[6],h[7],h[17],h[28],h[3],n,0};
        if(preview && (h[2]&2)) {
            if(!cards->thumb) cards->thumb=memalign(16,RESUME_PREVIEW);
            if(cards->thumb) {
                rspq_wait();
                if(fread(cards->thumb,1,RESUME_PREVIEW,f)==RESUME_PREVIEW) {
                    data_cache_hit_writeback(cards->thumb,RESUME_PREVIEW);
                    cards->preview=true;
                }
            }
        }
    }
    return fclose(f)==0 && ok;
}

static bool card_read(unsigned n,resume_request_t *out,bool preview) {
    return state_read_header(cards->folder,cards->prefix,card_id,n,out,preview);
}

static unsigned state_slot_number(const char *q) {
    if(*q<'0'||*q>'9'||(*q=='0' && q[1]))return 0;
    char *end;
    unsigned long n=strtoul(q,&end,10);
    return !*end && n<RESUME_LIMIT ? (unsigned)n+1 : 0;
}

static unsigned state_filename_slot(const char *name,const char *prefix) {
    return strncasecmp(name,prefix,19) ? 0 : state_slot_number(name+19);
}

static bool card_step(path_t *path) {
    if(card_wait) {
        if((uint32_t)(get_ticks_ms()-card_tick)<120u) return false;
        card_wait=false;
        if(!card_id) card_id=state_content_id(path,view_grid_idle_scratch());
        if(!card_id || !(cards=calloc(1,sizeof(*cards)))) return false;
        snprintf(cards->prefix,sizeof(cards->prefix),"%08lX%08lX.st",
                 (unsigned long)(card_id>>32),(unsigned long)(uint32_t)card_id);
        lnr_path(cards->folder,LNR_STATES,card_title,card_id);
        int r=f_opendir(&cards->dir,cards->folder);
        if(r==FR_NO_FILE || r==FR_NO_PATH) {
            strcpy(cards->folder,OLD_STATES);
            r=f_opendir(&cards->dir,cards->folder);
        }
        if(r!=FR_OK) { card_clear(); return false; }
        cards->scanning=true;
        return true;
    }
    if(!cards || !cards->scanning || (cards->count && !cards->open)) return false;
    /* Check a match as soon as the directory yields it. At most 16 names
       and one header per frame. Never change which save the user selected. */
    FILINFO f;
    for(int i=0;i<16;i++) {
        int err=f_readdir(&cards->dir,&f);
        if(err!=FR_OK || !f.fname[0]) {
            if(err!=FR_OK)cards->incomplete=true;
            f_closedir(&cards->dir);
            cards->scanning=false;
            if(!cards->count) card_clear();
            return true;
        }
        if((f.fattrib&AM_DIR) || cards->total>=RESUME_LIMIT) continue;
        unsigned slot=state_filename_slot(f.fname,cards->prefix);
        if(!slot)continue;
        if(f.fsize!=RESUME_BYTES){ cards->incomplete=true;continue; }
        unsigned at=0;
        while(at<cards->total && cards->slots[at].slot<slot) ++at;
        if(at<cards->total && cards->slots[at].slot==slot) continue;
        resume_request_t r={0};
        if(card_read(slot,&r,false)) {
            if(cards->count && at<=cards->row) ++cards->row;
            memmove(&cards->slots[at+1],&cards->slots[at],(cards->total-at)*sizeof(r));
            cards->slots[at]=r;
            ++cards->total;
            if(r.len) {
                if(!cards->count)cards->row=at;
                ++cards->count;
                /* The scratch still holds this validated header. */
                const uint32_t *h=view_grid_idle_scratch();
                unsigned from=(h[2]>>8)&255u;
                if(r.sum && h[31]==slot && slot_pair_matches(h[2],from) && from>cards->queued)
                    cards->queued=from;
            }
        } else cards->incomplete=true;
        return true;
    }
    return true;
}

static void card_preview(void) {
    cards->preview=cards->error=false;
    if(cards->row>=cards->total || !cards->slots[cards->row].len) return;
    resume_request_t *r=&cards->slots[cards->row];
    cards->error=!card_read(r->slot,r,true);
}

static void card_draw(void) {
    char buf[64];
    unsigned row=cards->row,total=cards->total;
    unsigned rows=resume_rows(cards->slots,total,!cards->scanning && !cards->incomplete);
    unsigned first=(row/6)*6;
    if(rows>=6 && first+6>rows)first=rows-6;
    bool locked=row>=total;
    bool saved=!locked && cards->slots[row].len;
    bool ready=locked && row<total+2 && cards->count==total;
    bool queued=cards->count==total && cards->queued==total && !cards->scanning && !cards->incomplete;
    ui_components_dialog_draw(556,368);
    ui_components_box_draw(56+ui_offset_x,91+ui_offset_y,584+ui_offset_x,93+ui_offset_y,RGBA32(44,63,92,255));
    shelf_icon(GL_SAVE,62+ui_offset_x,65+ui_offset_y,RGBA32(90,217,255,255));
    shelf_label(86+ui_offset_x,73+ui_offset_y,277,ALIGN_LEFT,STL_BLUE,UI("Load save state","Cargar estado guardado"));
    snprintf(buf,sizeof(buf),UI("Used %u / %u%s","Usados %u / %u%s"),cards->count,total,cards->scanning?" +":"");
    shelf_label(369+ui_offset_x,73+ui_offset_y,209,ALIGN_RIGHT,STL_YELLOW,buf);
    for(unsigned i=0;i<6;i++) {
        unsigned k=first+i;
        if(k>=rows) break;
        bool grey=k>=total;
        resume_request_t *r=grey?NULL:cards->slots+k;
        int y=118+i*38;
        bool active=k==cards->row;
        ui_components_box_draw(56+ui_offset_x,y-17+ui_offset_y,302+ui_offset_x,y+17+ui_offset_y,active?RGBA32(23,66,142,255):grey?RGBA32(23,26,34,255):RGBA32(17,30,50,255));
        if(active) ui_components_box_draw(56+ui_offset_x,y-17+ui_offset_y,60+ui_offset_x,y+17+ui_offset_y,RGBA32(255,222,72,255));
        snprintf(buf,sizeof(buf),"%02u",grey?k+1:r->slot);
        shelf_label(67+ui_offset_x,y+ui_offset_y,45,ALIGN_LEFT,active?STL_YELLOW:grey?STL_GRAY:STL_BLUE,buf);
        if(grey || !r->len) {
            shelf_label(114+ui_offset_x,y+ui_offset_y,181,ALIGN_LEFT,grey?STL_GRAY:STL_BLUE,
                grey?UI("Inactive slot","Slot Inactivo"):UI("Available slot","Slot Disponible"));
            continue;
        }
        uint32_t d=r->day,t=r->time;
        if(d) snprintf(buf,sizeof(buf),"%02X/%02X/%02X  %02X:%02X",(unsigned)(d&255),
                         (unsigned)(d>>8&255),(unsigned)(d>>16&255),(unsigned)(t>>16&255),(unsigned)(t>>8&255));
        shelf_label(114+ui_offset_x,y+ui_offset_y,181,ALIGN_LEFT,STL_DEFAULT,d?buf:UI("No date","Sin fecha"));
    }
    ui_components_box_draw(324+ui_offset_x,100+ui_offset_y,568+ui_offset_x,284+ui_offset_y,RGBA32(38,75,100,255));
    if(saved && cards->preview && !cards->error) {
        surface_t image=surface_make_linear(cards->thumb,FMT_RGBA16,80,60);
        rdpq_mode_push();
        rdpq_set_mode_standard();
        rdpq_mode_filter(FILTER_BILINEAR);
        rdpq_tex_blit(&image,326+ui_offset_x,102+ui_offset_y,&(rdpq_blitparms_t){.scale_x=3,.scale_y=3});
        rdpq_mode_pop();
    } else if(saved) shelf_label(326+ui_offset_x,193+ui_offset_y,240,ALIGN_CENTER,STL_GRAY,UI("No preview","Sin captura"));
    else {
        ui_components_box_draw(326+ui_offset_x,102+ui_offset_y,566+ui_offset_x,282+ui_offset_y,RGBA32(14,26,44,255));
        if(locked) {
            unsigned start=total+((row-total)&~1u);
            for(unsigned j=0;j<2;j++) {
                int x=370+ui_offset_x+j*84;
                bool focus=start+j==row;
                ui_components_box_draw(x,149+ui_offset_y,x+68,200+ui_offset_y,RGBA32(35,51,72,255));
                if(focus)ui_components_box_draw(x,149+ui_offset_y,x+68,152+ui_offset_y,RGBA32(90,217,255,255));
                snprintf(buf,sizeof(buf),"%02u",start+j+1);
                shelf_label(x,175+ui_offset_y,68,ALIGN_CENTER,focus?STL_BLUE:STL_GRAY,buf);
            }
            shelf_label(326+ui_offset_x,226+ui_offset_y,240,ALIGN_CENTER,STL_DEFAULT,UI("8 MB per slot","8 MB por slot"));
        } else {
            shelf_label(326+ui_offset_x,174+ui_offset_y,240,ALIGN_CENTER,STL_BLUE,UI("Available slot","Slot Disponible"));
            shelf_label(326+ui_offset_x,210+ui_offset_y,240,ALIGN_CENTER,STL_DEFAULT,UI("Save in the IGR","Guarda en el IGR"));
        }
    }
    snprintf(buf,sizeof(buf),UI("Slot %u","Ranura %u"),locked?row+1:cards->slots[row].slot);
    shelf_label(318+ui_offset_x,310+ui_offset_y,256,ALIGN_CENTER,STL_YELLOW,buf);
    ui_components_box_draw(56+ui_offset_x,342+ui_offset_y,584+ui_offset_x,384+ui_offset_y,RGBA32(15,35,57,255));
    const char *help=UI("Start from the selected save.","Inicia el juego desde el estado seleccionado.");
    if(cards->error)help=UI("State unavailable. Reopen this game.","Estado no disponible. Vuelve a abrir la ficha.");
    else if(locked)help=row>=total+2?UI("Activate the previous pair first.","Activa primero la pareja anterior."):
        !ready?UI("Fill the available slots first.","Usa primero los slots disponibles."):
        queued || cards->activate?UI("Two more on restart if space allows.","Se activarán dos al iniciar si hay espacio."):
        UI("Enable two at launch. Requires free space.","Activa dos al iniciar si hay espacio libre.");
    else if(!saved)help=UI("Press Z in the IGR to save in this slot.","En el IGR pulsa Z para guardar en este slot.");
    else if(cards->activate)help=UI("Load to add two slots if space allows.","Carga y se añadirán dos si hay espacio.");
    else if(queued)help=UI("Two more on restart if space allows.","Se activarán dos al iniciar si hay espacio.");
    shelf_label(57+ui_offset_x,363+ui_offset_y,526,ALIGN_CENTER,cards->error?STL_ORANGE:STL_DEFAULT,help);
    shelf_label(57+ui_offset_x,400+ui_offset_y,526,ALIGN_CENTER,STL_BLUE,
        rows>6?UI("▲▼ Select    ◀▶ Page","▲▼ Elegir    ◀▶ Página"):UI("▲▼ Select","▲▼ Elegir"));
    ui_components_actions_bar_buttons_draw(saved?UI("A: Load","A: Cargar"):
        ready?(queued || cards->activate?UI("A: Choose","A: Elegir"):UI("A: Activate","A: Activar")):
        locked && row<total+2?UI("A: Free slot","A: Ir al libre"):NULL,UI("B: Back","B: Volver"),
        saved?UI("S: Load","S: Cargar"):NULL,NULL,NULL);
}
