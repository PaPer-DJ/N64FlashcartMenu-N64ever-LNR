#include "menu/ui_language.h"
#include "../cart_load.h"
#include "boot/boot.h"
#include "utils/fs.h"
#include "../sound.h"
#include "views.h"
#include "hub.h"
#include "../es_media.h"
#include "../ui_components/shelf.h"
static const es_view_t *media;
static int desc_y,desc_part,desc_parts;



static const char *emu_nes_rom_extensions[] = { "nes", NULL };
static const char *emu_snes_rom_extensions[] = { "sfc", "smc", NULL };
static const char *emu_gameboy_rom_extensions[] = { "gb", NULL };
static const char *emu_gameboy_color_rom_extensions[] = { "gbc", NULL };
static const char *emu_sega_8bit_rom_extensions[] = { "sms", "gg", "sg", NULL };
static const char *emu_fairchild_channelf_rom_extensions[] = { "chf", NULL };

static cart_load_emu_type_t emu_type;

static const char *format_emulator_name (cart_load_emu_type_t emulator_info,const char *name) {
    switch (emulator_info) {
        case CART_LOAD_EMU_TYPE_NES:
            return "Nintendo Famicom (NES)";
        case CART_LOAD_EMU_TYPE_SNES:
            return "Nintendo Super Famicom (SNES)";
        case CART_LOAD_EMU_TYPE_GAMEBOY:
            return "Nintendo GAMEBOY";
        case CART_LOAD_EMU_TYPE_GAMEBOY_COLOR:
            return "Nintendo GAMEBOY Color";
        case CART_LOAD_EMU_TYPE_SEGA_GENERIC_8BIT:
            return file_has_extensions((char*)name,(const char*[]){"gg",NULL})?"SEGA Game Gear":
                   file_has_extensions((char*)name,(const char*[]){"sg",NULL})?"SEGA SG-1000":"SEGA Master System";
        case CART_LOAD_EMU_TYPE_FAIRCHILD_CHANNELF:
            return "Fairchild Channel F";
        case CART_LOAD_EMU_TYPE_SINCLAIR_ZXSPECTRUM: return "ZX Spectrum";
        case CART_LOAD_EMU_TYPE_MICROSOFT_MSX: return "MSX";
        case CART_LOAD_EMU_TYPE_DEV: return UI("Development","Desarrollo");
        default:
            return UI("Unknown", "Desconocido");
    }
}


static void process (menu_t *menu) {
    if (menu->actions.enter || menu->actions.settings) {
        menu->load_pending.emulator_file = true;
    } else if (menu->actions.back) {
        sound_play_effect(SFX_EXIT);
        menu->next_mode = MENU_MODE_BROWSER;
    }
}

