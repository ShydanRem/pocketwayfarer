/* RPG UI: state, routing, saving, title, hero creation and the town hub. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "rui.h"
#include "art/classic_ui_art.h"
#include "art/crypt_art.h"
#include "art/ember_art.h"
#include "art/lumen_art.h"
#include "art/shore_art.h"
#include "art/sky_art.h"
#include "art/wood_art.h"

rpg_ui_state R;

uint32_t r_now(void) { return wf_platform_now_s(); }
int r_hour(void) { return (int)((r_now() / 3600u + R.g.hour_offset) % 24u); }
const wf_sprite *ri(int id) { return &rpg_ui_icons[id]; }

static const wf_sprite *const illustrated_scenes[RS_COUNT] = {
    [RS_WORLD] = &classic_world_atlas,
    [RS_FIELD_MEADOW] = &classic_lumen_meadow,
    [RS_FIELD_SHORE] = &classic_shore,
    [RS_FIELD_FOREST] = &classic_wood,
    [RS_FIELD_CAVES] = &classic_ember,
    [RS_FIELD_SPIRES] = &classic_spires,
    [RS_DUNGEON_CRYPT] = &classic_crypt,
    [RS_DUNGEON_TEMPLE] = &classic_temple,
    [RS_DUNGEON_ROOTS] = &classic_roots,
    [RS_DUNGEON_FORGE] = &classic_forge,
    [RS_DUNGEON_CITADEL] = &classic_citadel,
};

bool r_scene_illustrated(int scene) { return illustrated_scenes[scene] != NULL; }

lv_obj_t *r_scene(int scene) {
    if (r_scene_illustrated(scene)) return kit_screen(illustrated_scenes[scene]);
    lv_obj_t *s = kit_screen(&rpg_scenes[scene]);
    const rpg_scene_fx *f = &rpg_scene_fxs[scene];
    fx_scene(s, f->lights, f->nlights, f->particles, f->color, 16);
    return s;
}

void r_dirty(void) {
    R.dirty = true;
    uint32_t t = r_now() + 3;
    if (!R.save_due_s || t < R.save_due_s) R.save_due_s = t;
}

void r_save_now(void) {
    if (!R.loaded) return;
    static uint8_t buf[4096];
    size_t n = rpg_save_encode(&R.g, buf, sizeof buf);
    if (!n || !wf_platform_save(buf, n)) {
        R.dirty = true; R.save_due_s = r_now() + 3;
        if (!R.save_failed) kit_toast(TR("Salvataggio fallito. Riprovo.", "Save failed. Retrying."), NULL);
        R.save_failed = true;
        return;
    }
    R.save_failed = false;
    R.dirty = false;
    R.save_due_s = 0;
    R.last_save_s = r_now();
}

static void scr_services(void);
static lv_obj_t *welcome;

void r_guide_learn(unsigned lesson) {
    if (rpg_guide_needs(&R.g, lesson)) {
        R.g.guide_done |= lesson;
        r_dirty();
    }
}

static void welcome_deleted(lv_event_t *e) {
    if (lv_event_get_target(e) == welcome) welcome = NULL;
}

static void welcome_close(lv_event_t *e) {
    if (e && (intptr_t)lv_event_get_user_data(e)) {
        r_guide_learn(RPG_GUIDE_ALL);
        r_save_now();
    }
    kit_dialog_close(welcome);
}

static void first_journey(void) {
    welcome = r_character_dialog(TR("Il primo viaggio", "Your first journey"),
        TR("Apri Mappa e raggiungi i Prati di Lumen.\nLa guida ti accompagna fino alla prima stanza della Cripta.",
           "Open Map and head to Lumen Meadows.\nThe guide takes you to the first room of the Crypt."), NULL);
    lv_obj_add_event_cb(welcome, welcome_deleted, LV_EVENT_DELETE, NULL);
    r_character_button_style(kit_dialog_button(welcome, TR("Partiamo", "Let's go"), COL_BTN_OK, welcome_close, 0), true);
    r_character_button_style(kit_dialog_button(welcome, TR("Salta guida", "Skip guide"), COL_PANEL_HI, welcome_close, 1), false);
}

void r_go(int screen) {
    if (screen == R_CLASS && (R.screen == R_TOWN || R.screen == R_HERO || R.screen == R_SKILLS))
        R.return_screen = R.screen == R_TOWN ? R_TOWN : R_HERO;
    R.screen = screen;
    switch (screen) {
    case R_TITLE: scr_title(); break;
    case R_SAVE_ERROR: kit_save_error_screen(); break;
    case R_CREATE: scr_create(); break;
    case R_LANTERN_HOME: scr_lantern_home(); break;
    case R_MAP: scr_map(); break;
    case R_ZONE: scr_zone(); break;
    case R_BATTLE: scr_battle(); break;
    case R_DUNGEON: scr_dungeon(); break;
    case R_HERO: scr_hero(); break;
    case R_SKILLS: scr_skills(); break;
    case R_CLASS: scr_class(); break;
    case R_CLASS_FAMILIES: scr_class_families(); break;
    case R_CLASS_ATLAS: scr_class_atlas(); break;
    case R_EQUIP: scr_equip(); break;
    case R_BAG: scr_bag(); break;
    case R_SHOP: scr_shop(); break;
    case R_FORGE: scr_forge(); break;
    case R_QUESTS: scr_quests(); break;
    case R_TOWN: scr_town(); break;
    case R_SERVICES: scr_services(); break;
    case R_LANTERN: scr_lantern(); break;
    default: scr_town(); break;
    }
}

static void on_go(lv_event_t *e) { r_go((int)(intptr_t)lv_event_get_user_data(e)); }

lv_obj_t *r_back(lv_obj_t *parent, int screen) {
    return r_character_button(parent, TR("Indietro", "Back"), CX, 423, 136, 44, false, on_go, screen);
}

/* ---- Title ----------------------------------------------------------------------- */
static lv_obj_t *dlg;
static void close_dlg(lv_event_t *e) { (void)e; kit_dialog_close(dlg); dlg = NULL; }

