/* The real viewport, ranking, focus, display copy and background scheduler
   are extracted by tests/run_gallery.sh. Mock only I/O, RDP and heap limits.
   Counters measure work, not console frame rate. */
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "cover_cache.h"

typedef struct { void *buffer; int width, height; } surface_t;
typedef surface_t sprite_t;
typedef struct {
    surface_t *image;
    char *source_path;
    int cell_w, cell_h;
    bool loading;
} component_boxart_t;

static int reads, waits, hits, originals, evictions, info_reads, spec_reads;
static int used, capacity, allocs, peak, failures, reused, first_optional;
static bool read_error, compact, refuse_reserve, defer_test, deny_extra;
static int probes;
static cover_work_t work;
static sprite_t spr;
static surface_t sprite_get_pixels(sprite_t *s) { return *s; }
static void rspq_wait(void) { ++waits; }
static cover_result_t load_dfs_sprite(const char *p, sprite_t **s, void *dst, int n) {
    ++reads;
    assert(dst == work.focus.bytes && n == (int)sizeof(work.focus.bytes));
    if (read_error) return COVER_READ;
    strcpy(dst, p);
    spr = (surface_t){dst, 158, 112};
    *s = &spr;
    return COVER_OK;
}
static int ui_components_boxart_alpha_threshold(component_boxart_t *b) { (void)b; return 1; }
static void draw_original(const surface_t *s, int threshold, int x, int y, int w, int h) {
    (void)x; (void)y;
    assert(s && s->buffer && threshold == 1 && w > 0 && h > 0);
    ++originals;
}
static void rdpq_mode_push(void) {}
static void rdpq_mode_pop(void) {}
static void rdpq_set_mode_copy(bool alpha) { assert(!alpha); }
static void rdpq_tex_blit(const surface_t *s, int x, int y, void *p) {
    assert(s->buffer && x >= 0 && y >= 0 && !p);
    ++hits;
}

#define FMT_RGBA16 2
static unsigned char reserve;
static void *guard(size_t n) {
    assert(n == 40*1024);
    return refuse_reserve ? NULL : &reserve;
}
static void *mock_memalign(unsigned a, size_t n) {
    if (used >= capacity) { ++failures; return NULL; }
    void *p = aligned_alloc(a, n);
    assert(p && !((uintptr_t)p & (a-1)));
    ++allocs;
    if (++used > peak) peak = used;
    return p;
}
static void release(void *p) {
    if (!p || p == &reserve) return;
    assert(used > 0);
    --used;
    free(p);
}
static void data_cache_hit_writeback_invalidate(void *p, size_t size) {
    /* ASan catches accidental reuse of a smaller allocation. */
    memset(p, 0x66, size);
}
static surface_t surface_make(void *p, int fmt, int w, int h, unsigned stride) {
    assert(fmt == FMT_RGBA16 && stride >= (unsigned)w*2);
    return (surface_t){p,w,h};
}
static void rdpq_attach_clear(surface_t *s, void *z) { assert(s->buffer && !z); }
static void rdpq_detach_wait(void) {}

#define malloc guard
#define memalign mock_memalign
#define free release
#include "cover_draw.inc"
#undef malloc
#undef memalign

#define COUNT 2048
#define TILE_AREA_Y0 52
#define GRID_Y1 400
#define G_PADY 8
#define G_GAP 6

typedef struct { int mode, next_mode, bookkeeping; } menu_t;
typedef struct {
    uint32_t art_last_visible;
    bool info_loaded;
    int retry_frames;
    bool art_attempted;
    char game_code[5];
    int art_status;
} entry_t;
static int grid_tab;
static bool ss_active, lib_scan_working, fav_meta_dirty;
static bool grid_more_active, show_history, show_metadata, fav_working, show_inspect;
static bool show_confirm_remove, show_confirm_sort, show_confirm_clear, show_confirm_autosort;
static bool move_mode, splash_active;
static float sel_enter_t = 1.0f;
static component_boxart_t *boxart_cache[COUNT], data[COUNT];
static entry_t fav_entry_cache[COUNT];
static surface_t cached = {&spr,104,74}, missed, images[COUNT];
static char paths[COUNT][24];
static int row_of[COUNT], total_rows, sel_fav, scroll_row, fav_count = COUNT;
static int fav_indices[COUNT], cols, row_h[COUNT], width[COUNT], height[COUNT];
static uint32_t grid_art_clock;
static menu_t m;