static void synopsis(menu_t *m,const char *desc,int x,int y,int w,int h) {
    enum { OFFSET=ES_ART_BYTES };
    _Static_assert(OFFSET+sizeof(rdpq_paragraph_t)+901*sizeof(rdpq_paragraph_char_t)<=sizeof(cover_work_t),"description lane");
    rdpq_paragraph_t *p=(void*)((uint8_t*)view_grid_preview_work()+OFFSET);
    /* Keep signed 12-bit Y coordinates and the original paragraph budget.
     * Split long UTF-8 descriptions on word boundaries, without dropping text. */
    int len=strlen(desc),cut[8]={0};
    desc_parts=0;
    for(int pos=0;pos<len && desc_parts<7;) {
        int end=pos+800;
        if(end>=len)end=len;
        else {
            while(end>pos+640 && desc[end]!=' ')end--;
            if(end==pos+640) {
                end=pos+800;
                while(end>pos && (desc[end]&0xc0)==0x80)end--;
            } else end++;
        }
        cut[++desc_parts]=pos=end;
    }
    if(!desc_parts)return;
    if(desc_part>=desc_parts)desc_part=desc_y=0;
    int dy=m->actions.go_down?20:m->actions.go_up?-20:0,limit;
    for(;;) {
        p->flags=0; p->capacity=900;
        rdpq_paragraph_builder_begin(&(rdpq_textparms_t){.width=w,.height=2000,.wrap=WRAP_WORD},FNT_DEFAULT,p);
        rdpq_paragraph_builder_span(desc+cut[desc_part],cut[desc_part+1]-cut[desc_part]);
        p=rdpq_paragraph_builder_end();
        limit=p->bbox.y1-p->bbox.y0-h;
        if(limit<0)limit=0;
        if(dy>0 && desc_y>=limit && desc_part+1<desc_parts) {
            desc_part++; desc_y=dy=0;continue;
        }
        if(dy<0 && !desc_y && desc_part) {
            desc_part--;desc_y=2000;dy=0;continue;
        }
        desc_y+=dy;
        if(desc_y>limit)desc_y=limit;
        if(desc_y<0)desc_y=0;
        break;
    }
    if(!p->nchars) return;
    int count=0;
    for(int i=0;i<p->nchars;i++) {
        rdpq_paragraph_char_t c=p->chars[i];
        c.y-=desc_y;
        if(c.y-p->bbox.y0>=0 && c.y-p->bbox.y0<h) p->chars[count++]=c;
    }
    p->nchars=count; p->chars[count].sort_key=0;
    rdpq_set_scissor(x,y,x+w,y+h);
    if(count) rdpq_paragraph_render(p,x,y-p->bbox.y0);
    rdpq_set_scissor(0,0,DISPLAY_WIDTH,DISPLAY_HEIGHT);
    if(limit>0) {
        int pos=y+(h-18)*desc_y/limit;
        ui_components_box_draw(x+w+4,y,x+w+7,y+h,shelf->edge);
        ui_components_box_draw(x+w+4,pos,x+w+7,pos+18,shelf->accent);
    }
}
static void emu_card(menu_t *menu) {
    char name[192],line[224];
    const es_view_t *v=media;
    const char *file=menu->browser.entry->name;
    hub_literal(name,sizeof(name),file);
    int l=VISIBLE_AREA_X0+9,r=VISIBLE_AREA_X1-9,t=VISIBLE_AREA_Y0+9,b=VISIBLE_AREA_Y1-57;
    int x=l+280,w=r-x-19;
    ui_components_box_draw(l,t,r,b,shelf->panel);
    ui_components_box_draw(l,t,r,t+40,shelf->active);
    shelf_icon(GL_HANDHELD,l+14,t+12,shelf->accent);
    snprintf(line,sizeof(line),UI("Launch emulator  /  %s","Iniciar emulador  /  %s"),format_emulator_name(emu_type,file));
    shelf_label(l+40,t+20,r-l-52,ALIGN_LEFT,STL_YELLOW,line);
    int ah=b-t-96;
    if(v && v->art.buffer) es_art_draw(&v->art,l+10,t+49,254,ah);
    else {
        shelf_icon(GL_HANDHELD,l+129,t+ah/2+21,shelf->accent);
        shelf_label(l+8,t+ah/2+58,258,ALIGN_CENTER,STL_GRAY,
                    v && v->busy?UI("Reading...","Leyendo..."):UI("Emulated ROM","ROM emulada"));
    }
    shelf_label(x,t+66,w,ALIGN_LEFT,STL_YELLOW,v && v->name && *v->name?v->name:name);
    int yy=t+94;
    if(v && v->name) {
        const char *year=v->date;
        bool valid=strlen(year)>=4 && strspn(year,"0123456789")>=4 && strncmp(year,"0000",4);
        snprintf(line,sizeof(line),"%s%s%.4s",v->developer,*v->developer && valid?"  /  ":"",valid?year:"");
        if(*line) { shelf_label(x,yy,w,ALIGN_LEFT,STL_BLUE,line); yy+=24; }
        snprintf(line,sizeof(line),"%s%s%s%s",v->genre,*v->genre && *v->players?"  /  ":"",
            *v->players?UI("Players  ","Jugadores  "):"",v->players);
        if(*line) { shelf_label(x,yy,w,ALIGN_LEFT,STL_BLUE,line); yy+=24; }
    }
    ui_components_box_draw(x,yy-5,r-12,yy-4,shelf->edge);
    if(v && v->description && *v->description) synopsis(menu,v->description,x,yy+9,w,b-yy-60);
    else shelf_label(x,yy+32,w,ALIGN_LEFT,STL_GRAY,v && v->busy?UI("Reading...","Leyendo..."):UI("No description","Sin sinopsis"));
    ui_components_box_draw(l+12,b-39,r-12,b-38,shelf->edge);
    shelf_icon(GL_DOC,l+14,b-27,shelf->accent);
    shelf_label(l+40,b-19,r-l-54,ALIGN_LEFT,STL_BLUE,name);
    const char *hint=UI("C: Text","C: Texto");
    if(desc_parts>1) {
        snprintf(line,sizeof line,"%s %d/%d",hint,desc_part+1,desc_parts);
        hint=line;
    }
    ui_components_actions_bar_buttons_draw(UI("A: Run","A: Iniciar"),UI("B: Back","B: Volver"),UI("S: Run","S: Iniciar"),
        v && v->description && *v->description?hint:NULL,NULL);
}

