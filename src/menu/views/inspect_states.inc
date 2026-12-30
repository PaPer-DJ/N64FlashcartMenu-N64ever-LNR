/* Scan in short, read-only steps after drawing. Only the confirmation
   handler may open an existing state for update, never create or truncate. */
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
    unsigned thumb_w;
    bool zooming,small,confirm,armed;
    uint32_t viewed_sum;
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
static bool state_access(const char *folder,const char *prefix,uint64_t id,unsigned n,resume_request_t *out,bool preview,bool erase) {
    char name[112];
    snprintf(name,sizeof(name),"sd:%s/%s%u",folder,prefix,n-1);
    FILE *f=fopen(name,erase?"r+b":"rb");
    if(!f) return false;
    setbuf(f,NULL);
    struct stat st;
    uint32_t *h=view_grid_idle_scratch();
    bool read_ok=!fstat(fileno(f),&st) && st.st_size==RESUME_BYTES &&
        fread(h,1,RESUME_HEADER,f)==RESUME_HEADER;
    /* Only the first directory scan can accept an empty slot. Badge,
       preview and launch always require a real, matching saved state. */
    if(read_ok && out && !out->slot && !preview && !erase && resume_empty(h,id>>32,(uint32_t)id,n-1)) {
        *out=(resume_request_t){.slot=n};
        return fclose(f)==0;
    }
    bool ok=read_ok && resume_header(h,n,id);
    if(!out) return fclose(f)==0 && ok;
    if(ok && out->slot) ok=resume_match(out,n,h);
    /* Match the exact slot and the header seen in the preview, including
       legacy states without a stored checksum. Update the same descriptor.
       Re-read the marker before changing any list, count or badge. */
    if(erase) {
        ok=ok && out->slot && cards->viewed_sum==(h[28]?h[28]:resume_sum(h));
        if(ok) {
            memset(h,0,512);
            h[0]=0x53544652u;h[1]=id>>32;h[2]=(uint32_t)id;h[3]=n-1;
            ok=!fseek(f,0,SEEK_SET) && fwrite(h,1,512,f)==512 && !fflush(f) &&
               !fseek(f,0,SEEK_SET) && fread(h,1,512,f)==512 && resume_empty(h,id>>32,(uint32_t)id,n-1);
        }
        return fclose(f)==0 && ok;
    }
    if(ok) {
        *out=(resume_request_t){h[5],h[6],h[7],h[17],h[28],h[3],n,0};
        if(preview)cards->viewed_sum=h[28]?h[28]:resume_sum(h);
        if(preview && (h[2]&2)) {
            /* One decoded surface, only while the card is open. The header
               has already been checked and its scratch can hold any RGB332
               image. Holding C never allocates, converts or reopens a file. */
            if(!cards->thumb) {
                cards->thumb=memalign(16,THUMB_BYTES*2);
                cards->small=!cards->thumb;
                if(cards->small)cards->thumb=memalign(16,RESUME_PREVIEW);
            }
            if(cards->thumb) {
                unsigned len=h[27];
                unsigned src=len==THUMB_BYTES?THUMB_W:len==THUMB_V15_BYTES?120u:80u;
                unsigned w=cards->small?80u:src;
                void *to=src==80?(void *)cards->thumb:(void *)h;
                rspq_wait();
                if(fread(to,1,len,f)==len) {
                    const uint8_t *pix=to;
                    if(w!=src) {
                        for(unsigned y=0;y<60;++y)
                            for(unsigned x=0;x<80;++x)
                                cards->thumb[y*80+x]=thumb_5551(pix[(y*src/80)*src+x*src/80]);
                    } else if(src!=80) {
                        for(unsigned i=0;i<len;++i)cards->thumb[i]=thumb_5551(pix[i]);
                    }
                    data_cache_hit_writeback(cards->thumb,2*w*(w*3/4));
                    cards->thumb_w=w;
                    cards->preview=true;
                }
            }
        }
    }
    return fclose(f)==0 && ok;
}

static bool state_read_header(const char *folder,const char *prefix,uint64_t id,unsigned n,resume_request_t *out,bool preview) {
    return state_access(folder,prefix,id,n,out,preview,false);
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
    cards->zooming=cards->preview=cards->error=false;
    if(cards->row>=cards->total || !cards->slots[cards->row].len) return;
    resume_request_t *r=&cards->slots[cards->row];
    cards->error=!card_read(r->slot,r,true);
}

extern unsigned lnr_trim_current(const char *title,uint64_t id);

