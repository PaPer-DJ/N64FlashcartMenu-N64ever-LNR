/* SC64SS loads on demand while DragonFS still refers to the menu.
 * Keep the module live up to boot because the boot parameters point into it. */
#include "menu/session.h"
#include "../lnr_paths.h"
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
static bool lnr_pending(const char *path) {
    FILE *f=fopen(path,"rb");
    if(!f)return false;
    uint32_t hdr[4];
    bool has=fread(hdr,1,sizeof(hdr),f)==sizeof(hdr) && hdr[3];
    fclose(f);
    return has;
}
void lnr_finalize_shots(menu_t *menu){
    if(cart_type!=CART_SC || !menu->storage_prefix || strcmp(menu->storage_prefix,"sd:/"))return;
    if(!lnr_pending("sd:" LNR_SHOTS "/pending.bin") && !lnr_pending("sd:" OLD_SHOTS "/pending.bin"))return;
    void *mod=session_open();
    if(!mod)return;
    void (*finish)(const char *)=dlsym(mod,"sc64ss_shots_finish");
    if(finish)finish(menu->storage_prefix);
    dlclose(mod);
}
#include <fatfs/ff.h>
#include <miniz.h>
#include "../state_id.h"
#include "../slot_trim.h"
unsigned lnr_trim_current(const char *title,uint64_t id) {
    return trim_reserves(title,id);
}
/* The last launch is the only candidate. This never scans the ROM set,
   legacy or staging folders and never runs on a frame or in-game. */