#include "cover_rows.inc"

static unsigned writes;
static void bookkeeping_save_favorites(int *f) { (void)f; ++writes; }
static cover_work_t *grid_decoder(void) { return compact ? &work : NULL; }
static bool art_can_fit(void) { ++probes; return !deny_extra && used < capacity; }
static void load_rom_info_into(entry_t *e, int fi, menu_t *menu) {
    assert(menu == &m && e == &fav_entry_cache[fi]);
    e->game_code[0] = 'A';
    ++info_reads;
}
static void ui_components_boxart_free(component_boxart_t *b) {
    assert(b && !b->loading);
    if (b->image) release(b->image->buffer);
    ++evictions;
}

static void gm_load_boxart(menu_t *menu, int gi, cover_reuse_t *reuse, bool optional) {
    int i = fav_indices[gi], r = row_of[gi];
    assert(menu == &m && !boxart_cache[i]);
    assert(optional == (r < scroll_row || r > visible_last_row()));
    if (optional) {
        ++spec_reads;
        if (first_optional == -1) first_optional = r;
        int up = (scroll_row+total_rows-r)%total_rows;
        int down = (r+total_rows-visible_last_row())%total_rows;
        int depth = compact ? 2 : 3;
        assert(up<=depth || down<=depth);
    }
    ++reads;
    fav_entry_cache[i].art_attempted = true;
    if (defer_test && optional && gi % 3 == 0) {
        fav_entry_cache[i].art_status = COVER_DEFER;
        return;
    }
    fav_entry_cache[i].art_status = COVER_OK;
    images[i] = (surface_t){0};
    data[i] = (component_boxart_t){.image = images+i, .source_path = compact ? paths[i] : NULL};
    boxart_cache[i] = data+i;
    if (compact) {
        sprite_t src = {&spr, width[gi] > height[gi] ? 158 : 112,
                             width[gi] > height[gi] ? 112 : 158};
        int before = allocs;
        cache_display_cell(data+i, images+i, &src, width[gi], height[gi], reuse);
        if (images[i].buffer && before == allocs) ++reused;
        if (gi == sel_fav) {
            begin_focus(paths[i]);
            strcpy((char *)work.focus.bytes, paths[i]);
            focus_pixels = (surface_t){work.focus.bytes, src.width, src.height};
        }
    } else {
        images[i] = (surface_t){mock_memalign(64, 64),158,112};
        assert(images[i].buffer);
    }
    if (images[i].buffer) memcpy(images[i].buffer, &i, sizeof(i));
}
static void sound_checkpoint(void) {}
static bool sound_allow_prefetch(void) { return true; }
static bool art_idle;
static unsigned art_passes,slept;
#include "cover_schedule.inc"
#undef free

static void clear(void) {
    for (int i=0; i<COUNT; ++i) {
        if (boxart_cache[i]) ui_components_boxart_free(boxart_cache[i]);
        boxart_cache[i] = NULL;
    }
    assert(!used);
    memset(fav_entry_cache,0,sizeof(fav_entry_cache));
    ui_components_boxart_forget_focus();
    art_window.valid = false;
}

static void reset(bool small, int c, int r, int slots, int count) {
    clear();
    compact = small;
    capacity = slots;
    cols = c;
    fav_count = count;
    total_rows = (count + cols-1)/cols;
    first_optional = -1;
    scroll_row = sel_fav = peak = 0;
    for (int i=0; i<COUNT; ++i) {
        row_of[i] = i / cols;
        row_h[i] = r == 4 ? 74 : r == 3 ? 96 : 112;
        width[i] = 104;
        height[i] = 74;
        fav_indices[i] = (i*1057+29)%COUNT;
        snprintf(paths[i],sizeof(paths[i]),"cover-%d",i);
    }
    assert(visible_last_row() == (total_rows < r ? total_rows : r)-1);
}

