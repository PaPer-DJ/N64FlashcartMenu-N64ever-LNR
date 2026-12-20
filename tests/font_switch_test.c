/* Actual font manager and Settings callback. Use libdragon's PC decoder with
   the final assets and simulate RDP font registration and allocation limits. */
#include <malloc.h>
#define main cover_checks
#include "cover_assets_test.c"
#undef main
#undef memalign
#undef debugf
typedef uint32_t color_t;
#define RGBA32(r,g,b,a) ((uint32_t)(r)<<24 | (uint32_t)(g)<<16 | (b)<<8 | (a))
typedef struct { color_t color; } rdpq_fontstyle_t;
typedef struct { void *buf; unsigned styles; int pt; } rdpq_font_t;

static rdpq_font_t faces[2], *bound;
static int megs, creates, saves, registrations, labels, opens, allocs, style_calls;
static bool deny, switching;
int get_memory_size(void) { return megs<<20; }
bool file_exists(char *p) { return access(p,F_OK)==0; }
static void *reserve_font(size_t alignment, size_t n) {
    assert(!switching);
    allocs++;
    return deny ? NULL : memalign(alignment,n);
}
static FILE *open_font(const char *p, const char *mode) {
    assert(!switching);
    opens++;
    return fopen(p,mode);
}
static rdpq_font_t *rdpq_font_load_buf(void *data, int n) {
    assert(!switching && creates<2 && n>=100 && !memcmp(data,"FNT\x0b",4));
    rdpq_font_t *face=faces+creates++;
    face->buf=data;
    face->pt=((unsigned char *)data)[11];
    return face;
}
static rdpq_font_t *rdpq_font_load(const char *path) {
    int size;
    void *p=asset_load(path,&size);
    return rdpq_font_load_buf(p,size);
}
static void rdpq_font_style(rdpq_font_t *f, int id, const rdpq_fontstyle_t *s) {
    assert(id>=0 && id<=14 && s->color);
    f->styles |= (1u<<id);
    ++style_calls;
}
static void rdpq_text_register_font(unsigned id, rdpq_font_t *f) {
    assert(id==1 && !bound && f && f->styles==0x7fff);
    bound=f; ++registrations;
}
static void rdpq_text_unregister_font(unsigned id) {
    assert(id==1 && bound); bound=NULL;
}

#define memalign reserve_font
#define fopen open_font
#include "../src/menu/fonts.c"
#undef memalign
#undef fopen

typedef struct { bool use_legacy_font; } settings_t;
typedef struct { settings_t settings; } menu_t;
static bool settings_action_fired;
static void settings_save(settings_t *s) {
    assert(bound && s->use_legacy_font==fonts_is_classic());
    ++saves;
}
static void update_settings_labels(menu_t *menu) {
    assert(menu->settings.use_legacy_font==fonts_is_classic());
    ++labels;
}
/* Calling view_grid_release_boxart from toggle_font would fail to link. */
#include "switch.inc"

static void check_case(int ram, bool legacy, bool custom, bool oom) {
    megs=ram;
    deny=oom;
    switching=false;
    menu_t m={.settings={legacy}};
    char path[]="rom:/Firple-Bold.font64";
    fonts_init(custom ? path : NULL,legacy);
    assert(bound && fonts_revision()==1 && registrations==1);
    assert(fonts_is_custom()==(custom && !oom));
    assert(bound->pt==(legacy || custom || oom ? 15 : 17));
    int nalloc=allocs,nopen=opens,styles=style_calls;
    switching=true;
    if(custom || oom) {
        assert(creates==1);
        toggle_font(&m,NULL);
        assert(bound==faces && !(saves+labels) && m.settings.use_legacy_font==legacy);
    } else {
        assert(creates==2 && nalloc==1 && nopen==1);
        for(int i=1;i<=10000;i++){
            settings_action_fired=false;
            toggle_font(&m,NULL);
            assert(saves==i && m.settings.use_legacy_font==fonts_is_classic());
            assert(m.settings.use_legacy_font==(legacy ^ (i&1)));
            assert(bound==&faces[m.settings.use_legacy_font ? 0 : 1]);
            assert(bound->pt==(m.settings.use_legacy_font ? 15 : 17));
            assert(fonts_revision()==(unsigned)i+1 && registrations==i+1);
            /* Selecting the same face must be a no-op. */
            assert(fonts_select(m.settings.use_legacy_font) && registrations==i+1);
        }
    }
    assert(nalloc==allocs && nopen==opens && styles==style_calls);
    for(int i=0;i<creates;i++) free(faces[i].buf);
    memset(faces,0,sizeof faces);
    current_font=classic=atkinson=bound=NULL;
    creates=saves=registrations=labels=opens=allocs=style_calls=revision=0;
}

static int requirement(const char *p){
    FILE *f=fopen(p,"rb");
    assert(f);
    setbuf(f,NULL);
    int size=cover_file_size(f);
    asset_parsed_header_t header;
    int need=asset_read_header(fileno(f),&header,&size);
    fclose(f);
    return need;
}
int main(void) {
    init_host_assets();
    int a=requirement("rom:/Firple-Bold.font64"), b=requirement("rom:/LNRAccess-Bold.font64");
    /* 17 pt retains all 339 glyphs and the one-pixel outline. Lock the
       actual two allocation limits, including alignment and load margin. */
    assert(a>0 && a<=66224 && b>0 && b<=72240);
    printf("Embedded buffers including alignment: Classic %d, Atkinson %d, total %d bytes.\n",a,b,a+b);
    for(int ram=4;ram<=8;ram+=4)for(int start=0;start<2;start++)
        for(int sd=0;sd<2;sd++)for(int fail=0;fail<2;fail++)check_case(ram,start,sd,fail);
    puts("40,000 live font switches with both start settings and RAM profiles. No font reload, reallocation, cover flush or style rebuild. SD priority and forced allocation failures OK.");
}
