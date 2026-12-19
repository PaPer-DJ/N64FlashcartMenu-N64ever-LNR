#ifndef LNR_LOAD_PANEL_H
#define LNR_LOAD_PANEL_H
#include <time.h>
#include <stdio.h>
#include <stdbool.h>

/* Captured once, before the loader takes over the cartridge bus. */
typedef struct {
    char date[72], title[80], caption[32];
    bool connected[4];
    int accessory[4];
} load_panel_t;

static inline void launch_date(load_panel_t *panel,const struct tm *t) {
    static const char *const day_es[]={"Domingo","Lunes","Martes","Miércoles","Jueves","Viernes","Sábado"};
    static const char *const day_en[]={"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"};
    static const char *const month_es[]={"enero","febrero","marzo","abril","mayo","junio","julio","agosto","septiembre","octubre","noviembre","diciembre"};
    static const char *const month_en[]={"January","February","March","April","May","June","July","August","September","October","November","December"};
    panel->date[0]=0;
    if(!t || t->tm_year<96 || t->tm_year>199 || (unsigned)t->tm_mon>11 ||
       (unsigned)t->tm_wday>6 || t->tm_mday<1 || t->tm_mday>31) return;
    if(ui_spanish) snprintf(panel->date,sizeof(panel->date),"%s, %d de %s de %d",
        day_es[t->tm_wday],t->tm_mday,month_es[t->tm_mon],1900+t->tm_year);
    else snprintf(panel->date,sizeof(panel->date),"%s, %s %d, %d",
        day_en[t->tm_wday],month_en[t->tm_mon],t->tm_mday,1900+t->tm_year);
}

static inline const char *launch_accessory(bool connected,int type) {
    if(!connected) return UI("Disconnected","Sin conectar");
    switch(type) {
        case JOYPAD_ACCESSORY_TYPE_NONE: return UI("No accessory","Sin accesorio");
        case JOYPAD_ACCESSORY_TYPE_RUMBLE_PAK: return "Rumble Pak";
        case JOYPAD_ACCESSORY_TYPE_CONTROLLER_PAK: return "Controller Pak";
        case JOYPAD_ACCESSORY_TYPE_TRANSFER_PAK: return "Transfer Pak";
        case JOYPAD_ACCESSORY_TYPE_BIO_SENSOR: return UI("BIO Sensor","Sensor BIO");
        case JOYPAD_ACCESSORY_TYPE_SNAP_STATION: return "Snap Station";
        default: return UI("Unknown accessory","Desconocido");
    }
}
#endif