static bool ready(int gi) {
    int i = fav_indices[gi];
    component_boxart_t *b = boxart_cache[i];
    if (!b || !b->image || !b->image->buffer) return false;
    assert(!memcmp(b->image->buffer,&i,sizeof(i)));
    return true;
}
static void assert_row(int row) {
    for (int gi=0;gi<fav_count;++gi) if (row_of[gi]==row && !ready(gi)) {
        fprintf(stderr,"Missing tile %d at row %d (viewport %d-%d, selected %d, %d/%d slots, compact %d, %d games, direction %d, blocked %d)\n",gi,row,scroll_row,visible_last_row(),sel_fav,used,capacity,compact,fav_count,art_window.direction,art_window.blocked);
        abort();
    }
}
static void assert_window(void) {
    for (int r=scroll_row; r<=visible_last_row(); ++r) assert_row(r);
    assert_row((scroll_row+total_rows-1)%total_rows);
    assert_row((visible_last_row()+1)%total_rows);
}
static void run(int frames) {
    while (frames--) {
        int work_before = reads + info_reads;
        maybe_background_load(&m);
        assert(reads+info_reads-work_before <= 1);
        assert(used <= capacity && used <= (compact ? COVER_GRID_LIMIT : COVER_NATIVE_LIMIT));
    }
}
static int settled_frames;
static void assert_idle(void) {
    if(boxart_cache[fav_indices[sel_fav]]) {
        unsigned passes=art_passes;
        show_inspect=true;
        run(60);
        show_inspect=false;
        assert(art_passes==passes);
    }
    int old_reads = reads+info_reads, old_waits = waits, old_evictions = evictions, old_probes=probes;
    for (int k=0; k<120; ++k) {
        grid_more_active = k >= 60;
        for (int gi=scroll_row*cols; gi<fav_count && row_of[gi]<=visible_last_row(); ++gi) {
            int fi = fav_indices[gi];
            bool ok = ui_components_boxart_blit(boxart_cache[fi],10,10,width[gi],height[gi],gi == sel_fav);
            if (ready(gi)) assert(ok);
            if (compact && gi == sel_fav) assert(ok && !strcmp((char *)work.focus.bytes,paths[fi]));
        }
        run(1);
        ++settled_frames;
    }
    grid_more_active = false;
    assert(old_reads == reads+info_reads && old_waits == waits && old_evictions == evictions && old_probes==probes);
}

static void test_page(int c, int r, int slots) {
    reset(true,c,r,slots,COUNT);
    for (int n=0; n<18; ++n) {
        scroll_row = n<8 ? n*r : n<16 ? (15-n)*r : n==16 ? total_rows-1 : 0;
        sel_fav = scroll_row*cols;
        int last = visible_last_row();
        run(120);
        assert(visible_last_row() == last);
        if (slots >= c*r)
            for (int j=scroll_row; j<=last; ++j) assert_row(j);
        if (slots >= c*(r+2)) assert_window();
        assert_idle();
    }
}

