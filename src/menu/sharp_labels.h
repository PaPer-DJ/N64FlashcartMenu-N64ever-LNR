#ifndef LNR_SHARP_LABELS_H
#define LNR_SHARP_LABELS_H
#include "sharpness.h"
#include "ui_language.h"
static inline const char *sharp_label(int profile,int value) {
    if(profile==SHARP_4M) return UI("Needs 8 MB","Requiere 8 MB");
    if(profile==SHARP_MANUAL) return UI("Manual codes","Trucos activos");
    if(profile<0) return UI("No profile","Sin perfil");
    if(value==SHARP_INHERIT) return UI("Global","General");
    if(value==SHARP_ENHANCED) return UI("Enhanced","Mejorada");
    if(value==SHARP_MAXIMUM) return UI("Maximum","Máxima");
    return "Original";
}
static inline const char *sharp_hint(int profile,int value) {
    if(profile==SHARP_4M) return UI("Datel needs an Expansion Pak.","Datel necesita Expansion Pak. Imagen original.");
    if(profile==SHARP_MANUAL) return UI("Manual codes take priority.","Los trucos y parches tienen prioridad.");
    if(profile<0) return UI("No compatible profile. Original image.","Sin perfil compatible. Imagen original.");
    switch(value) {
        case SHARP_INHERIT: return UI("Uses Screen and theme settings.","Usa la nitidez de Pantalla y tema.");
        case SHARP_ENHANCED: return UI("Reduces antialiasing in supported games.","Reduce el suavizado en juegos compatibles.");
        case SHARP_MAXIMUM: return UI("Also disables dither filtering.","También quita el filtro de tramado.");
        default: return UI("Keeps the original game image.","Conserva la imagen original del juego.");
    }
}
#endif