static void on_lang(lv_event_t *e) {
    wf_lang = (uint8_t)(intptr_t)lv_event_get_user_data(e);
    r_go(R_TITLE);
}

void scr_title(void) {
    lv_obj_t *s = kit_screen(&classic_lumen_town);
    kit_dim(s, 48);
    r_character_panel(s, CX, 140, 302, 119);
    lv_obj_t *t = kit_label(s, &ln_font_title, RC_GOLD, "POCKET\nWAYFARER", CX, 140);
    lv_obj_set_style_text_line_space(t, 7, 0);
    r_character_button(s, TR("Nuova avventura", "New adventure"), CX, 319, 238, 59, true, on_go, R_CREATE);
    r_character_button(s, "Italiano", CX - 65, 388, 120, 48, !wf_lang, on_lang, 0);
    r_character_button(s, "English", CX + 65, 388, 120, 48, wf_lang, on_lang, 1);
}

/* ---- Hero creation ------------------------------------------------------------------- */
enum { CS_CLASS, CS_RACE, CS_SKIN, CS_HAIR, CS_COLOR, CS_EYES, CS_BODY, CS_NAME, CS_COUNT };
static rpg_new_hero draft;
static int cstep;
static lv_obj_t *c_hero, *c_title, *c_value, *c_blurb, *c_next;
static uint32_t c_blink;

static const uint8_t start_weapon[FAM_COUNT] = {IT_SWORD, IT_STAFF, IT_BOW, IT_DAGGER, IT_MACE, IT_KNUCKLE, IT_HAMMER, IT_SCYTHE};
static const uint8_t start_off[FAM_COUNT] = {IT_SHIELD, IT_TOME, IT_QUIVER, IT_CHARM, IT_SHIELD, IT_CHARM, IT_SHIELD, IT_TOME};