static void assert_deep(int depth) {
    assert_window();
    for (int d=2;d<=depth;++d) {
        assert_row((scroll_row+total_rows-d)%total_rows);
        assert_row((visible_last_row()+d)%total_rows);
    }
}
static void test_scrolling(bool small) {
    const int depth=small?2:3;
    reset(small,5,3,64,600);
    int baseline = allocs, rotations = reused;
    run(50);
    assert_window();
    assert(first_optional==3 && used==25);
    for (int d=2; d<=depth; ++d) {
        first_optional=-1;
        run(10);
        assert(first_optional==2+d);
        assert_row(2+d);
        run(10);
        assert_deep(d);
    }
    assert(used==15+10*depth);
    for (int j=0; j<140; ++j) {
        /* Only the outermost row needs loading. At the instant of
           scroll all 15 visible tiles have already been drawn into RAM. */
        int dir = j<70 ? 1 : -1;
        scroll_row += dir;
        sel_fav = cols * (scroll_row + (dir > 0 ? 2 : 0));
        for (int i=scroll_row; i<=visible_last_row(); ++i) assert_row(i);
        int start_reads = spec_reads;
        first_optional = -1;
        sel_enter_t = .19f;
        run(1);
        sel_enter_t = .57f;
        run(2);
        assert(start_reads==spec_reads);
        sel_enter_t = 1.0f;
        run(12);
        assert_deep(depth);
        assert(spec_reads - start_reads <= 5);
        if (first_optional>=0) assert(first_optional==(dir>0 ? scroll_row+2+depth : (scroll_row+total_rows-depth)%total_rows));
        if (j%10==0) assert_idle();
    }
    assert(peak==(small ? 35 : 56));
    if (small) assert(allocs-baseline==35 && reused-rotations==700);
    printf("%s: 140 one-row moves, all 15 visible before each redraw, %d rows warm either way. Peak %d. Reuses %d.\n",
           small ? "4 MiB" : "8 MiB",depth,peak,reused-rotations);
    /* Jump around quickly and interrupt with a popup before settling. */
    int prev = spec_reads;
    for (int i=0; i<72; ++i) {
        scroll_row = (17*i)%(total_rows-3);
        sel_fav = scroll_row*cols;
        sel_enter_t = 0.38f;
        run(2);
    }
    assert(prev==spec_reads);
    grid_more_active=true;
    sel_enter_t=1;
    int total=reads+info_reads;
    run(180);
    assert(total==reads+info_reads);
    grid_more_active=false;
    run(100);
    assert_window();
    assert_idle();
}

static void test_edges(bool small) {
    reset(small,5,3,small?30:64,127);
    run(100);
    assert_window();
    scroll_row=total_rows-3;
    sel_fav=fav_count-1;
    run(100);
    assert(art_window.direction == -1);
    assert_window();
    sel_fav=scroll_row=0;
    run(100);
    assert(art_window.direction == 1);
    assert_window();
    for (int i=0;i<fav_count;i+=7) {
        width[i]=80; height[i]=112;
        row_h[row_of[i]]=112;
    }
    clear();
    for (int i=0; i<total_rows; ++i) {
        scroll_row = i;
        sel_fav=i*cols;
        run(90);
        assert_window();
    }
    for (int n=1; n<=25; ++n) {
        reset(small,5,3,small?25:64,n);
        run(90);
        assert_window();
        assert_idle();
    }
    reset(small,5,3,small?25:64,100);
    defer_test = true;
    run(100);
    for (int i=0; i<3; ++i) assert_row(i);
    assert(!ready(15));
    assert_idle();
    scroll_row=1;
    sel_fav=15;
    run(100);
    assert_row(3);
    defer_test = false;
}

static void test_pressure(void) {
    /* Refuse the new outer ring without destabilizing the original window. */
    reset(true,5,3,64,600);
    deny_extra=true;
    run(110);
    assert_window();
    assert(used==25 && !ready(20) && !ready(590));
    assert_idle();
    deny_extra=false;
    scroll_row=1; sel_fav=15;
    run(90);
    assert_deep(2);
    /* With 20 visible tiles 40 slots are enough for two complete rings. */
    reset(true,5,4,64,600);
    run(100);
    assert_deep(2);
    assert(used==40);
    assert_idle();
    /* A 2 or 3 row jump during a burst hits the prefetched window. */
    for (int d=2;d<=3;d++) {
        reset(d==2,5,3,64,COUNT);
        run(110);
        assert_deep(d);
        int start=reads;
        scroll_row=d;
        sel_fav=(d+2)*5;
        for (int i=scroll_row;i<=visible_last_row();i++) assert_row(i);
        assert(start==reads);
    }

    reset(true,5,3,25,100);
    refuse_reserve = true;
    run(100);
    assert(!used && visible_last_row()==2);
    assert_idle();
    refuse_reserve = false;
    scroll_row=1; sel_fav=15;
    run(120);
    assert_window();
    assert(used==25);
    gm_trim_prefetch();
    assert(used==15);
    for (int i=1;i<=3;++i) assert_row(i);
    run(100);
    assert_window();
    /* Room for the viewport and just one neighbour: follow direction. */
    reset(true,5,3,20,250);
    run(100);
    assert(used==20);
    assert_row(3);
    scroll_row=1; sel_fav=15;
    run(100);
    for (int r=1;r<=4;++r) assert_row(r);
    assert_idle();
    sel_fav=10;
    run(100);
    for (int r=0;r<=3;++r) assert_row(r);
    assert_idle();
    reset(false,5,3,20,250);
    for (int i=0;i<15;++i) {
        scroll_row=i; sel_fav=(i+2)*5;
        run(100);
        for (int r=i;r<i+4;++r) assert_row(r);
        assert_idle();
    }
}


