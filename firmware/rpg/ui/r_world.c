/* World map, zones, dungeon floors and the quest board / options. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "rui.h"

static lv_obj_t *dlg;
static void close_dlg(lv_event_t *e) { (void)e; kit_dialog_close(dlg); dlg = NULL; }
static void on_go(lv_event_t *e) { r_go((int)(intptr_t)lv_event_get_user_data(e)); }

/* ---- World map --------------------------------------------------------------------- */
const uint16_t r_world_spots[RPG_ZONES][2] = {
    {233, 353}, {92, 289}, {127, 163}, {336, 163}, {374, 289},
};

static void on_spot(lv_event_t *e) {
    int z = (int)(intptr_t)lv_event_get_user_data(e);
    if (z > R.g.zone_unlocked) {
        char buf[96];
        snprintf(buf, sizeof buf, TR("Completa %s", "Clear %s"), TX(rpg_zone(z - 1)->dungeon_name));
        kit_toast(buf, ri(RI_LOCK));
        return;
    }
    R.zone = z;
    r_go(R_ZONE);
}

void scr_map(void) {
    lv_obj_t *s = r_scene(RS_WORLD);
    r_character_panel(s, CX, 53, 250, 42);
    kit_label(s, &ln_font_title, RC_GOLD, TR("Isole Sospese", "Floating Isles"), CX, 53);
    int completed = 0;
    for (int z = 0; z < RPG_ZONES; z++) completed += R.g.best_floor[z] >= RPG_FLOORS;
    char progress[80];
    if (rpg_guide_needs(&R.g, RPG_GUIDE_WIN) && !completed)
        snprintf(progress, sizeof progress, "%s", TR("Scegli i Prati di Lumen", "Choose Lumen Meadows"));
    else snprintf(progress, sizeof progress,
                  completed == RPG_ZONES ? TR("Isole completate %d/%d", "All islands cleared %d/%d")
                                         : TR("Dungeon completati %d/%d", "Dungeons cleared %d/%d"), completed, RPG_ZONES);
    r_character_panel(s, CX, 95, 280, 27);
    kit_label(s, &wf_font_small, RC_IVORY, progress, CX, 95);
    for (int z = 0; z < RPG_ZONES; z++) {
        int x = r_world_spots[z][0], y = r_world_spots[z][1];
        bool open = z <= R.g.zone_unlocked;
        bool hunting = R.g.hunt.active && R.g.hunt.zone == z;
        int width = z == 0 ? 176 : 134;
        lv_obj_t *button = r_character_button(s, TX(rpg_zone(z)->field_name), x, y, width, 52,
                                               open && z == R.g.zone_unlocked, on_spot, z);
        lv_obj_t *name = lv_obj_get_child(button, 0);
        lv_obj_set_width(name, width - 10);
        lv_obj_set_style_text_align(name, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_line_space(name, -5, 0);
        if (!open) lv_obj_set_style_text_color(name, lv_color_hex(RC_MUTED), 0);
        int mark = !open ? RI_LOCK : hunting ? RI_SWORD : R.g.best_floor[z] >= RPG_FLOORS ? RI_TROPHY : RI_COUNT;
        if (mark != RI_COUNT) {
            r_character_panel(s, x, y - 40, 29, 27);
            kit_img(s, ri(mark), 1, x, y - 40);
        }
    }
    r_character_button(s, TR("Borgo Lanterna", "Lantern Hollow"), CX, 235, 170, 44, true, on_go, R_TOWN);
    r_back(s, R_TOWN);
}

/* ---- Zone ---------------------------------------------------------------------------- */
static void on_fight(lv_event_t *e) {
    bool patrol = (intptr_t)lv_event_get_user_data(e) != 0;
    rpg_foe foes[RPG_MAX_FOES];
    int n;
    rpg_classic_begin(&R.g);
    int r = patrol ? rpg_shore_patrol(&R.g, foes, &n) : rpg_field_encounter(&R.g, R.zone, foes, &n);
    if (r != RPG_OK) { rpg_classic_cancel(&R.g); kit_toast(rpg_err(r), ri(r == RPG_ERR_STAMINA ? RI_STAMINA : RI_HEART)); return; }
    r_dirty();
    r_start_battle(foes, n, false, false);
}

static void on_hunt(lv_event_t *e) {
    (void)e;
    int r = rpg_hunt_start(&R.g, R.zone, r_now());
    if (r != RPG_OK) { kit_toast(rpg_err(r), ri(RI_STAMINA)); return; }
    r_save_now();
    r_go(R_TOWN);
    kit_toast(TR("A caccia! Torna quando vuoi", "Off hunting! Come back any time"), ri(RI_SWORD));
}

static void on_enter(lv_event_t *e) {
    int entry = (int)(intptr_t)lv_event_get_user_data(e);
    int r = rpg_dungeon_enter(&R.g, R.zone, entry, r_now());
    if (r != RPG_OK) { kit_toast(rpg_err(-r), NULL); return; }
    r_save_now();
    r_go(R_DUNGEON);
}

void scr_zone(void) {
    const rpg_zone_info *z = rpg_zone(R.zone);
    int scene = RS_FIELD_MEADOW + z->field_scene;
    lv_obj_t *s = r_scene(scene);
    int shortcut = RPG_DUNGEON_ENTRANCE;
    const char *shortcut_name = NULL;
    const bool shore = R.zone == 1;
    const bool guide_patrol = shore && R.g.best_floor[1] == 0;
    char patrol[40];
    if (shore) snprintf(patrol, sizeof patrol, TR("Pattuglia · Liv. %d", "Patrol · Lv. %d"), z->min_level);
    bool final_shortcut = rpg_crypt_final_shortcut(&R.g, R.zone);
    if (rpg_dungeon_checkpoint(&R.g, R.zone)) {
        shortcut = RPG_DUNGEON_CHECKPOINT;
        shortcut_name = TR("Dal piano 6", "From floor 6");
    } else if (rpg_crypt_shortcut(&R.g, R.zone)) {
        shortcut = RPG_DUNGEON_FLOOR_TWO;
        shortcut_name = TR("Dal piano 2", "From floor 2");
    }
    if (r_scene_illustrated(scene)) {
        r_character_panel(s, CX, 99, 306, 100);
        kit_label(s, &ln_font_title, RC_GOLD, TX(z->field_name), CX, 75);
        lv_obj_t *intro = kit_label(s, &ln_font_body, RC_IVORY, TX(z->blurb), CX, 118);
        lv_obj_set_width(intro, 274);
        char details[96];
        snprintf(details, sizeof details, TR("Livelli %d–%d  ·  Stamina %d", "Levels %d–%d  ·  Stamina %d"),
                 z->min_level, z->max_level, R.g.hero.stamina);
        r_character_panel(s, CX, 169, 296, 34);
        kit_label(s, &ln_font_body, RC_IVORY, details, CX, 169);
        const bool guide_dungeon = R.zone == 0 && !rpg_guide_needs(&R.g, RPG_GUIDE_WIN) &&
                                   rpg_guide_needs(&R.g, RPG_GUIDE_ROOM);
        const int field_y = shore ? 212 : 222, field_h = shore ? 42 : 52;
        r_character_button(s, TR("Combatti", "Fight"), 124, field_y, 126, field_h, !guide_dungeon && !guide_patrol, on_fight, 0);
        r_character_button(s, TR("Caccia auto", "Auto hunt"), 342, field_y, 126, field_h, false, on_hunt, 0);
        if (shore) r_character_button(s, patrol, CX, 260, 210, 44, guide_patrol, on_fight, 1);
        r_character_button(s, TX(z->dungeon_name), CX, shore ? 308 : 302, 240, shore ? 44 : 50,
                           guide_dungeon, on_enter, RPG_DUNGEON_ENTRANCE);
        if (shortcut_name)
            r_character_button(s, shortcut_name, final_shortcut ? CX - 80 : CX, 352,
                               final_shortcut ? 150 : 184, 38, false, on_enter, shortcut);
        if (final_shortcut)
            r_character_button(s, TR("Dal piano 10", "From floor 10"), CX + 80, 352, 150, 38, true, on_enter, RPG_DUNGEON_FLOOR_TEN);
        snprintf(details, sizeof details, TR("Record piano %d", "Best floor %d"), R.g.best_floor[R.zone]);
        const char *tip = guide_dungeon ? TR("Prossima tappa: la Cripta", "Next stop: the Crypt") : details;
        kit_label(s, &ln_font_body, guide_dungeon ? RC_GOLD : RC_MUTED, tip, CX, shortcut_name ? 385 : 349);
        r_character_button(s, TR("Mappa", "Map"), CX, 423, 122, 44, false, on_go, R_MAP);
        return;
    }
    kit_dim(s, 130);
    kit_label(s, &wf_font_big, COL_GOLD, TX(z->field_name), CX, 70);
    char buf[128];
    snprintf(buf, sizeof buf, "%s\n%s %d-%d", TX(z->blurb), TR("Livelli", "Levels"), z->min_level, z->max_level);
    lv_obj_t *b = kit_label(s, &wf_font_small, COL_TEXT, buf, CX, 116);
    lv_obj_set_width(b, 320);
    lv_label_set_long_mode(b, LV_LABEL_LONG_WRAP);
    kit_round_button(s, ri(RI_SWORD), TR("Combatti", "Fight"), 124, 210, 80, 0xe8503a, on_fight, 0);
    kit_round_button(s, ri(RI_AUTO), TR("Caccia auto", "Auto hunt"), 342, 210, 80, 0x3aba6a, on_hunt, 0);
    if (shore) kit_text_button(s, patrol, CX, 269, 210, 36, COL_BTN_OK, on_fight, 1);
    lv_obj_t *d = kit_text_button(s, TX(z->dungeon_name), CX, shore ? 313 : 300, 250, shore ? 40 : 50,
                                 0x6a3a8a, on_enter, RPG_DUNGEON_ENTRANCE);
    lv_obj_t *ic = lv_image_create(d);
    lv_image_set_src(ic, gfx_sprite(ri(RI_STAIRS), 2));
    lv_obj_align(ic, LV_ALIGN_LEFT_MID, 4, 0);
    if (shortcut_name)
        kit_text_button(s, shortcut_name, final_shortcut ? CX - 80 : CX, 354,
                        final_shortcut ? 150 : 170, 40, 0x4a2a6a, on_enter, shortcut);
    if (final_shortcut)
        kit_text_button(s, TR("Dal piano 10", "From floor 10"), CX + 80, 354, 150, 40,
                        COL_BTN_OK, on_enter, RPG_DUNGEON_FLOOR_TEN);
    snprintf(buf, sizeof buf, TR("Stamina %d · record piano %d", "Stamina %d · best floor %d"), R.g.hero.stamina,
             R.g.best_floor[R.zone]);
    kit_label(s, &wf_font_small, COL_ENERGY, buf, CX, 392);
    kit_round_button(s, ri(RI_BACK), NULL, CX, 432, 44, COL_PANEL_HI, on_go, R_MAP);
}

/* ---- Dungeon floor ------------------------------------------------------------------------ */
static lv_obj_t *d_hp, *d_sp;
static lv_point_precise_t line_pts[RPG_COLS + RPG_ROWS * RPG_COLS * RPG_COLS][2];

static int room_x(int c, bool illustrated) { return illustrated ? CX + (c - 1) * 102 : 140 + c * 93; }
static int room_y(int r, bool illustrated) { return illustrated ? 340 - r * 58 : 360 - r * 72; }

static lv_obj_t *dungeon_dialog(const char *title, const char *body, const wf_sprite *icon) {
    int scene = RS_DUNGEON_CRYPT + rpg_zone(R.g.run.zone)->dungeon_scene;
    return R.g.run.active && r_scene_illustrated(scene)
           ? r_character_dialog(title, body, icon) : kit_dialog(title, body, icon);
}

static lv_obj_t *leave_to_town(const char *title, const char *body, const wf_sprite *icon) {
    r_save_now();
    r_go(R_TOWN);
    dlg = r_character_dialog(title, body, icon);
    lv_obj_t *ok = kit_dialog_button(dlg, "Ok", COL_BTN_OK, close_dlg, 0);
    r_character_button_style(ok, true);
    return ok;
}

static void first_clear_caption(char *text, size_t cap) {
    uint32_t xp = rpg_dungeon_first_clear_xp(&R.g);
    const rpg_hero *hero = &R.g.hero;
    text[0] = '\0';
    if (!xp) return;
    bool compact = R.g.run.zone == 0 && R.g.run.floor == RPG_FLOORS;
    if (hero->level < RPG_MAX_LEVEL)
        snprintf(text, cap, compact ? TR("+%lu PE", "+%lu XP") : TR("Prima conquista · +%lu PE", "First clear · +%lu XP"),
                 (unsigned long)xp);
    else if (hero->job_level < rpg_job_max(hero->cls))
        snprintf(text, cap, compact ? TR("+%lu PE classe", "+%lu job XP") : TR("Prima conquista · +%lu PE classe", "First clear · +%lu job XP"),
                 (unsigned long)(xp * 7u / 10u));
}

static int crypt_reward_caption(char *text, size_t cap) {
    rpg_item weapon;
    int reward = rpg_crypt_reward(&R.g, &weapon);
    text[0] = '\0';
    if (reward == CRYPT_REWARD_WEAPON) {
        char name[48];
        snprintf(text, cap, "+ %s", rpg_item_name(&weapon, name, sizeof name));
    } else if (reward == CRYPT_REWARD_POTION) {
        snprintf(text, cap, "+1 %s", TX(rpg_consumable(CO_POTION)->name));
    } else if (reward == CRYPT_REWARD_GOLD) {
        snprintf(text, cap, TR("+%d oro", "+%d gold"), CRYPT_REWARD_FALLBACK_GOLD);
    } else if (reward == CRYPT_REWARD_ORE) {
        snprintf(text, cap, TR("+%d minerali", "+%d ore"), CRYPT_REWARD_ORE_COUNT);
    }
    return reward;
}

static bool pending_crypt_shortcut(void) {
    const rpg_run *run = &R.g.run;
    return run->zone == 0 && run->floor == RPG_FLOORS - 1 && !rpg_crypt_final_shortcut(&R.g, run->zone);
}

static void descend_choice(int leave) {
    char reward_text[64];
    int reward = crypt_reward_caption(reward_text, sizeof reward_text);
    if (leave) {
        bool unlock_shortcut = pending_crypt_shortcut();
        rpg_dungeon_leave(&R.g, false);
        const char *extra = unlock_shortcut ? TR("Ai Prati puoi ripartire dal piano 10.", "Floor 10 entry unlocked in the Meadows.")
                                            : reward_text;
        char body[148];
        snprintf(body, sizeof body, "%s%s%s", TR("Torni al borgo con il bottino.", "You return to town with your loot."),
                 extra[0] ? "\n" : "", extra);
        leave_to_town(TR("Di ritorno", "Back home"), body, ri(RI_STAIRS));
        if (reward == CRYPT_REWARD_WEAPON) {
            R.bag_tab = 0;
            r_character_button_style(kit_dialog_button(dlg, TR("Zaino", "Bag"), COL_PANEL_HI, on_go, R_BAG), false);
        } else if (reward == CRYPT_REWARD_ORE) {
            const rpg_item *weapon = &R.g.hero.equip[SLOT_WEAPON];
            R.forge_pick = rpg_item_empty(weapon) || weapon->plus >= 10 ? -1 : SLOT_WEAPON;
            r_character_button_style(kit_dialog_button(dlg, TR("Forgia", "Forge"), COL_PANEL_HI, on_go, R_FORGE), false);
        }
        return;
    }
    char bonus[64];
    first_clear_caption(bonus, sizeof bonus);
    const int previous_unlocked = R.g.zone_unlocked;
    int r = rpg_dungeon_descend(&R.g);
    if (r == 1) {
        int zone = R.g.run.zone;
        char body[224];
        bool final = zone == RPG_ZONES - 1;
        bool opens_next = previous_unlocked < R.g.zone_unlocked;
        bool opens_shore = zone == 0 && opens_next;
        if (final) snprintf(body, sizeof body, "%s", TR("Hai sconfitto il Drago Stellare.\nTutti e cinque i dungeon sono completati.",
                                                         "You defeated the Star Dragon.\nAll five dungeons are cleared."));
        else if (opens_shore)
            snprintf(body, sizeof body, "%s", TR("Re delle Ossa sconfitto.\nLa Riva di Vetro è aperta.",
                                                 "Bone King defeated.\nGlass Shore is open."));
        else if (opens_next)
            snprintf(body, sizeof body, TR("Hai conquistato %s!\nProssima isola: %s.", "You conquered %s!\nNext island: %s."),
                     TX(rpg_zone(zone)->dungeon_name), TX(rpg_zone(zone + 1)->field_name));
        else snprintf(body, sizeof body, TR("Hai conquistato %s!", "You conquered %s!"), TX(rpg_zone(zone)->dungeon_name));
        if (bonus[0]) {
            size_t used = strlen(body);
            snprintf(body + used, sizeof body - used, "\n%s", bonus);
        }
        lv_obj_t *ok = leave_to_town(final ? TR("Isole completate", "All islands cleared") : TR("Dungeon completato!", "Dungeon cleared!"),
                                    body, ri(RI_TROPHY));
        if (opens_shore) {
            const char *shore = TX(rpg_zone(1)->field_name);
            r_character_button_style(ok, false);
            r_character_button_style(kit_dialog_button(dlg, shore, COL_BTN_OK, on_spot, 1), true);
        } else {
            r_character_button_style(kit_dialog_button(dlg, TR("Mappa", "Map"), COL_PANEL_HI, on_go, R_MAP), false);
        }
        return;
    }
    r_save_now();
    r_go(R_DUNGEON);
    if (reward_text[0]) kit_toast(reward_text, ri(RI_TROPHY));
}

static void on_descend(lv_event_t *e) {
    kit_dialog_close(dlg);
    dlg = NULL;
    descend_choice((int)(intptr_t)lv_event_get_user_data(e));
}

static void stairs_dialog(void) {
    char body[192], bonus[64], reward[64];
    first_clear_caption(bonus, sizeof bonus);
    if (bonus[0]) snprintf(body, sizeof body, TR("%s\nScendi al piano %d o torna al borgo.",
                                                "%s\nDescend to floor %d or return to town."),
                           bonus, R.g.run.floor + 1);
    else snprintf(body, sizeof body, TR("Scendi al piano %d o torni in città tenendo il bottino?", "Go down to floor %d or head back to town with your loot?"),
                  R.g.run.floor + 1);
    crypt_reward_caption(reward, sizeof reward);
    if (reward[0]) {
        size_t used = strlen(body);
        snprintf(body + used, sizeof body - used, "\n%s", reward);
    }
    if (pending_crypt_shortcut()) {
        size_t used = strlen(body);
        snprintf(body + used, sizeof body - used, "\n%s",
                 TR("Sblocchi l’accesso dal piano 10.", "Unlocks entry from floor 10."));
    }
    dlg = dungeon_dialog(TR("Scale", "Stairs"), body, ri(RI_STAIRS));
    kit_dialog_button(dlg, TR("Scendi", "Descend"), COL_BTN_OK, on_descend, 0);
    kit_dialog_button(dlg, TR("Città", "Town"), COL_PANEL_HI, on_descend, 1);
}

void r_after_dungeon_battle(int state) {
    rpg_run *run = &R.g.run;
    if (state == B_LOST) {
        rpg_dungeon_leave(&R.g, true);
        leave_to_town(TR("Sconfitto...", "Defeated..."), TR("Ti risvegli alla locanda. Hai perso metà dell'oro della discesa.",
                                                         "You wake up at the inn. Half of this descent's gold is lost."), ri(RI_SKULL));
        return;
    }
    if (run->row >= 0) run->cleared[run->row] |= (uint8_t)(1u << run->col);
    r_save_now();
    r_go(R_DUNGEON);
    if (state == B_WON && run->row == RPG_ROWS) {
        if (run->floor >= RPG_FLOORS) {
            descend_choice(0);  /* completes the dungeon */
            return;
        }
        stairs_dialog();
    }
}

static void enter_room(int room_row, int room_col) {
    rpg_foe foes[RPG_MAX_FOES];
    int n = 0;
    rpg_classic_begin(&R.g);
    int kind = rpg_room_enter(&R.g, room_row, room_col, foes, &n);
    if (kind < 0) { rpg_classic_cancel(&R.g); kit_toast(rpg_err(-kind), ri(RI_STAMINA)); return; }
    r_dirty();
    if (R.g.run.zone == 0) r_guide_learn(RPG_GUIDE_ROOM);
    if (n) { r_start_battle(foes, n, true, kind == ROOM_BOSS); return; }
    if (kind == ROOM_STAIRS) { rpg_classic_cancel(&R.g); r_save_now(); r_go(R_DUNGEON); stairs_dialog(); return; }
    if (kind == ROOM_MERCHANT) {
        rpg_classic_cancel(&R.g);
        rpg_room_result res;
        rpg_room_resolve(&R.g, &res, foes, &n);
        R.shop_in_dungeon = true;
        R.shop_tab = 0;
        r_go(R_SHOP);
        kit_toast(TR("Un mercante errante!", "A wandering merchant!"), ri(RI_COIN));
        return;
    }
    rpg_room_result res;
    rpg_room_resolve(&R.g, &res, foes, &n);
    if (n) {   /* mimic! */
        r_start_battle(foes, n, true, false);
        return;
    }
    rpg_classic_cancel(&R.g);
    r_save_now();
    r_go(R_DUNGEON);
    char body[160], name[48];
    const char *title = "";
    const wf_sprite *ic = &rpg_room_icons[kind];
    switch (kind) {
    case ROOM_CHEST:
        title = TR("Forziere!", "Chest!");
        snprintf(body, sizeof body, "%s\n+%ld %s", res.got_item ? rpg_item_name(&res.item, name, sizeof name) : TR("Zaino pieno!", "Bag full!"),
                 (long)res.value, TR("oro", "gold"));
        if (res.got_item) ic = item_icon(&res.item);
        break;
    case ROOM_TRAP:
        title = TR("Trappola!", "Trap!");
        if (res.value) snprintf(body, sizeof body, TR("Ahi! -%ld PV", "Ouch! -%ld HP"), (long)res.value);
        else snprintf(body, sizeof body, "%s", TR("L'hai evitata con agilità!", "You dodged it nimbly!"));
        break;
    case ROOM_FOUNTAIN:
        title = TR("Fontana", "Fountain");
        snprintf(body, sizeof body, "%s", TR("Acqua limpida: PV e PM recuperati.", "Clear water: HP and SP restored."));
        break;
    default: {
        static const wf_text ev[4] = {{"Un santuario dimenticato ti benedice.", "A forgotten shrine blesses you."},
                                      {"Un avventuriero ferito ti regala una pozione.", "A wounded adventurer gives you a potion."},
                                      {"Una vena di minerale! +2", "An ore vein! +2"},
                                      {"Un mucchio d'oro dimenticato!", "A forgotten pile of gold!"}};
        title = TR("Evento", "Event");
        snprintf(body, sizeof body, "%s", TX(ev[res.value & 3]));
        break;
    }
    }
    dlg = dungeon_dialog(title, body, ic);
    kit_dialog_button(dlg, TR("Avanti", "Onward"), COL_BTN_OK, close_dlg, 0);
}

static void on_exit_run(lv_event_t *e) {
    (void)e;
    kit_dialog_close(dlg);
    dlg = NULL;
    if (R.g.run.row >= 0 && R.g.cons[CO_RETURN]) {
        R.g.cons[CO_RETURN]--;
        rpg_dungeon_leave(&R.g, false);
        leave_to_town(TR("Pergamena usata", "Scroll used"), TR("Una luce ti riporta al borgo.", "A light carries you back to town."), &rpg_cons_icons[CO_RETURN]);
        return;
    }
    uint32_t lost = rpg_dungeon_retreat(&R.g);
    char body[100];
    if (lost) snprintf(body, sizeof body, TR("Hai lasciato %lu oro nella discesa.", "You left %lu gold behind."), (unsigned long)lost);
    else snprintf(body, sizeof body, "%s", TR("Torni al borgo con il bottino.", "You return to town with your loot."));
    leave_to_town(TR("Di ritorno", "Back home"), body, ri(RI_STAIRS));
}

static void on_exit_ask(lv_event_t *e) {
    (void)e;
    char body[136];
    bool retreat = R.g.run.row >= 0 && !R.g.cons[CO_RETURN];
    if (R.g.run.row < 0) snprintf(body, sizeof body, "%s", TR("Da qui puoi tornare al borgo con tutto il bottino.", "From here you can return to town with all your loot."));
    else if (retreat) snprintf(body, sizeof body, TR("Puoi ritirarti lasciando %lu oro. Gli oggetti sono al sicuro.",
                                                    "Retreat leaving %lu gold behind. You keep your items."),
                               (unsigned long)(R.g.run.gold / 2u < R.g.gold ? R.g.run.gold / 2u : R.g.gold));
    else snprintf(body, sizeof body, TR("Usare una pergamena di ritorno? (ne hai %d)", "Use a return scroll? (you have %d)"), R.g.cons[CO_RETURN]);
    dlg = dungeon_dialog(TR("Uscire?", "Leave?"), body, &rpg_cons_icons[CO_RETURN]);
    kit_dialog_button(dlg, retreat ? TR("Ritirati", "Retreat") : TR("Esci", "Leave"), COL_BAD, on_exit_run, 0);
    kit_dialog_button(dlg, TR("Resta", "Stay"), COL_PANEL_HI, close_dlg, 0);
}

static void on_potion(lv_event_t *e) {
    int c = (int)(intptr_t)lv_event_get_user_data(e);
    kit_dialog_close(dlg);
    dlg = NULL;
    int r = rpg_use_consumable(&R.g, c);
    kit_toast(r == RPG_OK ? TX(rpg_consumable(c)->name) : rpg_err(r), &rpg_cons_icons[c]);
    if (r == RPG_OK) r_dirty();
    rpg_stats st;
    rpg_stats_get(&R.g, &st);
    r_vitals_update(d_hp, d_sp, R.g.hero.hp, st.max_hp, R.g.hero.sp, st.max_sp);
}

static void on_supplies(lv_event_t *e) {
    (void)e;
    char body[96];
    snprintf(body, sizeof body, TR("Pozioni %d · Gran pozioni %d · Eteri %d", "Potions %d · Hi-potions %d · Ethers %d"),
             R.g.cons[CO_POTION], R.g.cons[CO_HIPOTION], R.g.cons[CO_ETHER]);
    dlg = dungeon_dialog(TR("Scorte", "Supplies"), body, ri(RI_BAG));
    kit_dialog_button(dlg, TR("Pozione", "Potion"), COL_BTN_ALT, on_potion, CO_POTION);
    kit_dialog_button(dlg, TR("Gran p.", "Hi-pot."), COL_BTN_ALT, on_potion, CO_HIPOTION);
    kit_dialog_button(dlg, TR("Etere", "Ether"), COL_BTN, on_potion, CO_ETHER);
    kit_dialog_button(dlg, "X", COL_PANEL_HI, close_dlg, 0);
}

static void on_boss_fight(lv_event_t *e) {
    int col = (int)(intptr_t)lv_event_get_user_data(e);
    close_dlg(e);
    enter_room(RPG_ROWS, col);
}

static void on_boss_supplies(lv_event_t *e) {
    close_dlg(e);
    on_supplies(e);
}

static void on_room(lv_event_t *e) {
    intptr_t packed = (intptr_t)lv_event_get_user_data(e);
    int row = (int)(packed >> 4), col = (int)(packed & 15);
    const rpg_run *run = &R.g.run;
    if (run->zone == 0 && run->floor == 5 && row == RPG_ROWS &&
        rpg_room_reachable(run, row, col) && run->rooms[row][col] == ROOM_BOSS) {
        const char *name = TX(rpg_species(SP_SLIME_KING)->name);
        const char *tip = TR("2 rimbalzi, poi schianto.\nGuardia dimezza i danni\ne recupera PM.",
                             "Two bounces, then a slam.\nGuard halves damage and restores SP.");
        dlg = dungeon_dialog(name, tip, ri(RI_SHIELD));
        r_character_button_style(kit_dialog_button(dlg, TR("Combatti", "Fight"), COL_BTN_OK, on_boss_fight, col), true);
        r_character_button_style(kit_dialog_button(dlg, TR("Scorte", "Supplies"), COL_PANEL_HI, on_boss_supplies, 0), false);
        r_character_button_style(kit_dialog_button(dlg, TR("Indietro", "Back"), COL_PANEL_HI, close_dlg, 0), false);
        return;
    }
    enter_room(row, col);
}

static void illustrated_room(lv_obj_t *s, const rpg_run *run, int row, int col) {
    static const wf_text room_names[ROOM_KIND_COUNT] = {
        [ROOM_FIGHT] = {"Lotta", "Fight"}, [ROOM_ELITE] = {"Élite", "Elite"},
        [ROOM_CHEST] = {"Forziere", "Chest"}, [ROOM_TRAP] = {"Trappola", "Trap"},
        [ROOM_FOUNTAIN] = {"Fontana", "Fountain"}, [ROOM_MERCHANT] = {"Mercante", "Merchant"},
        [ROOM_EVENT] = {"Evento", "Event"}, [ROOM_BOSS] = {"Boss", "Boss"},
        [ROOM_STAIRS] = {"Scale", "Stairs"},
    };
    int kind = run->rooms[row][col];
    bool reach = rpg_room_reachable(run, row, col);
    bool here = run->row == row && run->col == col;
    bool cleared = (run->cleared[row] >> col) & 1;
    bool known = row <= run->row + 1 || kind == ROOM_BOSS || kind == ROOM_STAIRS;
    const char *label = here ? TR("Qui", "Here") : cleared ? TR("Visitata", "Visited") :
                        known ? TX(room_names[kind]) : "?";
    int x = room_x(col, true);
    int y = room_y(row, true);
    lv_obj_t *tile = r_character_button(s, label, x, y, 86, 46, reach, reach ? on_room : NULL, (row << 4) | col);
    lv_obj_t *caption = lv_obj_get_child(tile, 0);
    lv_obj_set_style_text_font(caption, &wf_font_small, 0);
    if (known) {
        lv_obj_align(caption, LV_ALIGN_BOTTOM_MID, 0, -2);
        lv_obj_t *image = lv_image_create(tile);
        lv_image_set_src(image, gfx_sprite(&rpg_room_icons[kind], 1));
        lv_obj_align(image, LV_ALIGN_CENTER, 0, -10);
        lv_obj_remove_flag(image, LV_OBJ_FLAG_CLICKABLE);
        if (!reach && !here) lv_obj_set_style_image_opa(image, 190, 0);
    }
    if (!reach) {
        lv_obj_remove_flag(tile, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_bg_color(tile, lv_color_hex(here ? 0x335a62 : 0x202733), 0);
        lv_obj_set_style_bg_grad_color(tile, lv_color_hex(here ? 0x1a3439 : 0x151923), 0);
        lv_obj_set_style_border_color(tile, lv_color_hex(here ? 0x86d9cf : cleared ? 0x537e84 : 0x434958), 0);
        if (!here) {
            lv_obj_set_style_opa(tile, known ? 220 : 165, 0);
            lv_obj_set_style_text_color(caption, lv_color_hex(RC_MUTED), 0);
        }
    }
}

static void crypt_entry(lv_obj_t *s) {
    bool second = R.g.run.floor == 2;
    bool first_clear = R.g.best_floor[0] < R.g.run.floor;
    char recovery[96], combat[96];
    char gold[40];
    snprintf(gold, sizeof gold, TR("%d oro alle scale", "%d gold at the stairs"), CRYPT_REWARD_FALLBACK_GOLD);
    const char *battle_loot = TR("PE e bottino dell’incontro", "Battle XP and loot");
    if (second) {
        snprintf(recovery, sizeof recovery, "%s", TR("Fino al 40% di PV e PM\nMercante nella stanza dopo",
                                                     "Restore up to 40% HP and SP\nMerchant in the next room"));
        char ore[40];
        snprintf(ore, sizeof ore, TR("%d minerali alle scale", "%d ore at the stairs"), CRYPT_REWARD_ORE_COUNT);
        const char *risk_bonus = R.g.cons[CO_ORE] > 99 - CRYPT_REWARD_ORE_COUNT ? gold : ore;
        snprintf(combat, sizeof combat, "%s\n%s", TR("Scheletro e Pipistrello", "Skeleton and Cave Bat"),
                 first_clear ? risk_bonus : battle_loot);
    } else {
        const char *heal = TR("Recuperi il 40% di PV e PM", "Restore 40% HP and SP");
        const char *safe_bonus = R.g.cons[CO_POTION] >= 99 ? gold : TR("Una pozione alle scale", "A potion at the stairs");
        const char *risk_bonus = rpg_bag_count(&R.g) >= RPG_BAG ? gold : TR("Arma di classe alle scale", "Class weapon at the stairs");
        snprintf(recovery, sizeof recovery, "%s%s%s", heal, first_clear ? "\n" : "", first_clear ? safe_bonus : "");
        snprintf(combat, sizeof combat, "%s\n%s", TR("Uno Scheletro d’élite", "One elite Skeleton"),
                 first_clear ? risk_bonus : battle_loot);
    }
    r_character_panel(s, CX, 157, 318, 105);
    r_character_button(s, second ? TR("Cunicolo", "Tunnel") : TR("Riparo", "Shelter"),
                       CX, 128, 224, 42, true, on_room, 0);
    kit_label(s, &ln_font_body, RC_IVORY, recovery, CX, 177);
    r_character_panel(s, CX, 275, 318, 108);
    r_character_button(s, second ? TR("Ossario", "Ossuary") : TR("Guardiano", "Guardian"),
                       CX, 244, 224, 42, false, on_room, 2);
    kit_label(s, &ln_font_body, RC_IVORY, combat, CX, 294);
    kit_label(s, &wf_font_small, RC_MUTED, TR("2 Stamina per entrare", "Entry costs 2 stamina"), CX, 352);
    hero_look look;
    hero_look_from_game(&look, &R.g);
    hero_obj(s, &look, HX_IDLE, 1, CX, 398);
    r_character_button(s, TR("Esci", "Exit"), 136, 397, 100, 42, false, on_exit_ask, 0);
    r_character_button(s, TR("Scorte", "Supplies"), 330, 397, 100, 42, false, on_supplies, 0);
}

void scr_dungeon(void) {
    rpg_run *run = &R.g.run;
    if (!run->active) { r_go(R_TOWN); return; }
    R.shop_in_dungeon = false;
    const rpg_zone_info *z = rpg_zone(run->zone);
    int scene = RS_DUNGEON_CRYPT + z->dungeon_scene;
    bool illustrated = r_scene_illustrated(scene);
    lv_obj_t *s = r_scene(scene);
    kit_dim(s, illustrated ? 96 : 150);
    r_vitals_arcs(s, &d_hp, &d_sp, true);
    rpg_stats st;
    rpg_stats_get(&R.g, &st);
    r_vitals_update(d_hp, d_sp, R.g.hero.hp, st.max_hp, R.g.hero.sp, st.max_sp);
    char buf[96];
    if (illustrated) {
        r_character_panel(s, CX, 55, 264, 52);
        kit_label(s, &ln_font_title, RC_GOLD, TX(z->dungeon_name), CX, 44);
        if (R.g.hero.stamina < 2 && run->row < RPG_ROWS - 1)
            snprintf(buf, sizeof buf, "%s", TR("Stamina finita · Esci", "Out of stamina · Exit"));
        else if (run->row < 0 && rpg_crypt_fork(run)) {
            const char *fork = TR("Il bivio dei Lumi", "The Crypt fork");
            if (run->floor == 2)
                fork = R.g.best_floor[0] < run->floor ? TR("Piano 2 · Prima conquista", "Floor 2 · First clear")
                                                       : TR("Piano 2 · Scegli la via", "Floor 2 · Choose a route");
            snprintf(buf, sizeof buf, "%s", fork);
        }
        else if (run->zone == 0 && run->row < 0 && rpg_guide_needs(&R.g, RPG_GUIDE_ROOM))
            snprintf(buf, sizeof buf, "%s", TR("Tocca una stanza dorata", "Tap a gold room"));
        else snprintf(buf, sizeof buf, TR("Piano %d/%d · Stamina %d", "Floor %d/%d · Stamina %d"),
                      run->floor, RPG_FLOORS, R.g.hero.stamina);
        kit_label(s, &wf_font_small, RC_IVORY, buf, CX, 68);
    } else {
        snprintf(buf, sizeof buf, "%s · %s %d/%d", TX(z->dungeon_name), TR("Piano", "Floor"), run->floor, RPG_FLOORS);
        kit_label(s, &wf_font_small, COL_GOLD, buf, CX, 36);
    }
    if (run->row < 0 && rpg_crypt_fork(run)) { crypt_entry(s); return; }
    /* links */
    int nl = 0;
    for (int r = -1; r < RPG_ROWS; r++)
        for (int c = 0; c < RPG_COLS; c++) {
            if (r >= 0 && !run->rooms[r][c]) continue;
            if (r < 0 && c != 1) continue;
            for (int d = 0; d < RPG_COLS; d++) {
                bool link = r < 0 ? run->rooms[0][d] != 0 : ((run->links[r][c] >> d) & 1);
                if (!link) continue;
                line_pts[nl][0].x = room_x(r < 0 ? 1 : c, illustrated);
                line_pts[nl][0].y = r < 0 ? (illustrated ? 397 : 422) : room_y(r, illustrated);
                line_pts[nl][1].x = room_x(d, illustrated);
                line_pts[nl][1].y = room_y(r + 1, illustrated);
                lv_obj_t *ln = lv_line_create(s);
                lv_line_set_points(ln, line_pts[nl], 2);
                bool walked = (r < 0 ? run->row >= 0 && run->col == d && run->row == 0 : false) ||
                              (r >= 0 && r < run->row && ((run->cleared[r] >> c) & 1) && ((run->cleared[r + 1] >> d) & 1));
                bool next = illustrated && r == run->row && (r < 0 || c == run->col);
                uint32_t color = next ? RC_GOLD : illustrated ? (walked ? 0x81c2b9 : 0x4a4a68) : (walked ? COL_GOLD : 0x6a6a8a);
                lv_obj_set_style_line_color(ln, lv_color_hex(color), 0);
                lv_obj_set_style_line_width(ln, illustrated && !next ? 2 : 4, 0);
                lv_obj_set_style_line_rounded(ln, true, 0);
                nl++;
            }
        }
    /* rooms */
    for (int r = 0; r <= RPG_ROWS; r++)
        for (int c = 0; c < RPG_COLS; c++) {
            int kind = run->rooms[r][c];
            if (!kind) continue;
            if (illustrated) {
                illustrated_room(s, run, r, c);
                continue;
            }
            bool reach = rpg_room_reachable(run, r, c);
            bool here = run->row == r && run->col == c;
            bool cleared = (run->cleared[r] >> c) & 1;
            bool known = r <= run->row + 1 || kind == ROOM_BOSS || kind == ROOM_STAIRS;
            uint32_t color = here ? COL_GOLD : reach ? COL_BTN : cleared ? 0x3a3a4a : COL_PANEL_HI;
            const wf_sprite *ic = known ? &rpg_room_icons[kind] : &rpg_room_icons[ROOM_EVENT];
            lv_obj_t *b = kit_round_button(s, ic, NULL, room_x(c, false), room_y(r, false), kind >= ROOM_BOSS ? 64 : 56, color,
                                           reach ? on_room : NULL, (r << 4) | c);
            if (!known) lv_obj_set_style_image_opa(lv_obj_get_child(b, 0), 90, 0);
            if (cleared && !here) lv_obj_set_style_opa(b, 160, 0);
            if (reach) kit_bob(b, 4, 900);
        }
    /* the hero marker */
    hero_look l;
    hero_look_from_game(&l, &R.g);
    int hx = illustrated || run->row < 0 ? CX : room_x(run->col, false);
    int hy = illustrated ? 398 : run->row < 0 ? 418 : room_y(run->row, false) - 34;
    hero_obj(s, &l, HX_IDLE, 1, hx, hy);
    if (illustrated) {
        r_character_button(s, TR("Esci", "Exit"), 136, 397, 100, 42, false, on_exit_ask, 0);
        r_character_button(s, TR("Scorte", "Supplies"), 330, 397, 100, 42, false, on_supplies, 0);
        return;
    }
    kit_round_button(s, &rpg_cons_icons[CO_RETURN], NULL, 52, 210, 52, COL_PANEL_HI, on_exit_ask, 0);
    kit_round_button(s, ri(RI_BAG), NULL, 414, 210, 52, COL_PANEL_HI, on_supplies, 0);
    snprintf(buf, sizeof buf, "%lu", (unsigned long)run->gold);
    kit_label(s, &wf_font_small, COL_GOLD, buf, 414, 252);
}

void r_recover_dungeon_navigation(void) {
    rpg_run *run = &R.g.run;
    if (!run->active || run->row != RPG_ROWS) return;
    int kind = run->rooms[RPG_ROWS][run->col];
    if (kind == ROOM_STAIRS) stairs_dialog();
    else if (kind == ROOM_BOSS && (run->cleared[RPG_ROWS] & (1u << run->col))) r_after_dungeon_battle(B_WON);
}

/* ---- Quests & options ------------------------------------------------------------------------ */
static void on_claim(lv_event_t *e) {
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    int gold = rpg_quest_claim(&R.g, i);
    if (!gold) return;
    char buf[64];
    snprintf(buf, sizeof buf, TR("+%d oro e %s", "+%d gold and %s"), gold, TX(rpg_consumable(R.g.quests[i].reward)->name));
    r_save_now();
    r_go(R_QUESTS);
    kit_toast(buf, ri(RI_TROPHY));
}

static void on_option(lv_event_t *e) {
    int o = (int)(intptr_t)lv_event_get_user_data(e);
    switch (o) {
    case 0: R.g.lang ^= 1; wf_lang = R.g.lang; break;
    case 1: R.g.brightness = (uint8_t)(R.g.brightness >= 100 ? 30 : R.g.brightness + 10); wf_platform_brightness(R.g.brightness); break;
    case 2: R.g.hour_offset = (uint8_t)((R.g.hour_offset + 1) % 24); break;
    case 3: R.g.auto_battle ^= 1; break;
    case 4: R.g.lantern.reduced_motion ^= 1; break;
    case 5:
        if (rpg_guide_needs(&R.g, RPG_GUIDE_ALL)) r_guide_learn(RPG_GUIDE_ALL);
        else rpg_guide_reset(&R.g);
        break;
    }
    r_dirty();
    r_go(R_QUESTS);
    if (o == 5) kit_toast(rpg_guide_needs(&R.g, RPG_GUIDE_ALL)
                         ? TR("Guida iniziale attiva", "First journey guide on")
                         : TR("Guida iniziale disattivata", "First journey guide off"), NULL);
}

static void on_quest_tab(lv_event_t *e) {
    R.quest_options = (bool)(intptr_t)lv_event_get_user_data(e);
    r_go(R_QUESTS);
}

void scr_quests(void) {
    lv_obj_t *s = r_character_screen();
    kit_label(s, &ln_font_title, RC_GOLD, TR("Diario", "Journal"), CX, 45);
    r_character_button(s, TR("Missioni", "Quests"), CX - 66, 87, 124, 42, !R.quest_options, on_quest_tab, 0);
    r_character_button(s, TR("Opzioni", "Options"), CX + 66, 87, 124, 42, R.quest_options, on_quest_tab, 1);
    lv_obj_t *list = r_character_list(s, 255, 276);
    char buf[128];
    if (!R.quest_options) {
        for (int i = 0; i < RPG_QUESTS; i++) {
            const rpg_quest *q = &R.g.quests[i];
            int unit = q->kind == Q_GOLD ? 50 : 1;
            char title[80];
            rpg_quest_text(q, title, sizeof title);
            snprintf(buf, sizeof buf, TR("%d/%d  ·  %d oro", "%d/%d  ·  %d gold"),
                     q->progress * unit, q->goal * unit, q->gold);
            lv_obj_t *row = r_character_row(list, 68);
            bool ready = !q->claimed && q->progress >= q->goal;
            r_character_row_text(row, 12, (ready || q->claimed) ? 192 : 283,
                                 title, q->claimed ? RC_MUTED : RC_IVORY, buf);
            if (q->claimed) {
                lv_obj_t *stamp = r_text(row, TR("Ritirata", "Claimed"), RC_GOLD, &ln_font_body);
                lv_obj_align(stamp, LV_ALIGN_RIGHT_MID, -14, 0);
            } else if (ready) {
                lv_obj_t *b = r_character_button(row, TR("Ritira", "Claim"), 0, 0, 82, 44, true, on_claim, i);
                lv_obj_align(b, LV_ALIGN_RIGHT_MID, -8, 0);
            }
        }
        snprintf(buf, sizeof buf, TR("Mostri %lu · Boss %lu · Sconfitte %lu\nGiorni di fila: %d", "Monsters %lu · Bosses %lu · Defeats %lu\nDaily streak: %d"),
                 (unsigned long)R.g.kills, (unsigned long)R.g.bosses, (unsigned long)R.g.deaths, R.g.streak);
        lv_obj_t *stats = r_text(list, buf, RC_MUTED, &ln_font_body);
        lv_obj_set_width(stats, lv_pct(100));
        lv_obj_set_style_text_align(stats, LV_TEXT_ALIGN_CENTER, 0);
    } else {
        static const wf_text labels[] = {
            {"Lingua", "Language"}, {"Luminosità", "Brightness"},
            {"Ora del giorno", "Time of day"}, {"AUTO nelle lotte", "AUTO in battles"},
            {"Movimento ridotto", "Reduced motion"},
            {"Guida iniziale", "First journey guide"},
        };
        for (int o = 0; o < (int)(sizeof labels / sizeof *labels); o++) {
            lv_obj_t *row = r_character_row(list, 60);
            if (o == 0) snprintf(buf, sizeof buf, "%s", TR("Italiano", "English"));
            else if (o == 1) snprintf(buf, sizeof buf, "%d%%", R.g.brightness);
            else if (o == 2) snprintf(buf, sizeof buf, "%02d:00", r_hour());
            else snprintf(buf, sizeof buf, "%s", (o == 3 ? R.g.auto_battle : o == 4 ? R.g.lantern.reduced_motion : rpg_guide_needs(&R.g, RPG_GUIDE_ALL)) ? TR("Sì", "On") : TR("No", "Off"));
            r_character_row_text(row, 12, 191, TX(labels[o]), RC_IVORY, buf);
            lv_obj_t *b = r_character_button(row, TR("Cambia", "Change"), 0, 0, 86, 44, false, on_option, o);
            lv_obj_align(b, LV_ALIGN_RIGHT_MID, -8, 0);
        }
    }
    r_back(s, R_TOWN);
}
