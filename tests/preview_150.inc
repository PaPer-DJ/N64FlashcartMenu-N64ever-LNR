/* Program-generated fixtures, also used to test the SD readers. */
#define view_grid_preview_work() (&grid_work.draw)
#define format_emulator_name(type,file) "Nintendo Famicom (NES)"
#define FAVORITES_COUNT 2048
#define HISTORY_COUNT 64
#define LIBRARIES_MAX 8
#define LIBRARY_ITEMS_MAX 1024
#ifndef HISTORY_TAB_ID
#define HISTORY_TAB_ID (-1)
#endif
typedef int bookkeeping_item_t;
#define find_group(i) 0
static int fav_indices[4]={0,1,2,3};
static void grid_display_title(int i,char *text,int n) {
    const char *names[]={"Mario Kart 64","Mario Party","Mario Tennis","Paper Mario"};
    snprintf(text,n,"%s",names[i]);
}
static const char *find_title(int gi,char *text,int n) {
    grid_display_title(fav_indices[gi],text,n);return text;
}
#include "preview150.inc"
static void load_raw(surface_t *s,const char *name) {
    char f[900];snprintf(f,sizeof(f),"%s/%s.raw",getenv("SHELF_DIR"),name);
    FILE *p=fopen(f,"rb"); assert(p);
    assert(fread(&s->width,4,1,p)==1 && fread(&s->height,4,1,p)==1);
    int area=s->width*s->height;assert(area>0 && area<=40000);
    s->fmt=42; s->buffer=malloc(area*2);
    assert(fread(s->buffer,2,area,p)==(size_t)area);
    fclose(p);
}
static void more_views(const char *out) {
    /* Exercise the cartridge paragraph builder using both actual fonts. */
    {
        menu_t probe={0};
        char text[3072]={0};
        while(strlen(text)<2690)strcat(text,"Texto largo con región, acción y ñ. ");
        for(int pass=0;pass<2;pass++) {
            probe.actions.go_down=!pass;probe.actions.go_up=pass;
            for(int i=0;i<350;i++)synopsis(&probe,text,305,156,246,170);
            assert(desc_parts==4 && desc_part==(pass?0:3));
        }
        assert(!desc_y);
        desc_parts=0;
        memset(rgb,0,sizeof(rgb));
        puts("Long synopsis: four UTF-8 parts, down to last and back to top OK.");
    }
    if(!getenv("LNR_ES_SHOTS")) return;
    ui_spanish=true; ram_profile=4;players=2;states=6;libs=1;
    strcpy(lib[0].name,"Mis juegos");
    entry_t data_list[]={
        {"media",ENTRY_TYPE_DIR,0},{"Aventura.nes",ENTRY_TYPE_EMULATOR,65536},
        {"Demo.nes",ENTRY_TYPE_EMULATOR,131072},{"Luna.nes",ENTRY_TYPE_EMULATOR,262144},
        {"Nebulosa.nes",ENTRY_TYPE_EMULATOR,131072},{"Orbit.nes",ENTRY_TYPE_EMULATOR,65536},
        {"gamelist.xml",ENTRY_TYPE_TEXT,52499}};
    menu_t m={.current_time=1767225600+67500,.settings={.show_clock=true,.margin_x=32,.margin_y=24,
        .show_hardware=true,.show_audio=true,.soundfx_enabled=true,.show_file_size=true},
        .browser={data_list,data_list+2,7,2,"/roms/nes/"}};
    shelf_configure(&m.settings);
    memset(&preview,0,sizeof(preview));preview.index=2;
    load_raw(&preview.image,"preview");
    draw_file_popup(&m);
    check(out,0,9);free(preview.image.buffer);
    load_raw(&preview.image,"wheel-preview");
    draw_file_popup(&m);
    check(out,0,21);free(preview.image.buffer);
    es_view_t v={.name="Demo & LNR",.genre="Aventura",.developer="LaNaveRETRO",.date="19900503",.players="1-2",
        .description="Una aventura de ejemplo para probar Portada, Mix2 y Wheel. El nombre del archivo se conserva en el pie."};
    media=&v;
    for(int i=0;i<3;i++) {
        load_raw(&v.art,i==2?"wheel":i?"mix":"front");
        emu_card(&m);check(out,0,i==2?20:10+i);
        free(v.art.buffer);
    }
    media=NULL;
    emu_card(&m);check(out,0,12);
    strcpy(search.text,"MAR");search.total=search.checked=fav_count=4;search.matches=4;search.hit[0]=15;search.row=1;search.results=true;
    ui_components_box_draw(0,0,640,480,RGBA32(0,0,0,255));
    ui_components_box_draw(45,37,595,404,shelf->panel);
    ui_components_box_draw(45,37,595,73,shelf->active);
    pick_text(55,STL_YELLOW,"Buscar juego");
    find_draw();check(out,0,13);
    /* The same Files renderer, first at a pinned anchor, then at root,
       including dot-prefixed entries with the visibility setting changed. */
    m.settings.folders=(folder_tabs_t){.count=1,.path={"/ROMS"}};
    folder_tabs_refresh(&m.settings.folders,false);
    entry_t systems[]={{"gameboy",ENTRY_TYPE_DIR,0},{"nes",ENTRY_TYPE_DIR,0},{"snes",ENTRY_TYPE_DIR,0}};
    memset(&preview,0,sizeof(preview));preview.index=-1;
    m.browser=(typeof(m.browser)){.list=systems,.entry=systems+1,.entries=3,.selected=1,
                                    .directory="/ROMS",.folder_slot=1};
    draw_file_popup(&m);check(out,0,15);
    entry_t root[]={{".BAK",ENTRY_TYPE_DIR,0},{"ROMS",ENTRY_TYPE_DIR,0},{"Tools",ENTRY_TYPE_DIR,0}};
    m.browser=(typeof(m.browser)){.list=root+1,.entry=root+1,.entries=2,.directory="/"};
    draw_file_popup(&m);check(out,0,16);
    entry_t dot[]={{".BAK",ENTRY_TYPE_DIR,0},{"media",ENTRY_TYPE_DIR,0},
                   {".config.txt",ENTRY_TYPE_TEXT,160},{"gamelist.xml",ENTRY_TYPE_TEXT,52499}};
    m.settings.show_protected_entries=true;
    m.browser=(typeof(m.browser)){.list=dot,.entry=dot,.entries=4,.directory="/ROMS/nes",.folder_slot=1};
    draw_file_popup(&m);check(out,0,17);
    m.settings.show_protected_entries=false;
    dot[2]=dot[3];m.browser.list=m.browser.entry=dot+1;m.browser.entries=2;
    draw_file_popup(&m);check(out,0,18);
    m.browser=(typeof(m.browser)){.directory="/ROMS",.folder_slot=1,.folder_missing=true,.selected=-1};
    draw_file_popup(&m);check(out,0,19);
    m.settings.folders=(folder_tabs_t){0};
    libs=0; states=6; players=2;
    testing_fit=true;
    for(int t=0;t<4;t++) for(int lang=0;lang<2;lang++) for(int mb=4;mb<=8;mb+=4){
        ui_spanish=lang; ram_profile=mb; m.settings.theme=t;
        m.settings.margin_x=32; m.settings.margin_y=24;
        m.settings.show_fps=false; m.settings.show_clock=true;
        shelf_configure(&m.settings);
        shelf_header(&m,1);
        shelf_library_guide();
        ui_components_actions_bar_buttons_draw(UI("A: Open Files","A: Abrir Archivos"),NULL,NULL,NULL,UI("Z: Browse","Z: Explorar"));
        check(out,t,lang?22:23);
    }
    testing_fit=false;
}