static void draft_look(hero_look *l) {
    memset(l, 0, sizeof *l);
    l->race = draft.race; l->skin = draft.skin; l->eyes = draft.eyes; l->hair = draft.hair;
    l->hair_color = draft.hair_color; l->body = draft.body; l->fam = draft.cls; l->tier = 0; l->class_id = draft.cls;
    l->weapon = start_weapon[draft.cls]; l->off = start_off[draft.cls]; l->head = 0xff;
}

static void random_name(void) {
    static const char *const a[] = {"Ar", "Bel", "Cor", "Dan", "El", "Fen", "Gal", "Il", "Kael", "Lor", "Mir", "Nym",
                                    "Or", "Ser", "Tal", "Val", "Wyn", "Zel", "Ae", "Ro"};
    static const char *const b[] = {"an", "ia", "or", "en", "is", "ar", "wyn", "eth", "us", "a", "ion", "dra"};
    uint32_t r = wf_platform_random();
    snprintf(draft.name, sizeof draft.name, "%s%s", a[r % 20], b[(r >> 8) % 12]);
}

static lv_obj_t *c_progress;
static void draw_creation(void);

static void create_refresh(void) {
    static const wf_text steps[CS_COUNT] = {{"Razza", "Race"}, {"Carnagione", "Skin"}, {"Capelli", "Hair"},
                                            {"Colore capelli", "Hair colour"}, {"Occhi", "Eyes"}, {"Viso", "Face"}, {"Nome", "Name"}};
    static const wf_text hair[6] = {{"Corti", "Short"}, {"A punta", "Spiky"}, {"Lunghi", "Long"},
                                    {"Coda", "Ponytail"}, {"Caschetto", "Bob"}, {"Trecce", "Braids"}};
    static const wf_text eyes[4] = {{"Nocciola", "Hazel"}, {"Azzurri", "Blue"}, {"Verdi", "Green"}, {"Viola", "Violet"}};
    char buf[96];
    if (cstep == CS_CLASS) snprintf(buf, sizeof buf, "%s", TR("Scegli la classe", "Choose your class"));
    else snprintf(buf, sizeof buf, "%s  ·  %d/%d", TX(steps[cstep - 1]), cstep, CS_COUNT - 1);
    lv_label_set_text(c_title, buf);
    lv_bar_set_value(c_progress, cstep, LV_ANIM_OFF);
    const char *blurb = "";
    switch (cstep) {
    case CS_RACE: lv_label_set_text(c_value, TX(rpg_race(draft.race)->name)); blurb = TX(rpg_race(draft.race)->blurb); break;
    case CS_SKIN: snprintf(buf, sizeof buf, "%d / 5", draft.skin + 1); lv_label_set_text(c_value, buf); break;
    case CS_HAIR: lv_label_set_text(c_value, TX(hair[draft.hair])); break;
    case CS_COLOR: snprintf(buf, sizeof buf, "%d / 8", draft.hair_color + 1); lv_label_set_text(c_value, buf); break;
    case CS_EYES: lv_label_set_text(c_value, TX(eyes[draft.eyes])); break;
    case CS_BODY: lv_label_set_text(c_value, draft.body ? TR("Ciglia lunghe", "Long lashes") : TR("Semplice", "Simple")); break;
    case CS_CLASS:
    {
        static const wf_text roles[FAM_COUNT] = {
            {"Spada e difesa", "Sword and defence"}, {"Magia elementale", "Elemental magic"},
            {"Frecce e distanza", "Ranged arrows"}, {"Pugnale e veleno", "Dagger and poison"},
            {"Cure e magia sacra", "Healing and holy magic"}, {"Tirapugni e raffiche", "Gauntlets and bursts"},
            {"Martello e bombe", "Hammer and bombs"}, {"Falce e maledizioni", "Scythe and curses"},
        };
        lv_label_set_text(c_value, TX(rpg_class(draft.cls)->name));
        blurb = TX(roles[draft.cls]);
        break;
    }
    default: lv_label_set_text(c_value, draft.name); blurb = TR("Tocca le frecce per un altro nome", "Tap the arrows for another name"); break;
    }
    lv_label_set_text(c_blurb, blurb);
    lv_label_set_text(lv_obj_get_child(c_next, 0), cstep == CS_CLASS || cstep == CS_NAME ? TR("Inizia", "Begin") : TR("Avanti", "Next"));
    hero_look l;
    draft_look(&l);
    hero_obj_set(c_hero, &l, HX_IDLE, 3);
}