void lnr_trim_last_game(menu_t *menu) {
    if(cart_type!=CART_SC || !menu->storage_prefix || strcmp(menu->storage_prefix,"sd:/"))return;
    bookkeeping_item_t *item=&menu->bookkeeping.history_items[0];
    if(item->bookkeeping_type!=BOOKKEEPING_TYPE_ROM || !item->primary_path)return;
    rom_info_t info={0};
    if(rom_info_load_quick(item->primary_path,&info)!=ROM_OK)return;
    uint64_t id=info.check_code;
    if(!id)id=state_content_id(item->primary_path,view_grid_idle_scratch());
    trim_reserves(info.title,id);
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
        UI("Virtual memory (Controller Pak)","Memoria virtual (Controller Pak)"),
        UI("PNG screenshot","Capturas PNG"),
        UI("Slow motion / step","Cámara lenta y avance"),
        UI("Hotkeys","Atajos del mando"),
        UI("Initial slots","Ranuras iniciales"),
        UI("64 MB ROMs / flash","ROM de 64 MB / flash")};
    const char *tips[]={
        UI("For this game. Each slot takes 8 MB.","Solo para este juego. Cada ranura ocupa 8 MB."),
        UI("32 KB per game. Use the game save menu.","32 KB por juego. Guarda desde el propio juego."),
        UI("L + R + Z. Finish saving at next boot.","L + R + Z. Se procesa al volver al menú."),
        UI("Uses game RAM. Disable if unstable.","Usa RAM del juego. Desactiva si falla."),
        opt&SX_KEYS?UI("L+R+C ▼ Save   L+R+C ▲ Load","L+R+C ▼ Guardar   L+R+C ▲ Cargar"):
        UI("L+R+▲ Save   L+R+▼ Load","L+R+▲ Guardar   L+R+▼ Cargar"),
        UI("When full, +2 at restart if space.","Al llenarlas, +2 al reiniciar si caben."),
        UI("Writes to cart flash. No virtual Pak.","Escribe en la flash. Sin Pak virtual.")};
    const char *on=UI("On","Sí"),*off=UI("Off","No");
    char port[24],spare[32];
    snprintf(port,sizeof(port),"P%d",sx_port(opt));
    snprintf(spare,sizeof(spare),"%d  /  ~%d MB",sx_spare(opt),8*sx_spare(opt));
    const char *values[]={opt&SX_STATES?on:off,sx_port(opt)?port:off,opt&SX_SHOT?on:off,
        opt&SX_SLOW?on:off,opt&SX_KEYS?UI("Alternate","Alternativos"):UI("Standard","Clásicos"),spare,opt&SX_DIRECT?on:off};
    ui_components_dialog_draw(556,368);
    ui_components_box_draw(56+ui_offset_x,91+ui_offset_y,584+ui_offset_x,93+ui_offset_y,RGBA32(44,63,92,255));
    shelf_label(62+ui_offset_x,72+ui_offset_y,320,ALIGN_LEFT,ready?STL_BLUE:STL_GRAY,SX_LABEL);
    shelf_label(386+ui_offset_x,72+ui_offset_y,188,ALIGN_RIGHT,ready?STL_YELLOW:STL_GRAY,
        ready?"SC64SS   /   8 MB":UI("Read only","Solo consulta"));
    for(int i=0;i<SX_ROWS;i++){
        int y=110+i*32;
        ui_components_box_draw(56+ui_offset_x,y-15+ui_offset_y,584+ui_offset_x,y+15+ui_offset_y,i==sx_row?RGBA32(23,66,142,255):RGBA32(17,30,50,255));
        if(i==sx_row)ui_components_box_draw(56+ui_offset_x,y-15+ui_offset_y,60+ui_offset_x,y+15+ui_offset_y,RGBA32(255,222,72,255));
        shelf_label(71+ui_offset_x,y+ui_offset_y,310,ALIGN_LEFT,!ready?STL_GRAY:i==sx_row?STL_YELLOW:STL_DEFAULT,names[i]);
        shelf_label(382+ui_offset_x,y+ui_offset_y,186,ALIGN_RIGHT,!ready?STL_GRAY:i==sx_row?STL_YELLOW:STL_BLUE,values[i]);
    }
    ui_components_box_draw(56+ui_offset_x,324+ui_offset_y,584+ui_offset_x,409+ui_offset_y,RGBA32(15,35,57,255));
    shelf_label(57+ui_offset_x,342+ui_offset_y,526,ALIGN_CENTER,sx_error?STL_ORANGE:STL_DEFAULT,
        sx_error?UI("Could not save setting.","No se pudo guardar el ajuste."):tips[sx_row]);
    if(!ready) {
        shelf_label(57+ui_offset_x,368+ui_offset_y,526,ALIGN_CENTER,STL_ORANGE,
            !is_memory_expanded()?SX_LOCKED:UI("SummerCart64 required","Se necesita un SummerCart64"));
        ui_components_actions_bar_buttons_draw(NULL,UI("B: Back","B: Volver"),NULL,NULL,UI("Z: Close","Z: Cerrar"));
        return;
    }
    if(sx_row==1) {
        const int n=sx_port(opt);
        const char *status=UI("Off. Physical accessories stay active.","Desactivada. Se usan los accesorios físicos.");
        unsigned color=STL_ORANGE;
        if(!n)color=STL_GRAY;
        else if(!joypad_is_connected(n-1)) status=UI("No controller. Choose another port.","Sin mando. Elige otro puerto.");
        else if(joypad_get_style(n-1)!=JOYPAD_STYLE_N64)status=UI("Select an N64 controller.","Elige un mando de N64.");
        else switch(joypad_get_accessory_type(n-1)){
            case JOYPAD_ACCESSORY_TYPE_NONE:
                status=UI("Free port. IGR can move or eject the Pak.","Puerto libre. Puedes cambiarlo en el IGR.");color=STL_GREEN;break;
            case JOYPAD_ACCESSORY_TYPE_RUMBLE_PAK:
                status=UI("Rumble disabled on this port while in use.","Sin vibración aquí mientras lo uses.");break;
            case JOYPAD_ACCESSORY_TYPE_CONTROLLER_PAK:
                status=UI("Physical Pak. Choose another port.","Pak físico. Elige otro puerto.");break;
            default:status=UI("Accessory in use. Choose another port.","Accesorio ocupado. Elige otro puerto.");break;
        }
        shelf_label(57+ui_offset_x,368+ui_offset_y,526,ALIGN_CENTER,color,status);
        shelf_label(57+ui_offset_x,394+ui_offset_y,526,ALIGN_CENTER,STL_BLUE,
            UI("The game must support the selected port.","El juego debe admitir ese puerto."));
    } else if(sx_row==2) {
        char msg[72];
        snprintf(msg,sizeof(msg),UI("Shared SD buffer up to %u MB","Reserva común en la SD de hasta %u MB"),lnr_shot_mib(menu->settings.shot_mib));
        shelf_label(57+ui_offset_x,368+ui_offset_y,526,ALIGN_CENTER,STL_GREEN,msg);
        shelf_label(57+ui_offset_x,394+ui_offset_y,526,ALIGN_CENTER,STL_BLUE,
            UI("Adjust under Settings / System.","Cámbiala en Ajustes / Sistema."));
    } else {
    if(!(opt&SX_STATES))
        shelf_label(57+ui_offset_x,368+ui_offset_y,526,ALIGN_CENTER,STL_BLUE,
            UI("Enable Save states for the IGR menu.","Activa Guardado instantáneo para usar el menú IGR."));
    else shelf_label(57+ui_offset_x,368+ui_offset_y,526,ALIGN_CENTER,STL_GREEN,opt&SX_KEYS?
        UI("IGR menu    L + Z + START","Menú IGR    L + Z + START"):
        UI("IGR menu    R + Z + START","Menú IGR    R + Z + START"));
    if(opt&SX_STATES) shelf_label(57+ui_offset_x,394+ui_offset_y,526,ALIGN_CENTER,STL_BLUE,
        UI("Exit prompt    Z+START+C down","Confirmar salida    Z+START+C abajo"));
    }
    ui_components_actions_bar_buttons_draw(UI("A: Change","A: Cambiar"),UI("B: Back","B: Volver"),NULL,NULL,UI("Z: Close","Z: Cerrar"));
}
