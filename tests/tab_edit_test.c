#include <stdio.h>
#include <assert.h>
#include "folder_tabs.h"
enum {SFX_SETTING,SFX_CURSOR,SFX_ENTER,SFX_EXIT,MENU_MODE_GAMES_GRID,MENU_MODE_BROWSER,FR_OK};
typedef struct { bool go_up,go_down,go_left,go_right,enter,back,tab_prev,settings,options; } buttons_t;
typedef struct {char *name;} entry_t;
typedef char path_t;
typedef struct {
    int settings, error_return_mode;
    buttons_t actions;
    struct {entry_t *entry; path_t *directory; bool valid;} browser;
} menu_t;
typedef struct {const char *name;} library_t;
static library_t lib={"Pokémon ね"};
static library_t *library_get(int i){return i==2 ? &lib : NULL;}
static const char *library_title(library_t *l){return l->name;}
static bool fail;
static char saved[TAB_NAME_BYTES];
static int calls,errors;
static bool library_rename_tab(int i,const char *label){
    assert(i==2 && strlen(label)<sizeof(saved));
    ++calls; if(fail)return false; strcpy(saved,label);return true;
}
static bool settings_folder_alias(int *s,int i,const char *label){
    assert(s && i==4);return library_rename_tab(2,label);
}
static void sound_play_effect(int n){(void)n;}
static void menu_show_error(menu_t *m,const char *msg){assert(m && msg);++errors;}
#define UI(en,es) es
static path_t *path_clone_push(path_t *p,const char *s){(void)p;(void)s;abort();}
#define path_get(s) (s)
#define file_exists(p) (abort(),false)
#define f_rename(p,q) (abort(),1)
#define view_grid_files_changed(m) ((void)(m),abort())
#define f_mkdir(p) (abort(),1)
#define path_free(p) ((void)(p),abort())
#define reload_directory(m) (abort(),false)
#define FAVORITES_COUNT 2048
#define gm_name_casecmp strcasecmp
#include "../src/menu/az_nav.h"
static az_index_t grid_az;
typedef struct {int number;char sort_initial;} bookkeeping_item_t;
#include "tab.inc"
#define PRESS(k) do { m.actions=(buttons_t){.k=true}; kb_process(&m); } while(0)
int main(void){
    menu_t m={0};entry_t fake={"untouched"};m.browser.entry=&fake;
    view_edit_library_title(&m,2);assert(view_library_editor_active());
    PRESS(back);assert(!strcmp(kb_text,"Pokémon "));
    PRESS(tab_prev);assert(!kb_len);
    PRESS(enter);PRESS(options);assert(!kb_mode && !calls);
    view_edit_library_title(&m,2);
    PRESS(settings);assert(!kb_mode && !calls);
    view_edit_library_title(&m,2);
    PRESS(tab_prev);kb_insert(' ');kb_insert('A');kb_insert(' ');PRESS(settings);
    assert(!strcmp(saved,"A") && calls==1);
    kb_open_tab(KB_FOLDER_TAB,4,"Mega Drive");
    PRESS(tab_prev);PRESS(settings);
    assert(!*saved && calls==2 && !kb_mode);
    kb_open_tab(KB_FOLDER_TAB,4,"012345678901234567890123456789ñ");
    assert(kb_len==30);for(int i=0;i<42;i++) PRESS(enter);
    assert(kb_len==31);PRESS(settings);assert(strlen(saved)==31);
    fail=true;
    for(int k=0;k<2;k++){
        if(k)kb_open_tab(KB_FOLDER_TAB,4,"MD");else view_edit_library_title(&m,2);
        PRESS(back);PRESS(settings);
        assert(!kb_mode && errors==k+1 && strlen(saved)==31);
        assert(m.error_return_mode==(k?MENU_MODE_BROWSER:MENU_MODE_GAMES_GRID));
    }
    kb_open(&m,1);PRESS(tab_prev);assert(!strcmp(kb_text,"untouched"));PRESS(options);
    assert(calls==5 && !kb_mode);
    puts("Tab editor: UTF-8, max length, cancel, trim, reset, no-op, failures, no filesystem calls OK.");
    static gm_sort_ent_t gm_sort_ents[FAVORITES_COUNT];
    static struct {bookkeeping_item_t favorite_items[FAVORITES_COUNT];} book;
    typeof(book) *bk=&book;
    for(int step=1;step<=11;step++){
        bool seen[FAVORITES_COUNT]={0};
        for(int i=0;i<FAVORITES_COUNT;i++){
            int n=(i*787+step)%FAVORITES_COUNT;
            bk->favorite_items[i].number=n;
            gm_sort_ents[i]=(gm_sort_ent_t){.idx=i,.empty=n%step==0};
            snprintf(gm_sort_ents[i].key,48,"T%04d",n);
        }
        grid_az.ready=true;
#include "reorder.inc"
        assert(!grid_az.ready);
        for(int i=0;i<FAVORITES_COUNT;i++){
            int n=bk->favorite_items[i].number;
            assert(n>=0 && n<FAVORITES_COUNT && !seen[n]);seen[n]=true;
            assert(gm_sort_ents[i].empty==(n%step==0));
            if(i)assert(gm_sort_cmp(&gm_sort_ents[i-1],&gm_sort_ents[i])<=0);
            assert(atoi(gm_sort_ents[i].key+1)==n);
        }
    }
    puts("Favorites sort: 11 permutations of 2048 slots with gaps and exact indices OK.");
}