static void draw (menu_t *menu, surface_t *d) {
    rdpq_attach(d, NULL);

    ui_components_background_draw();

    if (menu->load_pending.emulator_file) {
        ui_components_loader_draw(0.0f, NULL);
    } else {
        emu_card(menu);
    }

    rdpq_detach_show();
}

static bool creating_save;
static void draw_progress (float progress) {
    surface_t *d = (progress >= 1.0f) ? display_get() : display_try_get();

    if (d) {
        rdpq_attach(d, NULL);

        ui_components_background_draw();

        ui_components_loader_draw(progress, creating_save ? UI("Creating save file","Creando partida") : UI("Loading emulated ROM...", "Cargando ROM emulada..."));

        rdpq_detach_show();
    }
}

static void save_progress(float f) {
    creating_save=true;
    draw_progress(f);
    creating_save=false;
}
static void load (menu_t *menu) {
    cart_load_err_t err = cart_load_emulator(menu, emu_type, draw_progress, save_progress);

    if (err != CART_LOAD_OK) {
        menu_show_error(menu, cart_load_convert_error_message(err));
        return;
    }

    menu->next_mode = MENU_MODE_BOOT;
    menu->boot_params->device_type = BOOT_DEVICE_TYPE_ROM;
    menu->boot_params->tv_type = BOOT_TV_TYPE_PASSTHROUGH;
    menu->boot_params->detect_cic_seed = true;
    menu->boot_params->cheat_list = NULL;
}


void view_load_emulator_init (menu_t *menu) {
    menu->load_pending.emulator_file = false;

    path_t *path = path_clone_push(menu->browser.directory, menu->browser.entry->name);

    if (file_has_extensions(path_get(path), emu_nes_rom_extensions)) {
        emu_type = CART_LOAD_EMU_TYPE_NES;
    } else if (file_has_extensions(path_get(path), emu_snes_rom_extensions)) {
        emu_type = CART_LOAD_EMU_TYPE_SNES;
    } else if (file_has_extensions(path_get(path), emu_gameboy_rom_extensions)) {
        emu_type = CART_LOAD_EMU_TYPE_GAMEBOY;
    } else if (file_has_extensions(path_get(path), emu_gameboy_color_rom_extensions)) {
        emu_type = CART_LOAD_EMU_TYPE_GAMEBOY_COLOR;
    } else if (file_has_extensions(path_get(path), emu_sega_8bit_rom_extensions)) {
        emu_type = CART_LOAD_EMU_TYPE_SEGA_GENERIC_8BIT;
    } else if (file_has_extensions(path_get(path), emu_fairchild_channelf_rom_extensions)) {
        emu_type = CART_LOAD_EMU_TYPE_FAIRCHILD_CHANNELF;
    } else if (file_has_extensions(path_get(path),(const char*[]){"rzx",NULL})) {
        emu_type=CART_LOAD_EMU_TYPE_SINCLAIR_ZXSPECTRUM;
    } else if (file_has_extensions(path_get(path),(const char*[]){"mx1","mx2",NULL})) {
        emu_type=CART_LOAD_EMU_TYPE_MICROSOFT_MSX;
    } else if (file_has_extensions(path_get(path),(const char*[]){"emu",NULL})) {
        emu_type=CART_LOAD_EMU_TYPE_DEV;
    } else {
        menu_show_error(menu, UI("Unsupported ROM", "ROM incompatible"));
    }

    path_free(path);
    media=NULL;
    desc_part=desc_parts=desc_y=0;
    if(menu->next_mode==MENU_MODE_LOAD_EMULATOR)
        es_begin(path_get(menu->browser.directory),menu->browser.entry->name,menu->settings.emu_art,true,view_grid_preview_work());
}

void view_load_emulator_display (menu_t *menu, surface_t *display) {
    process(menu);

    if(!menu->load_pending.emulator_file && menu->next_mode==MENU_MODE_LOAD_EMULATOR) media=es_step();
    draw(menu, display);
    if(menu->load_pending.emulator_file || menu->next_mode!=MENU_MODE_LOAD_EMULATOR) { es_cancel(); es_catalog_pause(); media=NULL; if(es_options&ES_PENDING)es_reset_sources(-1); }

    if (menu->load_pending.emulator_file) {
        menu->load_pending.emulator_file = false;
        view_browser_release_art();
        load(menu);
    }
}