int main(void) {
    setbuf(stdout, NULL);
    component_boxart_t b = {&missed,"rom:/boxart/ABCE/front.sprite",104,74,false};
    for (int i=0; i<1000; ++i) assert(!ui_components_boxart_blit(&b,0,0,104,74,false));
    assert(!reads && !waits);
    assert(ui_components_boxart_prepare_focus(&b,&work));
    for (int i=0; i<1000; ++i) {
        assert(ui_components_boxart_blit(&b,0,0,120,90,true));
        assert(!ui_components_boxart_prepare_focus(&b,&work));
    }
    assert(reads==1 && originals==1000);
    for (int i=0;i<=40;i++) {
        cover_rect_t frame=ui_components_zoom_frame(&b,104,74,i);
        assert(frame.w==104+2*i && frame.h>=74 && frame.h<=74+2*i);
        assert(cover_fit(158,112,frame.w,frame.h).scale==cover_fit(158,112,104+2*i,74+2*i).scale);
    }
    assert(ui_components_zoom_frame(&b,104,74,40).h<154);
    assert(reads==1);
    b.source_path = "rom:/boxart/ABCP/front.sprite";
    read_error = true;
    assert(ui_components_boxart_prepare_focus(&b,&work));
    for (int i=0; i<90; ++i) {
        assert(!ui_components_boxart_blit(&b,0,0,120,90,true));
        assert(!ui_components_boxart_prepare_focus(&b,&work));
    }
    assert(reads==2);
    read_error = false;
    assert(ui_components_boxart_prepare_focus(&b,&work));
    assert(reads==3);
    b.source_path = NULL;
    b.image = &cached;
    assert(ui_components_boxart_blit(&b,0,0,104,74,false));
    assert(reads==3);
    test_scrolling(true);
    test_scrolling(false);
    test_edges(true);
    test_edges(false);
    test_pressure();
    for (int limit=0; limit<=40; ++limit) {
        test_page(5,4,limit);
        test_page(6,2,limit);
        test_page(5,3,limit);
        test_page(4,3,limit);
    }
    clear();
    assert(hits > 0 && failures > 0);
    reset(true,5,3,35,65);
    grid_tab=3; fav_meta_dirty=true;
    run(300); assert(fav_meta_dirty && writes==0);
    grid_tab=0; move_mode=true; run(300); assert(fav_meta_dirty && writes==0);
    move_mode=false; run(300); assert(!fav_meta_dirty && writes==1);
    unsigned scans=art_passes, skips=slept;
    run(1000);
    assert(art_passes==scans && slept==skips+1000);
    sel_fav++; run(3); assert(art_passes>scans);
    printf("Idle optimization: 1000 settled frames, zero list scans. Changed selection woke scheduler.\n");
    clear();
    puts("A pending favorites write waits for library and drag mode to finish, then runs once.");
    printf("Cover regression OK: 164 memory/layout configurations x 18 stops, %d settled/popup frames. Zero recurring reads, heap probes, waits or evictions.\n",settled_frames);
}
