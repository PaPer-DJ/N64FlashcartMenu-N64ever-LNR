#ifndef LNR_ES_WINDOW_H
#define LNR_ES_WINDOW_H

/* Browser-only ownership. Two original 50 KiB lanes are always available.
 * Additional storage is acquired lazily, never as one large allocation.
 * No pointer to a directory entry is kept. Keys die with the directory. */
typedef struct {
    surface_t image;
    uint8_t *extra;
    int key;
    uint32_t age;
    unsigned kind;
} es_tile_t;
static struct {
    es_tile_t tile[16];
    uint32_t clock;
    int allocated,slot,direction,pending,ahead,kind;
    bool tight,idle,parked;
} window;

static void window_drop(void) {
    if(window.allocated) {
        rspq_wait();
        for(int i=2;i<window.allocated;i++)free(window.tile[i].extra);
    }
    memset(&window,0,sizeof window);
}
static es_tile_t *window_find(int index) {
    for(int i=0;i<window.allocated;i++)
        if(window.tile[i].key==index+1)return window.tile+i;
    return NULL;
}
/* CI8 cards already use a copy in the shared next lane. The description
 * overwrites focus. Forget just these two keys, keep all independent tiles,
 * and point a borrowed selection at the safe copy until the user returns. */
static inline void window_park(es_tile_t *selected,surface_t copy) {
    es_tile_t saved=*selected;
    window.tile[0].key=window.tile[1].key=0;
    if(selected<window.tile+2) {
        saved.image=copy;
        window.tile[1]=saved;
    }
    window.pending=window.ahead=0;window.idle=false;
    window.parked=true;
}
/* Preserve in-flight work when the cursor catches a speculative read.
 * Crossing a warm neighbour on the way to it must not restart that read. */
static void window_move(int index,bool compatible) {
    int delta=index-preview.index;
    int left=window.pending-1-index;
    bool keep=compatible && window.pending &&
        (!left || (window_find(index) && (delta>0?left>0 && left<=4:left<0 && left>=-4)));
    if(!keep) {es_cancel();window.pending=0;}
    window.ahead=0;window.idle=false;
    if(preview.index>=0)window.direction=delta;
}
static void window_hit(es_tile_t *item) {
    item->age=++window.clock;
    window.kind=item->kind;
    preview.image=item->image;
    preview.step=-1;
}
static int window_take(bool ahead) {
    bool big=get_memory_size()>=(8<<20);
    int cap=big?(window.kind==2?16:window.kind==1?8:6):2+window.kind;
    if(window.allocated<2)window.allocated=2;
    int victim=-1;
    for(int i=0;i<window.allocated;i++) {
        es_tile_t *s=window.tile+i;
        if(!s->key)return i;
        if(s->key==preview.index+1)continue;
        if(victim<0 || (uint32_t)(window.clock-s->age)>(uint32_t)(window.clock-window.tile[victim].age)) victim=i;
    }
    if(window.allocated<cap && !window.tight) {
        /* Mimic the gallery's memory guard. A directory can be large,
         * and the MP3 buffers, parser and PNG decoder need headroom. */
        void *guard=malloc(big?128*1024:64*1024);
        void *p=guard?memalign(64,COVER_WORK_BYTES):NULL;
        free(guard);
        if(p) {
            window.tile[window.allocated].extra=p;
            return window.allocated++;
        }
        window.tight=true;
    }
    /* Under pressure retain the most recent pair; never evict a visible
     * surface for speculation. Never touch the active drawing queue. */
    if(ahead && window.allocated<=2)return -1;
    return victim;
}
static void window_request(menu_t *m,int index,const char *name,int slot,bool ahead) {
    window.slot=slot;
    window.pending=index+1;
    es_tile_t *s=window.tile+slot;
    if(s->key)rspq_wait();
    s->key=0;
    es_preview_begin(path_get(m->browser.directory),name,preview.mode,
                     view_grid_preview_work(),slot==1);
    es_set_stream(s->extra,ahead);
}
static void window_pump(bool ahead) {
    const es_view_t *v=es_step();
    if(v && v->busy)return;
    if(v && v->art.buffer) {
        es_tile_t *s=window.tile+window.slot;
        s->key=window.pending;s->image=v->art;s->kind=v->kind;
        if(ahead)s->age=++window.clock;
        else window_hit(s);
    } else if(!ahead)preview.step=-1;
    window.pending=0;
    es_cancel();
}
static void window_idle(menu_t *m) {
    if(window.idle || !sound_allow_prefetch() || !sound_before_art())return;
    if(window.pending) {window_pump(true);return;}
    /* Refill in the last direction first, then cover a reversal. Keep
     * two slots for the current and previous selection under pressure. */
    bool big=get_memory_size()>=(8<<20);
    int lead=big?(window.kind==2?4:window.kind==1?2:1):(window.kind?1:0);
    int back=big || window.kind==2;
    if(window.tight) {
        if(lead>window.allocated-2)lead=window.allocated-2;
        back=window.allocated>lead+2;
    }
    if(preview.image.buffer) {
        while(window.ahead<lead+back) {
            int offset=++window.ahead;
            if(offset>lead)offset=-1;
            int k=preview.index+(window.direction<0?-offset:offset);
            if(k<0 || k>=m->browser.entries || m->browser.list[k].type!=ENTRY_TYPE_EMULATOR ||
               window_find(k))continue;
            int slot=window_take(true);
            if(slot<0)break;
            window_request(m,k,m->browser.list[k].name,slot,true);
            window_pump(true);return;
        }
    }
    window.idle=es_catalog_idle(path_get(m->browser.directory));
}
static void window_view(menu_t *m,entry_t *e) {
    if(b_hold || pop_multi)return;
    bool enabled=m->settings.emu_art && (es_options&(ES_PENDING|ES_IMAGES));
    if(enabled && !preview.step) {
        es_tile_t *s=window_find(preview.index);
        if(s) {window_hit(s);return;}
    }
    /* A warm selection can replenish its window after a short rest.
     * A cold selection or an A/Z jump always keeps the original delay. */
    uint32_t frame_tick=get_ticks_ms();
    if(actions_direction_held() || az_wait(files_letter,files_target,preview.index,frame_tick,files_tick))return;
    uint32_t still=frame_tick-preview.since;
    if(enabled && window.pending==preview.index+1) {
        /* Already opened for prefetch. Reuse the decoder and file offset
         * at foreground priority, without a second 500 ms cold dwell. */
        if(!sound_before_art())return;
        es_set_stream(window.tile[window.slot].extra,false);
        preview.step=1;window_pump(false);return;
    }
    if(still<(preview.image.buffer?65u:500u)) {
        /* Start metadata during the quiet part of a cold dwell. Keep the
         * art timer, the A/Z pause and continuous scrolling untouched. */
        if(still>=150u && sound_allow_prefetch() && sound_before_art())
            (void)es_catalog_idle(path_get(m->browser.directory));
        return;
    }
    if(!enabled || preview.step<0) {window_idle(m);return;}
    if(!preview.step) {
        if(!sound_before_art())return;
        preview.mode=m->settings.emu_art;
        int slot=window_take(false);
        if(slot<0)return;
        window_request(m,preview.index,e->name,slot,false);
        preview.step=1;
    }
    window_pump(false);
}
#endif
