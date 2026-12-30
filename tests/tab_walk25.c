/* Exercise the exact L/R handler, from every tab, without any disk or
 * gallery functions. The old view is retained until a destination wins. */
#include <assert.h>
#include <stdio.h>
#include "folder_tabs.h"
enum { TAB_WAIT=-2, TAB_KEEP=-3 };
typedef struct {bool tab_next,tab_prev,back,enter,settings,options,go_left,go_right,go_up,go_down;} keys_t;
typedef struct {keys_t actions;struct {folder_tabs_t folders;} settings;} menu_t;
typedef int surface_t;
static int libs,rendered,frames;
static uint32_t ms;
#define library_count() libs
#define get_ticks_ms() ms
#define sound_play_effect(e) ((void)0)
#define rdpq_attach(d,x) ((void)(d))
#define ui_components_background_draw() ((void)0)
#define ui_components_actions_bar_buttons_draw(a,b,c,d,e) ((void)0)
#define rdpq_detach_show() ((void)0)
static void shelf_tab_hint(menu_t *m,int tab,unsigned elapsed) {
    assert(elapsed<500 && tab>=-1 && tab<=files_tab(&m->settings.folders,libs));
    frames++;rendered=tab;
}
#include "views/tab_walk.inc"
int main(void) {
    menu_t m={0};folder_tabs_t *t=&m.settings.folders;
    int sequences=0;
    for(libs=0;libs<=8;libs++)for(int h=0;h<2;h++)for(int n=0;n<=8;n++) {
        t->history=h;t->visible=n;
        for(int i=0;i<n;i++)t->order[i]=n-i;
        int total=files_tab(t,libs)+1+h;
        for(int i=0;i<total;i++)for(int d=-1;d<=1;d+=2) {
            ms=UINT32_MAX-250;
            int origin=tab_logical(t,i),target=origin;
            view_tab_begin(origin);
            for(int j=1;j<total;j++) {
                m.actions=(keys_t){.tab_next=d>0,.tab_prev=d<0,.go_up=true};
                assert(view_tab_tick(&m,NULL)==TAB_WAIT);
                target=tab_logical(t,(i+d*j+total)%total);
                assert(rendered==target && view_tab_pending());
                ms+=499;m.actions=(keys_t){0};
                assert(view_tab_tick(&m,NULL)==TAB_WAIT && rendered==target);
            }
            ms++;assert(view_tab_tick(&m,NULL)==target && !view_tab_pending());
            for(int k=0;k<4;k++) {
                view_tab_begin(origin);m.actions=(keys_t){.tab_next=true};
                assert(view_tab_tick(&m,NULL)==TAB_WAIT);
                m.actions=(keys_t){.tab_prev=k==0,.back=k==1,.enter=k==2,.go_down=k==3};
                assert(view_tab_tick(&m,NULL)==(k<2?TAB_KEEP:tab_logical(t,(i+1)%total)));
                assert(!view_tab_pending());
            }
            sequences++;
        }
    }
    printf("L/R: %d routes, %d preview frames. 499/500 ms, timer restarts and wrap, A, B, reverse, History, 0..8 libraries and 0..8 folders OK.\n",sequences,frames);
}
