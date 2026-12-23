/* SC64SS loads on demand while DragonFS still refers to the menu.
 * Keep the module live up to boot because the boot parameters point into it. */
#include "menu/session.h"
#include <libcart/cart.h>
#include <dlfcn.h>
#include <malloc.h>
static void *session_open(void){
    if(cart_type!=CART_SC || !is_memory_expanded())return NULL;
    void *volatile guard=memalign(16, 768*1024);
    if(!guard)return NULL;
    free(guard);
    return dlopen("rom:/lnr_ss.dso", RTLD_NOW|RTLD_LOCAL);
}
void lnr_finalize_shots(menu_t *menu){
    if(cart_type!=CART_SC || !menu->storage_prefix || strcmp(menu->storage_prefix,"sd:/"))return;
    FILE *f=fopen("sd:/screenshots-lnr/pending.bin","rb");
    if(!f)return;
    uint32_t hdr[4];
    bool has=fread(hdr,1,sizeof(hdr),f)==sizeof(hdr) && hdr[3];
    fclose(f);
    if(!has)return;
    void *mod=session_open();
    if(!mod)return;
    void (*finish)(const char *)=dlsym(mod,"sc64ss_shots_finish");
    if(finish)finish(menu->storage_prefix);
    dlclose(mod);
}
static bool sx_screen, sx_direct, sx_error, state_progress;
static int sx_row;
static int sharp_launch;
static char sx_error_message[176];
static const unsigned sx_fields[]={SX_STATES,SX_PAK,SX_SHOT,SX_SLOW,SX_KEYS,SX_SPARE,SX_DIRECT};
#define SX_ROWS 7
static void sx_open(menu_t *menu,void *arg){
    (void)menu;(void)arg;
    sx_screen=true;sx_row=0;sx_error=false;
}
static void sx_input(menu_t *menu){
    if(menu->actions.back || menu->actions.options){
        sx_screen=false;
        if(sx_direct){sx_direct=false;leave_view(menu);}
        return;
    }
    int d=menu->actions.go_down-menu->actions.go_up;
    if(d){
        sx_row=(sx_row+SX_ROWS+d)%SX_ROWS;sx_error=false;
        sound_play_effect(SFX_CURSOR);return;
    }
    if(!menu->actions.enter&&!menu->actions.go_left&&!menu->actions.go_right)return;
    if(!is_memory_expanded()||cart_type!=CART_SC) return;
    rom_info_t *r=&menu->load.rom_info;
    unsigned field=sx_fields[sx_row],opt=r->settings.session;
    int count=menu->actions.go_left?(field==SX_PAK?4:field==SX_SPARE?3:1):1;
    while(count--)opt=sx_cycle(opt,field);
    if(field==SX_SLOW&&(opt&SX_SLOW))opt|=SX_STATES;
    if(field==SX_STATES&&!(opt&SX_STATES))opt&=~SX_SLOW;
    sx_error=rom_session_save(menu->load.rom_path,r,opt)!=ROM_OK;
    sound_play_effect(sx_error?SFX_ERROR:SFX_SETTING);
}
static void sx_draw(menu_t *menu){
    const unsigned opt=menu->load.rom_info.settings.session;
    const bool ready=is_memory_expanded()&&cart_type==CART_SC;
    const char *names[]={
        UI("Save states","Guardado instantáneo"),
        "Controller Pak virtual",
        UI("PNG screenshot","Capturas PNG"),
        UI("Slow motion / step","Cámara lenta y avance"),
        UI("Hotkeys","Atajos del mando"),
        UI("Spare slots","Ranuras de reserva"),
        UI("64 MB ROMs / flash","ROM de 64 MB / flash")};
    const char *tips[]={
        UI("First launch allocates 8 MB per slot.","El primer inicio reserva 8 MB por ranura."),
        UI("Remove the physical Pak on that port.","Retira el Controller Pak físico de ese puerto."),
        UI("L + R + Z. Finish saving at next boot.","L + R + Z. Se procesa al volver al menú."),
        UI("Uses game RAM. Disable if unstable.","Usa RAM del juego. Desactiva si falla."),
        opt&SX_KEYS?UI("L+R+C up/down. Panel with L+Z+START.","L+R+C arriba/abajo. Panel con L+Z+START."):
        UI("L+R+Up/Down. Panel with R+Z+START.","L+R+Arriba/Abajo. Panel con R+Z+START."),
        UI("Keep enough free space on the card.","Deja espacio libre en la tarjeta."),
        UI("Writes to cart flash. No virtual Pak.","Escribe en la flash. Sin Pak virtual.")};
    const char *on=UI("On","Sí"),*off=UI("Off","No");
    char port[24],spare[32];
    snprintf(port,sizeof(port),UI("Port %d","Puerto %d"),sx_port(opt));
    snprintf(spare,sizeof(spare),"%d  /  ~%d MB",sx_spare(opt),8*sx_spare(opt));
    const char *values[]={opt&SX_STATES?on:off,sx_port(opt)?port:off,opt&SX_SHOT?on:off,
        opt&SX_SLOW?on:off,opt&SX_KEYS?UI("Alternate","Alternativos"):UI("Standard","Clásicos"),spare,opt&SX_DIRECT?on:off};
    ui_components_box_draw(42,43,598,438,RGBA32(8,16,30,254));
    ui_components_box_draw(42,43,598,47,RGBA32(66,196,241,255));
    shelf_label(62,72,320,ALIGN_LEFT,ready?STL_BLUE:STL_GRAY,SX_LABEL);
    shelf_label(386,72,188,ALIGN_RIGHT,ready?STL_YELLOW:STL_GRAY,
        ready?"SC64SS   /   8 MB":UI("Read only","Solo consulta"));
    for(int i=0;i<SX_ROWS;i++){
        int y=110+i*34;
        ui_components_box_draw(56,y-15,584,y+15,i==sx_row?RGBA32(26,69,106,255):RGBA32(17,30,50,255));
        if(i==sx_row)ui_components_box_draw(56,y-15,60,y+15,RGBA32(255,215,59,255));
        shelf_label(71,y,310,ALIGN_LEFT,!ready?STL_GRAY:i==sx_row?STL_YELLOW:STL_DEFAULT,names[i]);
        shelf_label(382,y,186,ALIGN_RIGHT,!ready?STL_GRAY:i==sx_row?STL_YELLOW:STL_BLUE,values[i]);
    }
    shelf_label(57,356,526,ALIGN_CENTER,sx_error?STL_ORANGE:STL_DEFAULT,
        sx_error?UI("Could not save setting.","No se pudo guardar el ajuste."):tips[sx_row]);
    if(!ready) {
        shelf_label(57,383,526,ALIGN_CENTER,STL_ORANGE,
            !is_memory_expanded()?SX_LOCKED:UI("SummerCart64 required","Se necesita un SummerCart64"));
        shelf_label(57,416,526,ALIGN_CENTER,STL_GRAY,UI("B   Back","B   Volver"));
        return;
    }
    if(!(opt&SX_STATES))
        shelf_label(57,383,526,ALIGN_CENTER,STL_BLUE,
            UI("Enable Save states for the IGR menu.","Activa Guardado instantáneo para usar el menú IGR."));
    else shelf_label(57,383,526,ALIGN_CENTER,STL_GREEN,opt&SX_KEYS?
        UI("IGR menu    L + Z + START","Menú IGR    L + Z + START"):
        UI("IGR menu    R + Z + START","Menú IGR    R + Z + START"));
    shelf_label(57,416,526,ALIGN_CENTER,STL_GRAY,UI("A   Change      B   Back","A   Cambiar      B   Volver"));
}
