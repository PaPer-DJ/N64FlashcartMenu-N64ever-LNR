/* Only the L/R branches of the two bare views arm this state. They
 * keep ownership of the original selection until the walk commits. */
static struct { int origin,target; uint32_t since; bool active; } walk_tab;
void view_tab_begin(int origin) {
    walk_tab.origin=walk_tab.target=origin;
    walk_tab.active=true;
}
bool view_tab_pending(void) { return walk_tab.active; }
int view_tab_tick(menu_t *m,surface_t *display) {
    uint32_t tick=get_ticks_ms();
    bool moving=m->actions.tab_next || m->actions.tab_prev;
    if(moving) {
        walk_tab.target=tab_destination(walk_tab.target,m->actions.tab_next?1:-1,
                                        library_count(),&m->settings.folders);
        walk_tab.since=tick;
        sound_play_effect(SFX_CURSOR);
    }
    uint32_t elapsed=tick-walk_tab.since;
    if(m->actions.back || walk_tab.target==walk_tab.origin) {
        walk_tab.active=false;
        if(m->actions.back)sound_play_effect(SFX_EXIT);
        return TAB_KEEP;
    }
    /* Consume the accepting input. It must not also launch an unseen
     * selection, rename a file or open the previous game's Z menu. */
    if(!moving && (elapsed>=500u || m->actions.enter || m->actions.settings || m->actions.options ||
       m->actions.go_left || m->actions.go_right || m->actions.go_up || m->actions.go_down)) {
        walk_tab.active=false;
        return walk_tab.target;
    }
    rdpq_attach(display,NULL);
    ui_components_background_draw();
    shelf_tab_hint(m,walk_tab.target,elapsed);
    ui_components_actions_bar_buttons_draw(UI("A: Open","A: Abrir"),UI("B: Cancel","B: Cancelar"),NULL,NULL,NULL);
    rdpq_detach_show();
    return TAB_WAIT;
}