static void on_cycle(lv_event_t *e) {
    int d = (int)(intptr_t)lv_event_get_user_data(e);
    switch (cstep) {
    case CS_RACE: draft.race = (uint8_t)((draft.race + RACE_COUNT + d) % RACE_COUNT); break;
    case CS_SKIN: draft.skin = (uint8_t)((draft.skin + 5 + d) % 5); break;
    case CS_HAIR: draft.hair = (uint8_t)((draft.hair + 6 + d) % 6); break;
    case CS_COLOR: draft.hair_color = (uint8_t)((draft.hair_color + 8 + d) % 8); break;
    case CS_EYES: draft.eyes = (uint8_t)((draft.eyes + 4 + d) % 4); break;
    case CS_BODY: draft.body ^= 1; break;
    case CS_CLASS: draft.cls = (uint8_t)((draft.cls + FAM_COUNT + d) % FAM_COUNT); break;
    default: random_name(); break;
    }
    create_refresh();
}

static void create_step(int direction) {
    if (direction < 0 && cstep == CS_CLASS) { r_go(R_TITLE); return; }
    if (direction == 1 && (cstep == CS_CLASS || cstep == CS_NAME)) {
        draft.lang = wf_lang;
        rpg_game_new(&R.g, &draft, r_now(), wf_platform_random());
        rpg_guide_reset(&R.g);
        R.loaded = true;
        r_save_now();
        r_go(R_TOWN);
        first_journey();
        return;
    }
    cstep += direction < 0 ? -1 : 1;
    draw_creation();
}

static void on_step(lv_event_t *e) {
    create_step((int)(intptr_t)lv_event_get_user_data(e));
}

static void draw_creation(void) {
    lv_obj_t *s = r_character_screen();
    c_title = kit_label(s, &ln_font_title, RC_GOLD, "", CX, 54);
    c_progress = kit_bar(s, CX, 79, 144, 6, RC_GOLD, 1, CS_COUNT - 1);
    if (cstep == CS_CLASS) {
        lv_obj_add_flag(c_progress, LV_OBJ_FLAG_HIDDEN);
        kit_label(s, &ln_font_body, RC_MUTED, TR("Usa le frecce per scegliere", "Use the arrows to choose"), CX, 86);
    }
    hero_look l;
    draft_look(&l);
    fx_shadow(s, CX, 252, 80);
    c_hero = hero_obj(s, &l, HX_IDLE, 3, CX, 172);
    r_character_panel(s, CX, 311, 356, 110);
    r_character_button(s, "<", 92, 300, 48, 48, false, on_cycle, -1);
    r_character_button(s, ">", 374, 300, 48, 48, false, on_cycle, 1);
    c_value = kit_label(s, &ln_font_title, RC_IVORY, "", CX, 285);
    c_blurb = kit_label(s, &ln_font_body, RC_MUTED, "", CX, 330);
    lv_obj_set_width(c_blurb, 222);
    lv_label_set_long_mode(c_blurb, LV_LABEL_LONG_WRAP);
    r_character_button(s, cstep == CS_CLASS ? TR("Aspetto", "Appearance") : TR("Indietro", "Back"),
                       CX - 75, 394, 139, 48, false, on_step, cstep == CS_CLASS ? 2 : -1);
    c_next = r_character_button(s, "", CX + 68, 394, 120, 48, true, on_step, 1);
    c_blink = lv_tick_get() + 2000;
    create_refresh();
}

void scr_create(void) {
    if (!draft.name[0]) {
        random_name();
        draft.skin = 1;
        draft.hair_color = (uint8_t)(wf_platform_random() % 8);
    }
    cstep = CS_CLASS;
    draw_creation();
}

