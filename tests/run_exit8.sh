#!/usr/bin/env bash
# Enumerate complete controller masks, then exercise the selected state branch used by the loader.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
tr -d '\r' < src/boot/hook/hook.c | sed -n '/^#define EXIT_KEYS/p; /^static uint32_t pad_combo_hide(void)/,/^}/p; /^static void combo_service(void)/,/^}/p' >"$tmp/keys.inc"
sed -n '/^            if (menu->load.resume.slot) {/,/^            }$/p' src/menu/views/session_module.c >"$tmp/select.inc"
sed -n '/^    uint16_t ce_key_save=/p; /^    uint16_t ce_key_panel=/p; /^    if(!ce_states)ce_key_save=/p' src/menu/views/session_module.c >"$tmp/buttons.inc"
cat > "$tmp/main.c" <<'C'
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <assert.h>
#include "menu/resume.h"
#include "menu/session.h"
enum { STATE_OP_SAVE=1,STATE_OP_LOAD,STATE_OP_MENU,STATE_OP_EXIT,SC64SS_STATE_IMAGE_LEN_B=0x800000 };
static uint32_t combo_cnt_save,combo_cnt_menu,combo_cnt_load,combo_cnt_shot,pad_buttons,pad_valid=1,events,shots;
static struct {unsigned combo_save,combo_load,combo_menu,combo_shot,combo_enabled,combo_hold;} hook_cfg;
static void state_queue(unsigned op){events|=1u<<op;}
static void shot_request(void){shots++;}
#include "keys.inc"
static void check_keys(unsigned alt) {
    unsigned opts=alt?SX_KEYS:0,ce_states=1,ce_shots=1;
#include "buttons.inc"
    assert(ce_key_step==0x20 && ce_key_shot==0x2030);
    assert(ce_key_save==(alt?0x34:0x830) && ce_key_load==(alt?0x38:0x430));
    assert(ce_key_panel==(alt?0x3020:0x3010));
    hook_cfg.combo_save=ce_key_save;hook_cfg.combo_load=ce_key_load;
    hook_cfg.combo_menu=ce_key_panel;
    hook_cfg.combo_enabled=1;hook_cfg.combo_shot=ce_key_shot;hook_cfg.combo_hold=4;
    for(unsigned b=0;b<=65535;b++) {
        pad_buttons=0;combo_service();
        pad_buttons=b;events=shots=0;
        for(int i=0;i<3;i++)combo_service();
        assert(!events);
        combo_service();
        assert(!!(events&(1u<<STATE_OP_EXIT))==(b==0x3004));
        if(b==0x3004)assert(!shots && events==(1u<<STATE_OP_EXIT) && pad_combo_hide()==b);
        if(b==hook_cfg.combo_menu)assert(!shots && events==(1u<<STATE_OP_MENU));
        if(b==hook_cfg.combo_load)assert(!shots && events==(1u<<STATE_OP_LOAD));
        if(b==hook_cfg.combo_save)assert(!shots && events==(1u<<STATE_OP_SAVE));
        if(b==hook_cfg.combo_shot)assert(shots==1 && !events);
        if(b==0x1030)assert(!shots&&!events);
        events=0;
        for(int i=0;i<10;i++)combo_service();
        assert(!events);
    }
    pad_buttons=0;combo_service();hook_cfg.combo_menu=0;pad_buttons=0x3004;
    for(int i=0;i<5;i++)combo_service();
    assert(!events&&!pad_combo_hide());
}
static unsigned choose(resume_request_t r,bool borrowed,bool *no_write) {
    struct test {struct {resume_request_t resume;} load;} m={{r}},*menu=&m;
    unsigned cfg[48]={0},resume=0;
    for(int i=0;i<256;i++) {
        uint32_t head[128]={0x53543634u,2,i==0?5u:1u,i==255?0x7c0000:0x800000,
            0x80000000u,1,2,0x261223,[17]=0x180000,[24]=4096,[25]=0x4000,[28]=25,[31]=i+1};
#include "select.inc"
    }
    *no_write=!!(cfg[27]&0x02000000u);
    return resume;
}
int main(void) {
    check_keys(0);check_keys(1);
    bool ro;
    resume_request_t r={1,2,0x261223,0x180000,25,0x800000,0,0};
    assert(choose(r,true,&ro)==1&&!ro);
    r.slot=2;assert(choose(r,true,&ro)==2&&ro);
    r.slot=1;assert(choose(r,true,&ro)==1&&!ro);
    r.slot=256;r.len=0x7c0000;
    assert(!choose(r,true,&ro));
    assert(choose(r,false,&ro)==256 && ro);
    r.sum++;assert(!choose(r,false,&ro));
    puts("Exit mask: 131072 cases, preset conflicts, hold and release OK. Resume precedence, resident states, mismatch and header-write flag OK.");
}
C
cc -std=gnu11 -I src -Werror -Wall -Wextra -fsanitize=address,undefined -no-pie -O1 -g "$tmp/main.c" -o "$tmp/exit8"
ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 "$tmp/exit8"