static bool card_delete_selected(void) {
    if(cards->scanning || cards->error || cards->row>=cards->total || !cards->count)return false;
    resume_request_t *r=&cards->slots[cards->row];
    if(!r->len || !r->slot ||
       !state_access(cards->folder,cards->prefix,card_id,r->slot,r,false,true))return false;
    *r=(resume_request_t){.slot=r->slot};
    cards->count--;
    cards->queued=0;
    cards->activate=cards->preview=false;
    /* A legacy directory may contain other games. Only trim the verified,
       contiguous per-game layout and never move a surviving save. */
    unsigned n=cards->total;
    if(n>2 && !cards->incomplete && cards->slots[n-1].slot==n &&
       strcmp(cards->folder,OLD_STATES)) {
        unsigned freed=lnr_trim_current(card_title,card_id);
        if(freed<=n-2)cards->total-=freed;
    }
    if(cards->count && cards->row>=cards->total) {
        cards->row=cards->total-1;
        while(cards->row && !cards->slots[cards->row].len)--cards->row;
        card_preview();
    }
    return true;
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
    bool image_ok=saved && cards->preview && !cards->error;
    bool zoom=image_ok && cards->zooming;
    bool ask=cards->confirm;
    if(!zoom) {
        ui_components_dialog_draw(556,368);
        ui_components_box_draw(56+ui_offset_x,91+ui_offset_y,584+ui_offset_x,93+ui_offset_y,RGBA32(44,63,92,255));
        shelf_icon(GL_SAVE,62+ui_offset_x,65+ui_offset_y,RGBA32(90,217,255,255));
        shelf_label(86+ui_offset_x,73+ui_offset_y,277,ALIGN_LEFT,ask?STL_ORANGE:STL_BLUE,ask?UI("Delete state","Borrar estado"):UI("Manage save states","Gestionar estados"));
        snprintf(buf,sizeof(buf),UI("Used %u / %u%s","Usados %u / %u%s"),cards->count,total,cards->scanning?" +":"");
        shelf_label(369+ui_offset_x,73+ui_offset_y,209,ALIGN_RIGHT,STL_YELLOW,buf);
        for(unsigned i=0;i<6;i++) {
            unsigned k=first+i;
            if(k>=rows) break;
            bool grey=k>=total;
            resume_request_t *r=grey?NULL:cards->slots+k;
            int y=118+i*38;
            bool active=k==cards->row;
            ui_components_box_draw(56+ui_offset_x,y-17+ui_offset_y,302+ui_offset_x,y+17+ui_offset_y,active?(ask?RGBA32(127,35,38,255):RGBA32(23,66,142,255)):grey?RGBA32(23,26,34,255):RGBA32(17,30,50,255));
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
        if(!image_ok)ui_components_box_draw(324+ui_offset_x,100+ui_offset_y,568+ui_offset_x,284+ui_offset_y,RGBA32(38,75,100,255));
    }
    if(image_ok) {
        int iw=cards->thumb_w,ih=iw*3/4;
        int scale=(iw==80?3:2)*(zoom?2:1);
        int w=iw*scale,h=ih*scale;
        int x=(zoom?320:446)-w/2+ui_offset_x, y=(zoom?240:196)-h/2+ui_offset_y;
        if(zoom)ui_components_dialog_draw(w+12,h+12);
        ui_components_box_draw(x-2,y-2,x+w+2,y+h+2,RGBA32(38,75,100,255));
        surface_t image=surface_make_linear(cards->thumb,FMT_RGBA16,iw,ih);
        rdpq_mode_push();
        rdpq_set_mode_standard();
        rdpq_mode_filter(zoom?FILTER_POINT:FILTER_BILINEAR);
        rdpq_tex_blit(&image,x,y,&(rdpq_blitparms_t){.scale_x=scale,.scale_y=scale});
        rdpq_mode_pop();
        if(zoom) {
            ui_components_actions_bar_buttons_draw(NULL,NULL,NULL,UI("C: ◀ Release to return","C: ◀ Suelta para volver"),NULL);
            return;
        }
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
    if(ask) {
        snprintf(buf,sizeof(buf),UI("Delete state %u? This cannot be undone.","¿Borrar estado %u? No se puede deshacer."),cards->slots[row].slot);
        shelf_label(57+ui_offset_x,363+ui_offset_y,526,ALIGN_CENTER,STL_ORANGE,buf);
        shelf_label(57+ui_offset_x,400+ui_offset_y,526,ALIGN_CENTER,STL_DEFAULT,
            UI("In-game saves are kept.","Se conservan las partidas del juego."));
        ui_components_actions_bar_buttons_draw(UI("A: Confirm","A: Confirmar"),UI("B: Cancel","B: Cancelar"),
            UI("S: Confirm","S: Confirmar"),NULL,NULL);
        return;
    }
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
    ui_components_actions_bar_buttons_draw(saved && !cards->error?UI("A: Load","A: Cargar"):
        ready?(queued || cards->activate?UI("A: Choose","A: Elegir"):UI("A: Activate","A: Activar")):
        locked && row<total+2?UI("A: Free slot","A: Ir al libre"):NULL,UI("B: Back","B: Volver"),
        saved && !cards->error && !cards->scanning?UI("S: Delete","S: Borrar"):NULL,image_ok?UI("C: ◀ Hold to zoom","C: ◀ Mantén para ampliar"):NULL,NULL);
}