void create_tick(void) {
    static uint32_t pose_at;
    if(lv_tick_get()-pose_at>=700) { pose_at=lv_tick_get();hero_obj_pose(c_hero,(pose_at/700)&1?HP_BREATH:HP_IDLE); }
    if ((int32_t)(lv_tick_get() - c_blink) < 0) return;
    hero_look l;
    draft_look(&l);
    static bool closed;
    closed = !closed;
    hero_obj_set(c_hero, &l, closed ? HX_BLINK : HX_IDLE, 3);
    c_blink = lv_tick_get() + (closed ? 140 : 2600);
}

/* ---- Town ---------------------------------------------------------------------------- */
static lv_obj_t *t_hero, *t_hp, *t_sp, *t_info, *t_needs, *t_hunt, *t_gift;
static uint32_t t_refresh, t_blink;

static void town_refresh(void) {
    rpg_game *g = &R.g;
    rpg_stats st;
    rpg_stats_get(g, &st);
    r_vitals_update(t_hp, t_sp, g->hero.hp, st.max_hp, g->hero.sp, st.max_sp);
    char buf[96];
    snprintf(buf, sizeof buf, "%s · Lv %d\n%s", g->hero.name, g->hero.level, TX(rpg_class(g->hero.cls)->name));
    lv_label_set_text(t_info, buf);
    snprintf(buf, sizeof buf, TR("Stamina %d · %lu oro", "Stamina %d · %lu gold"),
             g->hero.stamina, (unsigned long)g->gold);
    lv_label_set_text(t_needs, buf);
    if (g->hunt.active) {
        char d[24];
        rpg_haul h;
        rpg_hunt_preview(g, r_now(), &h);
        snprintf(buf, sizeof buf, TR("Caccia: %s · %lu mostri", "Hunting: %s · %lu kills"),
                 r_fmt_time(h.minutes * 60u, d, sizeof d), (unsigned long)h.kills);
        lv_label_set_text(lv_obj_get_child(t_hunt, 0), buf);
        lv_obj_remove_flag(t_hunt, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(t_needs, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(t_hunt, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(t_needs, LV_OBJ_FLAG_HIDDEN);
    }
}

static void on_gift(lv_event_t *e) {
    (void)e;
    int item;
    int gold = rpg_daily_claim(&R.g, &item);
    if (!gold) return;
    char body[128];
    snprintf(body, sizeof body, TR("Giorno %d di fila!\n+%d oro, %s", "Day %d in a row!\n+%d gold, %s"), R.g.streak, gold,
             TX(rpg_consumable(item)->name));
    lv_obj_add_state(t_gift, LV_STATE_DISABLED);
    dlg = r_character_dialog(TR("Regalo del giorno", "Daily gift"), body, ri(RI_GIFT));
    r_character_button_style(kit_dialog_button(dlg, TR("Grazie!", "Thanks!"), COL_BTN_OK, close_dlg, 0), true);
    r_dirty();
}

static void on_collect(lv_event_t *e) {
    (void)e;
    rpg_haul h;
    int status = rpg_hunt_collect(&R.g, r_now(), &h);
    if (status != RPG_OK) {
        kit_toast(status == RPG_ERR_BAG ? TR("Fai spazio nello zaino: il bottino ti aspetta", "Make room in your bag: your haul is safe") : rpg_err(status), ri(RI_BAG));
        return;
    }
    char body[220], d[24];
    int n = snprintf(body, sizeof body, TR("%s di caccia, %lu mostri.\n+%lu PE  +%lu oro", "%s of hunting, %lu kills.\n+%lu XP  +%lu gold"),
                     r_fmt_time(h.minutes * 60u, d, sizeof d), (unsigned long)h.kills, (unsigned long)h.xp, (unsigned long)h.gold);
    if (h.nitems) n += snprintf(body + n, sizeof body - (size_t)n, TR("\n%d oggetti trovati", "\n%d items found"), h.nitems);
    if (h.gems) n += snprintf(body + n, sizeof body - (size_t)n, TR("\n%d gemme d'anima!", "\n%d soul gems!"), h.gems);
    if (h.levels) n += snprintf(body + n, sizeof body - (size_t)n, TR("\nLivello %d!", "\nLevel %d!"), R.g.hero.level);
    static const wf_text why[4] = {{"", ""}, {"\n(stamina finita)", "\n(out of stamina)"}, {"\n(aveva fame)", "\n(got hungry)"},
                                   {"\n(nemici troppo forti)", "\n(foes too strong)"}};
    if (h.stopped) snprintf(body + n, sizeof body - (size_t)n, "%s", TX(why[h.stopped & 3]));
    dlg = kit_dialog(TR("Bentornato!", "Welcome back!"), body, ri(RI_TROPHY));
    kit_dialog_button(dlg, "Ok", COL_BTN_OK, close_dlg, 0);
    r_save_now();
    town_refresh();
}

static void on_inn_rest(lv_event_t *e) {
    kit_dialog_close(dlg);
    dlg = NULL;
    int r = rpg_inn(&R.g);
    kit_toast(r == RPG_OK ? TR("Riposato! PV e PM pieni", "Rested! HP and SP full") : rpg_err(r), ri(RI_BED));
    if (r == RPG_OK) r_dirty();
    (void)e;
}

static void on_eat(lv_event_t *e) {
    int c = (int)(intptr_t)lv_event_get_user_data(e);
    kit_dialog_close(dlg);
    dlg = NULL;
    int r = rpg_use_consumable(&R.g, c);
    if (r == RPG_ERR_NONE) {
        r = rpg_buy(&R.g, c, 1);
        if (r == RPG_OK) r = rpg_use_consumable(&R.g, c);
    }
    kit_toast(r == RPG_OK ? TR("Gnam!", "Yum!") : rpg_err(r), &rpg_cons_icons[c]);
    if (r == RPG_OK) r_dirty();
}

static void on_inn(lv_event_t *e) {
    (void)e;
    char body[160];
    snprintf(body, sizeof body,
             TR("Letto caldo: PV/PM pieni, +50 stamina (%lu oro).\nOppure un pasto (se non ne hai, lo compri).",
                "A warm bed: full HP/SP, +50 stamina (%lu gold).\nOr a meal (bought if you have none)."),
             (unsigned long)rpg_inn_price(&R.g));
    dlg = r_character_dialog(TR("Locanda", "Inn"), body, ri(RI_BED));
    r_character_button_style(kit_dialog_button(dlg, TR("Dormi", "Sleep"), COL_BTN, on_inn_rest, 0), true);
    r_character_button_style(kit_dialog_button(dlg, TR("Pane", "Bread"), COL_BTN_ALT, on_eat, CO_BREAD), false);
    r_character_button_style(kit_dialog_button(dlg, TR("Stufato", "Stew"), COL_BTN_ALT, on_eat, CO_STEW), false);
    r_character_button_style(kit_dialog_button(dlg, TR("Torta", "Pie"), COL_BTN_ALT, on_eat, CO_PIE), false);
    r_character_button_style(kit_dialog_button(dlg, TR("Chiudi", "Close"), COL_PANEL_HI, close_dlg, 0), false);
}

static void scr_services(void) {
    lv_obj_t *s = r_character_screen();
    r_character_panel(s, CX, 81, 282, 52);
    kit_label(s, &ln_font_title, RC_GOLD, TR("Servizi del borgo", "Village services"), CX, 81);
    r_character_button(s, TR("Bottega", "Shop"), 153, 156, 144, 52, false, on_go, R_SHOP);
    r_character_button(s, TR("Forgia", "Forge"), 313, 156, 144, 52, false, on_go, R_FORGE);
    r_character_button(s, TR("Locanda", "Inn"), 153, 220, 144, 52, false, on_inn, 0);
    r_character_button(s, TR("Diario", "Journal"), 313, 220, 144, 52, false, on_go, R_QUESTS);
    t_gift = r_character_button(s, TR("Regalo del giorno", "Daily gift"), CX, 284, 194, 52,
                                !R.g.daily_claimed, on_gift, 0);
    if (R.g.daily_claimed) lv_obj_add_state(t_gift, LV_STATE_DISABLED);
    r_character_button(s, ln_active(&R.g.lantern) ? TR("Riprendi spedizione", "Resume expedition") : TR("Spedizione extra", "Side expedition"),
                       CX, 348, 234, 48, false, on_go, R_LANTERN_HOME);
    r_back(s, R_TOWN);
}

void scr_town(void) {
    if (R.g.run.active) { r_go(R_DUNGEON); return; }
    bool night = r_hour() < 7 || r_hour() >= 20;
    lv_obj_t *s = kit_screen(&classic_lumen_town);
    if (night) kit_dim(s, 74);
    r_vitals_arcs(s, &t_hp, &t_sp, true);
    r_character_panel(s, CX, 91, 316, 88);
    kit_label(s, &ln_font_title, RC_GOLD, TR("Borgo Lanterna", "Lantern Hollow"), CX, 65);
    t_info = kit_label(s, &ln_font_body, RC_IVORY, "", CX, 106);
    lv_obj_set_style_text_line_space(t_info, -2, 0);
    hero_look l;
    hero_look_from_game(&l, &R.g);
    fx_shadow(s, CX, 281, 82);
    t_hero = hero_obj(s, &l, HX_IDLE, 3, CX, 281-hero_foot_offset(&l,3));
    if(!hero_uses_rig(&l))kit_bob(t_hero, 3, 1500);
    t_needs = kit_label(s, &ln_font_body, RC_IVORY, "", CX, 303);
    t_hunt = r_character_button(s, "", CX, 302, 300, 36, true, on_collect, 0);
    r_character_button(s, TR("Mappa", "Map"), 149, 346, 150, 47, true, on_go, R_MAP);
    r_character_button(s, TR("Classe", "Class"), 317, 346, 150, 47, false, on_go, R_CLASS);
    r_character_button(s, TR("Eroe", "Hero"), 139, 398, 86, 44, false, on_go, R_HERO);
    r_character_button(s, TR("Equip", "Gear"), CX, 398, 86, 44, false, on_go, R_EQUIP);
    r_character_button(s, TR("Servizi", "Services"), 327, 398, 86, 44, false, on_go, R_SERVICES);
    t_refresh = 0;
    t_blink = lv_tick_get() + 2500;
    town_refresh();
}

void town_tick(void) {
    uint32_t t = lv_tick_get();
    static uint32_t pose_at;
    if(t-pose_at>=700) { pose_at=t;hero_obj_pose(t_hero,(t/700)&1?HP_BREATH:HP_IDLE); }
    if ((int32_t)(t - t_blink) >= 0) {
        hero_look l;
        hero_look_from_game(&l, &R.g);
        static bool closed;
        closed = !closed;
        hero_obj_set(t_hero, &l, closed ? HX_BLINK : HX_IDLE, 3);
        t_blink = t + (closed ? 140 : 2800);
    }
    if (t - t_refresh > 1000) {
        t_refresh = t;
        town_refresh();
    }
}

/* ---- App interface ---------------------------------------------------------------- */
const char *wf_app_save_key(void) { return "rpg"; }
size_t wf_app_save_max(void) { return rpg_save_size(); }

void wf_app_start_storage_error(void) {
    memset(&R, 0, sizeof R);
    r_go(R_SAVE_ERROR);
}

void wf_app_start(const uint8_t *save, size_t len) {
    memset(&R, 0, sizeof R);
    if (save && rpg_save_decode(save, len, &R.g)) {
        R.loaded = true;
        rpg_tick(&R.g, r_now());
        wf_platform_brightness(R.g.brightness);
        /* A sudden power cut can restore an unpaused committed checkpoint.
         * Never start consuming a timing window while the player is booting. */
        if (R.g.lantern.state >= LN_CHOOSE && R.g.lantern.state <= LN_IMPACT)
            R.g.lantern.paused = 1;
        if (R.g.classic.active == 2) {
            int outcome = R.g.classic.outcome;
            bool dungeon = R.g.classic.dungeon;
            R.zone = R.g.classic.zone;
            rpg_classic_cancel(&R.g);
            if (dungeon) r_after_dungeon_battle(outcome);
            else { r_save_now(); r_go(outcome == B_LOST ? R_TOWN : R_ZONE); }
        } else {
            r_go(R.g.run.active ? R_DUNGEON : R_TOWN);
            if (R.screen == R_DUNGEON) r_recover_dungeon_navigation();
        }
    } else if (save || len) {
        r_go(R_SAVE_ERROR);
    } else {
        draft = (rpg_new_hero){0};
        r_go(R_TITLE);
    }
    R.last_tick_s = r_now();
}

void wf_app_tick(void) {
    uint32_t t = r_now();
    if (R.loaded && t != R.last_tick_s) {
        R.last_tick_s = t;
        if (rpg_tick(&R.g, t)) R.dirty = true;
        if (R.dirty && (R.save_due_s ? t >= R.save_due_s : t - R.last_save_s >= 300)) r_save_now();
    }
    switch (R.screen) {
    case R_LANTERN_HOME: lantern_tick(); break;
    case R_TOWN: town_tick(); break;
    case R_LANTERN: lantern_tick(); break;
    case R_BATTLE: battle_tick(); break;
    case R_CREATE: create_tick(); break;
    default: break;
    }
}

bool wf_app_key(int key) {
    if (key >= WF_KEY_BOOT_SHORT && key <= WF_KEY_BOOT_DOWN) lv_display_trigger_activity(NULL);
    if (R.screen == R_CLASS_ATLAS) return class_atlas_key(key);
    if (R.screen == R_CLASS || R.screen == R_CLASS_FAMILIES) return class_family_key(key);
    if (R.screen == R_LANTERN || R.screen == R_LANTERN_HOME) return lantern_key(key);
    if (R.screen == R_BATTLE && battle_key(key)) return true;
    if (key == WF_KEY_BOOT_SHORT || key == WF_KEY_BOOT_LONG) {
        if (R.screen == R_CREATE) { create_step(-1); return true; }
        if (!R.loaded) return false;
        if (R.screen == R_TOWN && welcome) { welcome_close(NULL); return true; }
        if (R.screen == R_DUNGEON || R.screen == R_BATTLE || R.screen == R_TOWN) return true;
        if ((R.screen == R_BAG || R.screen == R_EQUIP || R.screen == R_SHOP) && r_items_close_dialog()) return true;
        if (R.screen == R_SKILLS) r_go(R_HERO);
        else if (R.screen == R_HERO || R.screen == R_EQUIP) r_go(R_TOWN);
        else if (R.screen == R_BAG) r_go(R_EQUIP);
        else if (R.screen == R_ZONE) r_go(R_MAP);
        else if (R.screen == R_SHOP && R.shop_in_dungeon) r_go(R_DUNGEON);
        else if (R.screen == R_MAP || R.screen == R_SHOP || R.screen == R_FORGE || R.screen == R_QUESTS)
            r_go(R_TOWN);
        else r_go(R_TOWN);
        return true;
    }
    return false;
}

void wf_app_link_rx(const uint8_t from[6], const uint8_t *data, size_t len) { (void)from; (void)data; (void)len; }
void wf_app_flush_save(void) { lantern_suspend(); r_classic_suspend(); if (R.dirty) r_save_now(); }
bool wf_app_busy(void) { return R.screen == R_BATTLE || R.screen == R_CREATE ||
    (R.screen == R_LANTERN && R.g.lantern.state >= LN_CHOOSE &&
     R.g.lantern.state <= LN_IMPACT && !R.g.lantern.paused); }
void wf_app_wake(void) {
    if (R.screen == R_TOWN) town_refresh();
    lantern_wake();
    r_classic_wake();
}
