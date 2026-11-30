/* RPG battle screen. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "rui.h"
#include "art/crypt_art.h"
#include "art/ember_art.h"
#include "art/lumen_art.h"
#include "art/shore_art.h"
#include "art/sky_art.h"
#include "art/wood_art.h"

enum { PH_INTRO, PH_CHOOSE, PH_SKILLS, PH_RING, PH_ANIM, PH_TELEGRAPH, PH_PARRY, PH_END };
enum { AFTER_HERO, AFTER_NEXT_FOE, AFTER_TELEGRAPH, AFTER_FOE, AFTER_ROUND };

static struct {
    rpg_battle b;
    rpg_foe start_foes[RPG_MAX_FOES];
    bool dungeon, boss, illustrated, combat_rig, striking;
    int phase, after;
    uint32_t phase_at, next_ev_at;
    int ev_index;
    int target,hero_y;
    rpg_action pending;
    bool skill_ring;
    lv_obj_t *scr, *foe_img[RPG_MAX_FOES], *foe_hit[RPG_MAX_FOES], *foe_bar[RPG_MAX_FOES], *foe_lbl[RPG_MAX_FOES], *marker;
    lv_obj_t *hero, *summon, *hp_arc, *sp_arc, *vitals, *info, *buttons[6], *skill_layer, *end_dlg, *item_dlg;
    int foe_x[RPG_MAX_FOES], foe_y[RPG_MAX_FOES], scale[RPG_MAX_FOES];
    ring_widget ring;
    parry_widget parry;
    hero_look look;
    uint32_t suspended_at, ready_until;
    bool suspended;
    int avatar_phase;
    uint32_t avatar_clock, strike_at;
} B;

#define HERO_X 124
#define HERO_Y (B.hero_y)
#define SUMMON_X (HERO_X - 49)
#define SUMMON_Y (HERO_Y + 48)

static const wf_sprite *foe_sprite(int species, bool windup) {
    if (species == SP_MIMIC) return &classic_crypt_mimic;
    if (species == SP_BONE_KING) return &classic_crypt_bone_king;
    static const wf_sprite *const illustrated_monsters[] = {
        classic_lumen_monsters, classic_shore_monsters, classic_wood_monsters, classic_ember_monsters,
        classic_sky_monsters,
    };
    for (unsigned i = 0; i < sizeof illustrated_monsters / sizeof illustrated_monsters[0]; i++) {
        const wf_sprite *art = &illustrated_monsters[i][species];
        if (art->px) return art;
    }
    return &rpg_monsters[species][windup];
}

void r_start_battle(const rpg_foe *foes, int n, bool dungeon, bool boss) {
    rpg_classic_begin(&R.g);
    R.g.classic.dungeon = (uint8_t)dungeon;
    R.g.classic.zone = (uint8_t)R.zone;
    memset(&B.b, 0, sizeof B.b);
    memcpy(B.start_foes, foes, sizeof(rpg_foe) * (size_t)n);
    int flags = (dungeon ? B_FLAG_DUNGEON : 0) | (boss ? B_FLAG_BOSS : 0);
    rpg_battle_start(&B.b, &R.g, foes, n, wf_platform_random(), flags);
    B.dungeon = dungeon;
    B.boss = boss;
    B.suspended = false; B.ready_until = 0;
    r_go(R_BATTLE);
    r_save_now();
}

static void phase(int p) { B.phase = p; B.phase_at = lv_tick_get(); }

static void set_info(const char *t) {
    if (!t) { lv_obj_add_flag(B.info, LV_OBJ_FLAG_HIDDEN); return; }
    lv_label_set_text(lv_obj_get_child(B.info, 0), t);
    lv_obj_remove_flag(B.info, LV_OBJ_FLAG_HIDDEN);
}

static void show_choice_info(void) {
    if (B.target < 0) { set_info(NULL); return; }
    const rpg_foe *f = &B.b.foe[B.target];
    int intent = rpg_foe_intent(f);
    if (intent >= 0) {
        const bool stunned = f->status == STS_STUN || f->status == STS_FREEZE;
        const bool slam = !stunned && intent == FOE_HEAVY;
        const char *hint = TR("Rimbalzo in arrivo", "Bounce incoming");
        if (slam) hint = TR("Schianto in arrivo!", "Slam incoming!");
        if (stunned) hint = TR("Salta il prossimo turno", "Skips the next turn");
        if (B.illustrated) {
            r_character_button_style(B.buttons[0], !slam);
            r_character_button_style(B.buttons[3], slam);
        }
        char buf[72];
        snprintf(buf, sizeof buf, "%s\n%s", TX(rpg_species(f->species)->name), hint);
        set_info(buf);
    } else if (f->species == SP_BLUE_SLIME) {
        set_info(TR("Gelatino blu\nCura i feriti", "Blue Slime\nHeals wounded allies"));
    } else if (rpg_guide_needs(&R.g, RPG_GUIDE_RING) && !R.g.auto_battle) {
        set_info(TR("Inizia con Attacco", "Start with Attack"));
    } else set_info(B.illustrated ? TX(rpg_species(f->species)->name) : NULL);
}
static const char *ring_prompt(void) {
    return rpg_guide_needs(&R.g, RPG_GUIDE_RING)
        ? TR("Scintilla nell’arco\nTocca o BOOT", "Spark in the arc\nTap or BOOT")
        : TR("Tocca sull'arco dorato!", "Tap on the golden arc!");
}
static const char *parry_prompt(void) {
    return rpg_guide_needs(&R.g, RPG_GUIDE_PARRY)
        ? TR("Onda sullo scudo\nTocca o BOOT", "Wave hits the shield\nTap or BOOT")
        : TR("Para: tocca quando l'onda arriva!", "Parry: tap when the wave lands!");
}
static bool waiting_for_input(void) {
    if (B.suspended) return true;
    if (B.ready_until) {
        if ((int32_t)(lv_tick_get() - B.ready_until) < 0) return true;
        B.ready_until = 0;
        if (B.phase == PH_RING) set_info(ring_prompt());
        else if (B.phase == PH_PARRY) set_info(parry_prompt());
        else if (B.phase == PH_CHOOSE) show_choice_info();
    }
    return false;
}

static void update_vitals(void) {
    r_vitals_update(B.hp_arc, B.sp_arc, B.b.h.hp, B.b.h.st.max_hp, B.b.h.sp, B.b.h.st.max_sp);
    char buf[48];
    snprintf(buf, sizeof buf, "%s %ld/%ld\n%s %ld", TR("PV", "HP"), (long)B.b.h.hp, (long)B.b.h.st.max_hp, TR("PM", "SP"), (long)B.b.h.sp);
    lv_label_set_text(B.vitals, buf);
}

static void update_foe(int i) {
    const rpg_foe *f = &B.b.foe[i];
    kit_bar_set(B.foe_bar[i], f->hp, f->max_hp, true);
    if (f->hp <= 0) {
        if (B.foe_hit[i]) lv_obj_add_flag(B.foe_hit[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(B.foe_bar[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(B.foe_lbl[i], LV_OBJ_FLAG_HIDDEN);
    }
}

static void place_marker(void) {
    B.target = rpg_battle_target(&B.b, B.target);
    if (B.target < 0) { lv_obj_add_flag(B.marker, LV_OBJ_FLAG_HIDDEN); return; }
    lv_obj_remove_flag(B.marker, LV_OBJ_FLAG_HIDDEN);
    int h = (int)foe_sprite(B.b.foe[B.target].species, false)->h * B.scale[B.target];
    if (B.illustrated && h > 112)
        kit_pos(B.marker, B.foe_x[B.target] - 90, B.foe_y[B.target] - h / 2 + 34);
    else
        kit_pos(B.marker, B.foe_x[B.target], B.foe_y[B.target] - h / 2 - 14);
}

static void show_buttons(bool on) {
    for (int i = 0; i < 6; i++) {
        if (!B.buttons[i]) continue;
        if (on) lv_obj_remove_flag(B.buttons[i], LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(B.buttons[i], LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_remove_flag(B.buttons[5], LV_OBJ_FLAG_HIDDEN);    /* AUTO always visible */
}

/* ---- Animations --------------------------------------------------------------------- */
static void anim_tx(void *o, int32_t v) { lv_obj_set_style_translate_x(o, v, 0); }
static void anim_ty(void *o, int32_t v) { lv_obj_set_style_translate_y(o, v, 0); }
static void anim_opa(void *o, int32_t v) { lv_obj_set_style_opa(o, (lv_opa_t)v, 0); }

static void lunge(lv_obj_t *o, int dx, int dy) {
    if (R.g.lantern.reduced_motion) return;
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, o);
    lv_anim_set_duration(&a, 120);
    lv_anim_set_playback_duration(&a, 180);
    lv_anim_set_exec_cb(&a, anim_tx);
    lv_anim_set_values(&a, 0, dx);
    lv_anim_start(&a);
    lv_anim_set_exec_cb(&a, anim_ty);
    lv_anim_set_values(&a, 0, dy);
    lv_anim_start(&a);
}

static void fade_out(lv_obj_t *o) {
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, o);
    lv_anim_set_duration(&a, 500);
    lv_anim_set_exec_cb(&a, anim_opa);
    lv_anim_set_values(&a, 255, 0);
    lv_anim_start(&a);
}

static int tx(int who) { return who < 0 ? HERO_X : who == 3 ? SUMMON_X : B.foe_x[who]; }
static int ty(int who) { return who < 0 ? HERO_Y - 26 : who == 3 ? SUMMON_Y : B.foe_y[who] - 15; }

static uint32_t status_color(int s) {
    static const uint32_t c[STS_COUNT] = {COL_TEXT, 0xff7a2a, 0x9aff5a, 0x8ae8ff, 0xffe04a, 0xff4a5a, 0xc8a0ff, 0x8a8aa8};
    return c[s % STS_COUNT];
}

static void hero_face(int expr, int ms) {
    hero_obj_set(B.hero, &B.look, expr, 3);
    (void)ms;
}

static int play(const rpg_event *e) {
    char buf[48];
    switch (e->kind) {
    case EV_HIT:
    case EV_CRIT_HIT:
        if (e->actor < 0 || e->actor == 3) {
            if (e->actor < 0) {
                hero_obj_set_pose(B.hero,&B.look,HX_IDLE,3,HP_ATTACK);
                B.striking = B.combat_rig && !R.g.lantern.reduced_motion;
                B.strike_at = lv_tick_get();
            }
            lv_obj_t *t = B.foe_img[e->target];
            if (!B.combat_rig || e->actor == 3)
                lunge(e->actor == 3 && B.summon ? B.summon : B.hero,
                      (B.foe_x[e->target] - HERO_X) / 6, (B.foe_y[e->target] - HERO_Y) / 8);
            fx_sparks(B.scr, tx(e->target), ty(e->target) + 10, e->kind == EV_CRIT_HIT ? 0xffd060 : 0xfff0d0,
                      e->kind == EV_CRIT_HIT ? 10 : 5);
            if (e->kind == EV_CRIT_HIT && !B.combat_rig && !R.g.lantern.reduced_motion) {
                fx_flash(0xffffff, 150, 220);
                fx_shake(B.scr, 7, 320);
            }
            kit_flash(t, 0xffffff, 240);
            /* Keep the layer's idle bob independent from impact feedback on
             * calibrated fights. Translations on both axes can leave old
             * pixels in a partial redraw when the sprite is also recolored. */
            if (!B.combat_rig && !R.g.lantern.reduced_motion) kit_shake(t, e->kind == EV_CRIT_HIT ? 10 : 5);
            snprintf(buf, sizeof buf, "-%ld", (long)e->value);
            kit_float_text(B.scr, buf, e->kind == EV_CRIT_HIT ? COL_GOLD : COL_TEXT,
                           e->kind == EV_CRIT_HIT ? &wf_font_huge : &wf_font_big, tx(e->target), ty(e->target));
            if (e->kind == EV_CRIT_HIT) kit_float_text(B.scr, TR("CRITICO!", "CRITICAL!"), COL_GOLD, &wf_font_small, tx(e->target), ty(e->target) + 36);
            else if (e->effect == 1) kit_float_text(B.scr, TR("Superefficace!", "Super effective!"), COL_HUNGER, &wf_font_small, tx(e->target), ty(e->target) + 36);
            else if (e->effect == 2) kit_float_text(B.scr, TR("Resiste", "Resisted"), COL_DIM, &wf_font_small, tx(e->target), ty(e->target) + 36);
            if (e->skill != 0xff) kit_burst(B.scr, &rpg_skill_icons[rpg_skill(e->skill)->kind], tx(e->target), ty(e->target), 2);
            update_foe(e->target);
            return 420;
        }
        lunge(B.foe_img[e->actor], (HERO_X - B.foe_x[e->actor]) / 7, (HERO_Y - B.foe_y[e->actor]) / 7);
        if (e->quality == WF_Q_PERFECT) {
            hero_obj_set_pose(B.hero, &B.look, HX_IDLE, 3, HP_GUARD);
            fx_sparks(B.scr, HERO_X + 28, HERO_Y - 10, RC_GOLD, 5);
            return 420;
        }
        if (e->value) {
            fx_sparks(B.scr, HERO_X, HERO_Y - 10, 0xff6a4a, 5);
            if (!B.combat_rig && !R.g.lantern.reduced_motion && e->value * 5 > B.b.h.st.max_hp) {
                fx_shake(B.scr, 6, 280); fx_flash(0xff2a2a, 90, 200);
            }
        }
        lv_obj_set_style_image_recolor(B.hero, lv_color_hex(0xff4a4a), 0);
        kit_flash(B.hero, 0xff4a4a, 260);
        if (!B.combat_rig && !R.g.lantern.reduced_motion) kit_shake(B.hero, 6);
        hero_obj_set_pose(B.hero, &B.look, HX_HURT, 3, HP_HIT);
        snprintf(buf, sizeof buf, "-%ld", (long)e->value);
        kit_float_text(B.scr, buf, COL_BAD, &wf_font_big, HERO_X + 40, HERO_Y - 70);
        update_vitals();
        return 420;
    case EV_MISS:
        if (B.combat_rig && e->actor < 0) hero_obj_pose(B.hero, HP_IDLE);
        kit_float_text(B.scr, TR("Mancato", "Miss"), COL_DIM, &wf_font_small, tx(e->target), ty(e->target));
        return 300;
    case EV_HEAL:
        if (e->actor < 0) {
            if (e->value) snprintf(buf, sizeof buf, "+%ld", (long)e->value);
            else snprintf(buf, sizeof buf, "%s", TR("Curato", "Cured"));
            /* The hero's heal floats below the enemy levels on illustrated fields. */
            kit_float_text(B.scr, buf, COL_HP, &wf_font_big,
                           HERO_X + 32, HERO_Y - 12);
            kit_burst(B.scr, ri(RI_HEART), HERO_X, HERO_Y - 30, 3);
            hero_face(HX_HAPPY, 0);
            update_vitals();
        } else {
            snprintf(buf, sizeof buf, "+%ld", (long)e->value);
            kit_float_text(B.scr, buf, COL_HP, &wf_font_big, tx(e->target), ty(e->target));
            update_foe(e->target);
        }
        return 380;
    case EV_SP:
        snprintf(buf, sizeof buf, "+%ld %s", (long)e->value, TR("PM", "SP"));
        kit_float_text(B.scr, buf, 0x5aa0ff, &wf_font_small, HERO_X + 40, HERO_Y - 70);
        update_vitals();
        return 300;
    case EV_BUFF:
        kit_burst(B.scr, ri(RI_SPARKLE), HERO_X, HERO_Y - 30, 4);
        hero_face(HX_HAPPY, 0);
        return 380;
    case EV_STATUS:
        kit_float_text(B.scr, TX(rpg_status_name(e->effect)), status_color(e->effect), &wf_font_small,
                       e->target < 0 ? HERO_X : tx(e->target), (e->target < 0 ? HERO_Y - 100 : ty(e->target) + 30));
        return 300;
    case EV_DOT:
        snprintf(buf, sizeof buf, "-%ld", (long)e->value);
        kit_float_text(B.scr, buf, status_color(e->effect), &wf_font_small, e->target < 0 ? HERO_X : tx(e->target),
                       e->target < 0 ? HERO_Y - 80 : ty(e->target));
        if (e->target < 0) update_vitals(); else update_foe(e->target);
        return 320;
    case EV_DODGE:
        lunge(B.hero, -40, 0);
        kit_float_text(B.scr, TR("Schivato!", "Dodged!"), COL_ENERGY, &wf_font_big, HERO_X, HERO_Y - 90);
        return 380;
    case EV_COUNTER:
        lunge(B.hero, (B.foe_x[e->target] - HERO_X) / 6, (B.foe_y[e->target] - HERO_Y) / 8);
        snprintf(buf, sizeof buf, TR("Contrattacco -%ld", "Counter -%ld"), (long)e->value);
        kit_float_text(B.scr, buf, COL_GOLD, &wf_font_small, tx(e->target), ty(e->target));
        kit_flash(B.foe_img[e->target], 0xffffff, 240);
        update_foe(e->target);
        return 420;
    case EV_KO:
        if (e->actor >= 0 && e->actor < RPG_MAX_FOES) {
            fx_sparks(B.scr, tx(e->actor), ty(e->actor) + 20, 0xc8a0ff, 12);
            fade_out(B.foe_img[e->actor]);
            update_foe(e->actor);
            place_marker();
        } else if (e->actor < 0) {
            hero_face(HX_HURT, 0);
        }
        return 450;
    case EV_SUMMON:
        if (!B.summon) {
            int species = rpg_skill(e->skill)->element == EL_DARK ? SP_SKELETON : SP_WOLF;
            const wf_sprite *sp = foe_sprite(species, false);
            B.summon = kit_img(B.scr, sp, 1, SUMMON_X, SUMMON_Y);
            lv_obj_move_to_index(B.summon, lv_obj_get_index(B.hero));
        }
        lv_obj_set_style_opa(B.summon, 255, 0);
        kit_flash(B.summon, 0xffffff, 400);
        return 450;
    case EV_SUMMON_HIT:
        if (B.summon) lunge(B.summon, (B.foe_x[e->target] - SUMMON_X) / 6, (B.foe_y[e->target] - SUMMON_Y) / 8);
        kit_flash(B.foe_img[e->target], 0xffffff, 240);
        snprintf(buf, sizeof buf, "-%ld", (long)e->value);
        kit_float_text(B.scr, buf, COL_TEXT, &wf_font_big, tx(e->target), ty(e->target));
        update_foe(e->target);
        if (!B.b.h.summon_turns && B.summon) fade_out(B.summon);
        return 380;
    case EV_GUARD:
        hero_obj_set_pose(B.hero,&B.look,HX_IDLE,3,HP_GUARD);
        kit_burst(B.scr, ri(RI_SHIELD), HERO_X, HERO_Y - 30, 2);
        update_vitals();
        return 300;
    case EV_FLEE_OK:
        kit_float_text(B.scr, TR("Fuga riuscita!", "Got away!"), COL_TEXT, &wf_font_big, CX, 200);
        return 500;
    case EV_FLEE_FAIL:
        kit_float_text(B.scr, TR("Non riesci a fuggire!", "Can't escape!"), COL_BAD, &wf_font_small, HERO_X, HERO_Y - 90);
        return 400;
    case EV_EXTRA:
        kit_float_text(B.scr, TR("Azione extra!", "Extra action!"), COL_ENERGY, &wf_font_big, HERO_X, HERO_Y - 110);
        return 400;
    case EV_SKILL:
        snprintf(buf, sizeof buf, "%s", TX(rpg_skill(e->skill)->name));
        set_info(buf);
        update_vitals();
        return 250;
    case EV_NO_SP:
        kit_float_text(B.scr, TR("Non disponibile", "Not available"), COL_DIM, &wf_font_small, HERO_X, HERO_Y - 90);
        return 250;
    case EV_FOE_SKILL:
        return 0;
    case EV_FROZEN:
        kit_float_text(B.scr, TX(rpg_status_name(e->effect)), status_color(e->effect), &wf_font_small,
                       e->actor < 0 ? HERO_X : tx(e->actor), e->actor < 0 ? HERO_Y - 90 : ty(e->actor));
        return 380;
    default:
        return 0;
    }
}

static void play_events(int after) {
    B.after = after;
    B.ev_index = 0;
    B.next_ev_at = lv_tick_get() + 80;
    phase(PH_ANIM);
}

/* ---- End -------------------------------------------------------------------------------- */
static void on_end(lv_event_t *e) {
    (void)e;
    kit_dialog_close(B.end_dlg);
    B.end_dlg = NULL;
    int st = B.b.state;
    rpg_classic_cancel(&R.g);
    if (B.dungeon) { r_after_dungeon_battle(st); return; }
    r_save_now();
    r_go(st == B_LOST ? R_TOWN : R_ZONE);
}

static void finish(void) {
    phase(PH_END);
    show_buttons(false);
    set_info(NULL);
    rpg_loot loot;
    rpg_battle_finish(&R.g, &B.b, &loot);
    R.g.classic.active = 2;
    R.g.classic.outcome = B.b.state;
    char body[300], name[48];
    const char *title;
    const wf_sprite *ic = NULL;
    if (B.b.state == B_WON) {
        bool first_win = rpg_guide_needs(&R.g, RPG_GUIDE_WIN);
        r_guide_learn(RPG_GUIDE_WIN);
        hero_face(HX_HAPPY, 0);
        title = TR("Vittoria!", "Victory!");
        ic = ri(RI_TROPHY);
        int n = snprintf(body, sizeof body, TR("+%lu PE  +%lu PE classe\n+%lu oro", "+%lu XP  +%lu job XP\n+%lu gold"),
                         (unsigned long)loot.xp, (unsigned long)loot.job_xp, (unsigned long)loot.gold);
        if (first_win && !B.dungeon && R.zone == 0)
            n += snprintf(body + n, sizeof body - (size_t)n, "%s", TR("\nProssima tappa: Cripta dei Lumi.", "Next stop: Lantern Crypt."));
        for (int i = 0; i < loot.nitems && n < (int)sizeof body - 60; i++)
            n += snprintf(body + n, sizeof body - (size_t)n, "\n%s (%s)", rpg_item_name(&loot.items[i], name, sizeof name),
                          TX(rpg_rarity_name(loot.items[i].rarity)));
        if (loot.gem && n < (int)sizeof body) n += snprintf(body + n, sizeof body - (size_t)n, TR("\nGemma d'anima: %s!", "\nSoul gem: %s!"), TX(rpg_species(loot.gem - 1)->name));
        if (loot.cons[CO_ORE] && n < (int)sizeof body) n += snprintf(body + n, sizeof body - (size_t)n, TR("\nMinerale x%d", "\nOre x%d"), loot.cons[CO_ORE]);
        if (loot.levels && n < (int)sizeof body) n += snprintf(body + n, sizeof body - (size_t)n, TR("\nLIVELLO %d!", "\nLEVEL %d!"), R.g.hero.level);
        if (loot.job_levels && n < (int)sizeof body)
            snprintf(body + n, sizeof body - (size_t)n, TR("\nLivello classe %d!", "\nJob level %d!"), R.g.hero.job_level);
    } else if (B.b.state == B_LOST) {
        title = TR("Sconfitta", "Defeat");
        ic = ri(RI_SKULL);
        snprintf(body, sizeof body, "%s", TR("Sei crollato. Riposa alla locanda e riprova!", "You collapsed. Rest at the inn and try again!"));
    } else {
        title = TR("Fuga", "Escaped");
        snprintf(body, sizeof body, "%s", TR("Meglio tornare più forti.", "Better come back stronger."));
    }
    B.end_dlg = kit_dialog(title, body, ic);
    kit_dialog_button(B.end_dlg, TR("Continua", "Continue"), COL_BTN_OK, on_end, 0);
    r_save_now();
}

/* ---- Turn flow ------------------------------------------------------------------------------- */
static void hero_turn(void) {
    if (rpg_battle_over(&B.b)) { finish(); return; }
    hero_face(HX_IDLE, 0);
    if (B.b.h.status == STS_STUN || B.b.h.status == STS_FREEZE) {
        rpg_action a = {0};
        rpg_battle_hero(&B.b, &R.g, &a, 0);
        play_events(AFTER_HERO);
        return;
    }
    place_marker();
    show_choice_info();
    show_buttons(true);
    phase(PH_CHOOSE);
}

static void next_foe(void) {
    bool acting = rpg_battle_next_foe(&B.b);
    play_events(acting ? AFTER_NEXT_FOE : AFTER_ROUND);
}

static void after_events(void) {
    set_info(NULL);
    switch (B.after) {
    case AFTER_HERO:
        if (rpg_battle_over(&B.b)) finish();
        else if (B.b.state == B_HERO) hero_turn();
        else next_foe();
        break;
    case AFTER_NEXT_FOE: {
        int i = B.b.acting;
        kit_img_set(B.foe_img[i], foe_sprite(B.b.foe[i].species, true), B.scale[i]);
        if (B.illustrated) {
            lv_obj_set_style_image_recolor(B.foe_img[i], lv_color_hex(RC_GOLD), 0);
            lv_obj_set_style_image_recolor_opa(B.foe_img[i], 64, 0);
        }
        static const wf_text moves[] = {{"attacca", "attacks"}, {"colpo pesante!", "heavy blow!"}, {"raffica!", "flurry!"},
                                        {"soffio!", "breath!"}, {"si cura", "heals"}, {"maledizione!", "curse!"}};
        char buf[64];
        const rpg_foe *f = &B.b.foe[i];
        const char *move = TX(moves[B.b.foe_move % 6]);
        if (f->species == SP_SLIME_KING)
            move = B.b.foe_move == FOE_HEAVY ? TR("schianto!", "slam!") : TR("rimbalza", "bounces");
        snprintf(buf, sizeof buf, "%s: %s", TX(rpg_species(f->species)->name), move);
        set_info(buf);
        if (B.combat_rig) hero_obj_pose(B.hero, B.pending.kind == ACT_GUARD ? HP_GUARD : HP_IDLE);
        phase(PH_TELEGRAPH);
        break;
    }
    case AFTER_FOE:
        kit_img_set(B.foe_img[B.b.acting], foe_sprite(B.b.foe[B.b.acting].species, false), B.scale[B.b.acting]);
        if (B.illustrated) lv_obj_set_style_image_recolor_opa(B.foe_img[B.b.acting], 0, 0);
        if (rpg_battle_over(&B.b)) finish();
        else next_foe();
        break;
    default:   /* AFTER_ROUND */
        if (rpg_battle_over(&B.b)) finish();
        else hero_turn();
        break;
    }
}

static void do_hero(const rpg_action *a, int q) {
    show_buttons(false);
    rpg_battle_hero(&B.b, &R.g, a, q);
    play_events(AFTER_HERO);
}

static void on_ring_tap(lv_event_t *e) {
    (void)e;
    if (B.phase != PH_RING || waiting_for_input()) return;
    int q = ring_judge(&B.ring);
    if (q >= WF_Q_GOOD) r_guide_learn(RPG_GUIDE_RING);
    ring_close(&B.ring);
    set_info(NULL);
    if (B.illustrated) {
        lv_obj_set_width(B.info, 258);
        lv_obj_set_width(lv_obj_get_child(B.info, 0), 244);
        kit_pos(B.info, CX, 55);
        lv_obj_remove_flag(B.buttons[5], LV_OBJ_FLAG_HIDDEN);
    }
    /* Float the attack rating clear of the illustrated intent panel. */
    quality_popup(B.scr, q, CX, 354,
                  B.illustrated ? &ln_font_title : NULL);
    do_hero(&B.pending, q);
}

static bool needs_ring(const rpg_action *a) {
    if (a->kind == ACT_ATTACK) return true;
    if (a->kind != ACT_SKILL) return false;
    const rpg_skill_info *k = rpg_skill(a->skill);
    return k->kind <= SK_NOVA || k->kind == SK_MAGIC_MULTI || k->kind == SK_DRAIN || (k->kind == SK_DEBUFF && k->power);
}

static void act(const rpg_action *a) {
    B.pending = *a;
    B.pending.target = (uint8_t)(B.target < 0 ? 0 : B.target);
    if (R.g.auto_battle || !needs_ring(&B.pending)) {
        do_hero(&B.pending, WF_Q_GOOD);
        return;
    }
    wf_rng r;
    wf_rng_seed(&r, wf_platform_random());
    wf_ring ring;
    int lvl = 0;
    for (int i = 0; i < B.b.nfoes; i++) if (B.b.foe[i].level > lvl) lvl = B.b.foe[i].level;
    wf_ring_make(&ring, &r, B.b.h.st.timing * 3 + 10, lvl / 2, R.g.hero.morale);
    show_buttons(false);
    set_info(ring_prompt());
    if (B.illustrated) {
        lv_obj_set_width(B.info, 208);
        lv_obj_set_width(lv_obj_get_child(B.info, 0), 196);
        kit_pos(B.info, CX, 357);
        lv_obj_add_flag(B.buttons[5], LV_OBJ_FLAG_HIDDEN);
    }
    if (B.combat_rig) hero_obj_pose(B.hero, HP_WINDUP);
    ring_open(&B.ring, B.scr, &ring, on_ring_tap);
    if (B.illustrated) lv_obj_move_foreground(B.vitals);
    phase(PH_RING);
}

static void close_skills(void) {
    if (B.skill_layer) { lv_obj_delete(B.skill_layer); B.skill_layer = NULL; }
}

static void on_skill(lv_event_t *e) {
    int s = (int)(intptr_t)lv_event_get_user_data(e);
    close_skills();
    if (s < 0) { show_buttons(true); phase(PH_CHOOSE); return; }
    rpg_action a = {.kind = ACT_SKILL, .skill = (uint8_t)s};
    act(&a);
}

static void open_skills(void) {
    show_buttons(false);
    B.skill_layer = kit_dim(B.scr, 150);
    lv_obj_add_event_cb(B.skill_layer, on_skill, LV_EVENT_CLICKED, (void *)(intptr_t)-1);
    const rpg_hero_b *h = &B.b.h;
    int list[9], n = 0;
    for (int i = 0; i < h->nskills; i++) {
        int s = h->skills[i];
        if (rpg_skill(s)->kind != SK_PASSIVE && R.g.hero.skill[s]) list[n++] = i;
    }
    if (!n) {
        kit_label(B.skill_layer, &wf_font_small, COL_TEXT, TR("Nessuna abilità attiva:\nimparale dalla scheda Eroe", "No active skills:\nlearn them from the Hero sheet"), CX, CY);
    }
    for (int k = 0; k < n; k++) {
        int i = list[k], s = h->skills[i], lv = R.g.hero.skill[s];
        float ang = (-90.0f + 360.0f / (float)(n < 4 ? 4 : n) * (float)k) * 3.14159265f / 180.0f;
        int x = CX + (int)lroundf(140 * cosf(ang)), y = CY - 10 + (int)lroundf(140 * sinf(ang));
        bool ready = !h->cooldown[i] && h->sp >= rpg_skill_cost(s, lv);
        const rpg_skill_info *ki = rpg_skill(s);
        lv_obj_t *b = kit_round_button(B.skill_layer, &rpg_skill_icons[ki->kind], NULL, x, y, 66,
                                       ready ? (ki->element ? 0x8a5ae8 : COL_BTN) : 0x3a3a4a, ready ? on_skill : NULL, s);
        char buf[48];
        if (h->cooldown[i]) snprintf(buf, sizeof buf, "%s\n(%d)", TX(ki->name), h->cooldown[i]);
        else snprintf(buf, sizeof buf, "%s\n%d %s", TX(ki->name), rpg_skill_cost(s, lv), TR("PM", "SP"));
        lv_obj_t *l = kit_label(B.skill_layer, &wf_font_small, ready ? COL_TEXT : COL_DIM, buf, x, y + 50);
        lv_obj_set_style_bg_color(l, lv_color_hex(COL_PANEL), 0);
        lv_obj_set_style_bg_opa(l, 210, 0);
        lv_obj_set_style_radius(l, 6, 0);
        (void)b;
    }
    phase(PH_SKILLS);
}

static void on_item_pick(lv_event_t *e) {
    int c = (int)(intptr_t)lv_event_get_user_data(e);
    kit_dialog_close(B.item_dlg);
    B.item_dlg = NULL;
    if (c < 0 || !R.g.cons[c]) { if (c >= 0) kit_toast(rpg_err(RPG_ERR_NONE), NULL); return; }
    rpg_action a = {.kind = ACT_ITEM, .item = (uint8_t)c};
    act(&a);
}

static void auto_button_refresh(void) {
    if (B.illustrated) {
        lv_label_set_text(lv_obj_get_child(B.buttons[5], 0), R.g.auto_battle ? TR("Auto sì", "Auto on") : TR("Auto no", "Auto off"));
        r_character_button_style(B.buttons[5], R.g.auto_battle);
    } else {
        lv_obj_set_style_bg_grad_color(B.buttons[5], lv_color_hex(R.g.auto_battle ? COL_BTN_OK : COL_PANEL_HI), 0);
        lv_obj_set_style_bg_color(B.buttons[5], lv_color_hex(R.g.auto_battle ? 0x8ae8a0 : 0x4a5288), 0);
    }
}

static void on_button(lv_event_t *e) {
    if (waiting_for_input()) return;
    int which = (int)(intptr_t)lv_event_get_user_data(e);
    if (B.phase != PH_CHOOSE && which != 5) return;
    rpg_action a = {0};
    switch (which) {
    case 0: a.kind = ACT_ATTACK; act(&a); break;
    case 1: open_skills(); break;
    case 2: {
        char body[96];
        snprintf(body, sizeof body, TR("Pozioni %d · Gran pozioni %d\nEteri %d · Antidoti %d", "Potions %d · Hi-potions %d\nEthers %d · Antidotes %d"),
                 R.g.cons[CO_POTION], R.g.cons[CO_HIPOTION], R.g.cons[CO_ETHER], R.g.cons[CO_ANTIDOTE]);
        B.item_dlg = kit_dialog(TR("Zaino", "Bag"), body, ri(RI_BAG));
        kit_dialog_button(B.item_dlg, TR("Pozione", "Potion"), COL_BTN_ALT, on_item_pick, CO_POTION);
        kit_dialog_button(B.item_dlg, TR("Gran p.", "Hi-pot."), COL_BTN_ALT, on_item_pick, CO_HIPOTION);
        kit_dialog_button(B.item_dlg, TR("Etere", "Ether"), COL_BTN, on_item_pick, CO_ETHER);
        kit_dialog_button(B.item_dlg, TR("Antidoto", "Antidote"), COL_BTN_OK, on_item_pick, CO_ANTIDOTE);
        kit_dialog_button(B.item_dlg, "X", COL_PANEL_HI, on_item_pick, -1);
        break;
    }
    case 3: a.kind = ACT_GUARD; act(&a); break;
    case 4: a.kind = ACT_FLEE; act(&a); break;
    case 5:
        R.g.auto_battle ^= 1;
        auto_button_refresh();
        kit_toast(R.g.auto_battle ? TR("AUTO attivo", "AUTO on") : TR("AUTO spento", "AUTO off"), ri(RI_AUTO));
        r_dirty();
        break;
    }
}

static void on_foe(lv_event_t *e) {
    if ((B.illustrated && B.phase != PH_CHOOSE) || waiting_for_input()) return;
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    if (B.b.foe[i].hp <= 0) return;
    B.target = i;
    place_marker();
    if (rpg_foe_intent(&B.b.foe[i]) >= 0 || B.b.foe[i].species == SP_BLUE_SLIME) show_choice_info();
    else if (B.illustrated) set_info(TX(rpg_species(B.b.foe[i].species)->name));
}

static void on_parry_tap(lv_event_t *e) {
    (void)e;
    if (B.phase != PH_PARRY || waiting_for_input()) return;
    int q = parry_judge(&B.parry);
    if (q >= WF_Q_GOOD) r_guide_learn(RPG_GUIDE_PARRY);
    parry_close(&B.parry);
    char result[64];
    if (q == WF_Q_PERFECT) set_info(TR("Perfetta · Contrattacco", "Perfect · Counter"));
    else if (q == WF_Q_MISS) set_info(TR("Parata mancata", "Missed parry"));
    else {
        const char *rating = q == WF_Q_GOOD ? TR("Bene", "Good") : TR("Ottimo", "Great");
        snprintf(result, sizeof result, TR("%s · Danni -%d%%", "%s · Damage -%d%%"), rating, rpg_parry_block_pct(q));
        set_info(result);
    }
    if (B.illustrated) lv_obj_remove_flag(B.buttons[5], LV_OBJ_FLAG_HIDDEN);
    rpg_battle_foe(&B.b, q);
    play_events(AFTER_FOE);
}

/* ---- Screen --------------------------------------------------------------------------------- */
void scr_battle(void) {
    const rpg_zone_info *z = rpg_zone(R.g.run.active && B.dungeon ? R.g.run.zone : R.zone);
    int scene = B.dungeon ? RS_DUNGEON_CRYPT + z->dungeon_scene : RS_FIELD_MEADOW + z->field_scene;
    B.illustrated = r_scene_illustrated(scene);
    B.scr = r_scene(scene);
    memset(&B.ring, 0, sizeof B.ring);
    memset(&B.parry, 0, sizeof B.parry);
    B.summon = NULL;
    B.skill_layer = NULL;
    B.end_dlg = B.item_dlg = NULL;
    int n = B.b.nfoes;
    hero_look_from_game(&B.look, &R.g);
    B.combat_rig = hero_uses_rig(&B.look);
    B.striking = false;
    B.hero_y = B.combat_rig ? 216 : 230;
    /* Keep the roster opposite the player: a pair uses the front and rear
     * lanes, while a trio raises its middle enemy clear of the lower two. */
    static const int xs[3][3] = {{326, 0, 0}, {267, 375, 0}, {267, 323, 375}};
    static const int feet[3][3] = {{285, 0, 0}, {285, 246, 0}, {285, 164, 287}};
    for (int i = 0; i < n; i++) {
        const rpg_foe *f = &B.b.foe[i];
        const wf_sprite *sprite = foe_sprite(f->species, false);
        const int height_limit = n == 3 && i == 1 ? 41 : 46;
        B.scale[i] = (n > 1 && (sprite->w > 52 || sprite->h > height_limit)) ||
                     (n == 1 && (sprite->w > 106 || sprite->h > 95)) ? 1 : 2;
        B.foe_x[i] = xs[n - 1][i];
        int sh = sprite->h * B.scale[i];
        B.foe_y[i] = feet[n - 1][i] - sh / 2 + 4;
        fx_shadow(B.scr, B.foe_x[i], feet[n - 1][i], n >= 2 ? 70 : f->boss ? 150 : 100);
        B.foe_img[i] = kit_img(B.scr, sprite, B.scale[i], B.foe_x[i], B.foe_y[i]);
        lv_obj_t *hit = B.foe_hit[i] = lv_obj_create(B.scr);
        lv_obj_remove_style_all(hit);
        lv_obj_remove_flag(hit, LV_OBJ_FLAG_SCROLLABLE);
        int width = sprite->w * B.scale[i], height = sh < 62 ? 62 : sh;
        if (n > 1 && width > 104) width = 104;
        lv_obj_set_size(hit, width < 78 ? 78 : width, height + 8);
        kit_pos(hit, B.foe_x[i], feet[n - 1][i] - height / 2 + 4);
        lv_obj_add_flag(hit, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(hit, on_foe, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        if (!R.g.lantern.reduced_motion) {
            kit_bob(B.foe_img[i], 3, 1100 + i * 170);
            kit_fade_in(B.foe_img[i], 350, i * 120);
        }
        int by = B.foe_y[i] + sh / 2 + 10;
        B.foe_bar[i] = kit_bar(B.scr, B.foe_x[i], by, n > 1 ? 76 : 108, 9, COL_BAD, f->hp, f->max_hp);
        lv_obj_remove_flag(B.foe_bar[i], LV_OBJ_FLAG_CLICKABLE);
        char buf[24];
        snprintf(buf, sizeof buf, "%sLv%d", f->elite ? "\xe2\x98\x85" : "", f->level);
        B.foe_lbl[i] = kit_label(B.scr, &wf_font_small, f->elite ? COL_GOLD : COL_TEXT, buf, B.foe_x[i], by + 18);
    }
    fx_shadow(B.scr, HERO_X, HERO_Y + hero_foot_offset(&B.look,3), 90);
    B.hero = hero_obj(B.scr, &B.look, HX_IDLE, 3, HERO_X, HERO_Y);
    B.avatar_phase=-1;
    if(!B.combat_rig)kit_bob(B.hero, 3, 1500);
    r_vitals_arcs(B.scr, &B.hp_arc, &B.sp_arc, false);
    B.vitals = kit_label(B.scr, &wf_font_small, COL_TEXT, "", CX, 444);
    lv_obj_remove_flag(B.vitals, LV_OBJ_FLAG_CLICKABLE);
    /* Two compact 14px ink rows fit the circular footer even when HP/SP grow.
     * A single long line at y446 clipped the three-digit advanced profiles. */
    lv_obj_set_style_text_line_space(B.vitals,-8,0);
    B.marker = kit_img(B.scr, ri(RI_STAR), 2, 0, 0);
    if (!R.g.lantern.reduced_motion) kit_bob(B.marker, 5, 600);
    static const struct { int icon, x, y; uint32_t color; } btn[6] = {
        {RI_SWORD, 106, 355, 0xe8503a}, {RI_SPARKLE, 190, 355, 0x8a5ae8}, {RI_BAG, 276, 355, 0xa8783a},
        {RI_SHIELD, 360, 355, 0x3a7ae8}, {RI_RUN, 161, 401, COL_PANEL_HI}, {RI_AUTO, 305, 401, COL_PANEL_HI},
    };
    for (int i = 0; i < 6; i++) {
        if (B.illustrated) {
            static const wf_text names[] = {{"Attacco", "Attack"}, {"Abilità", "Skills"}, {"Zaino", "Bag"},
                                            {"Guardia", "Guard"}, {"Fuga", "Flee"}, {"Auto no", "Auto off"}};
            B.buttons[i] = r_character_button(B.scr, TX(names[i]), btn[i].x, btn[i].y,
                                               i == 5 ? 96 : 82, 41, i == 0, on_button, i);
            continue;
        }
        B.buttons[i] = kit_round_button(B.scr, ri(btn[i].icon), NULL, btn[i].x, btn[i].y, 44, btn[i].color, on_button, i);
        lv_obj_set_style_bg_color(B.buttons[i], lv_color_lighten(lv_color_hex(btn[i].color), 40), 0);
    }
    if (B.boss || B.dungeon) {
        lv_obj_delete(B.buttons[4]);
        B.buttons[4] = NULL;
    }
    if (B.illustrated) auto_button_refresh();
    else if (R.g.auto_battle) {
        lv_obj_set_style_bg_grad_color(B.buttons[5], lv_color_hex(COL_BTN_OK), 0);
        lv_obj_set_style_bg_color(B.buttons[5], lv_color_hex(0x8ae8a0), 0);
    }
    if (B.illustrated) {
        B.info = r_character_panel(B.scr, CX, 55, 258, 55);
        lv_obj_t *info = r_text(B.info, "", RC_IVORY, &ln_font_body);
        lv_obj_set_width(info, 244);
        lv_obj_set_style_text_align(info, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_line_space(info, -4, 0);
        lv_obj_center(info);
    } else B.info = kit_pill(B.scr, "", CX, 52);
    B.target = 0;
    place_marker();
    update_vitals();
    show_buttons(false);
    char buf[64];
    if (n == 1) snprintf(buf, sizeof buf, "%s!", TX(rpg_species(B.b.foe[0].species)->name));
    else snprintf(buf, sizeof buf, TR("%d nemici!", "%d foes!"), n);
    set_info(buf);
    phase(PH_INTRO);
}

void battle_tick(void) {
    uint32_t t = lv_tick_get();
    if (waiting_for_input()) return;
    if (B.striking && t - B.strike_at >= 160) {
        hero_obj_pose(B.hero, HP_RECOVER);
        B.striking = false;
    }
    if(B.phase==PH_CHOOSE || B.phase==PH_RING || B.phase==PH_PARRY) {
        uint32_t clock = B.phase == PH_PARRY ? t - B.phase_at >= 140 : t / 700;
        if (B.avatar_phase != B.phase ||
            ((B.phase == PH_CHOOSE || (B.combat_rig && B.phase == PH_PARRY)) && B.avatar_clock != clock)) {
            int pose = B.phase == PH_RING ? (B.combat_rig ? HP_WINDUP : HP_ATTACK)
                     : B.phase == PH_PARRY ? (B.combat_rig && !clock && B.pending.kind != ACT_GUARD ? HP_GUARD_ENTRY : HP_GUARD)
                     : clock & 1u ? HP_BREATH : HP_IDLE;
            hero_obj_pose(B.hero, pose);
        }
        B.avatar_clock=clock;
    }
    B.avatar_phase=B.phase;
    switch (B.phase) {
    case PH_INTRO:
        if (t - B.phase_at > 900) { set_info(NULL); hero_turn(); }
        break;
    case PH_CHOOSE:
        if (R.g.auto_battle && t - B.phase_at > 350) {
            rpg_action a;
            rpg_battle_auto(&B.b, &R.g, &a);
            a.target = (uint8_t)(a.kind == ACT_SKILL && B.target >= 0 ? B.target : a.target);
            B.target = a.target;
            place_marker();
            B.pending = a;
            do_hero(&a, WF_Q_GOOD);
        }
        break;
    case PH_RING:
        ring_update(&B.ring);
        if (ring_expired(&B.ring)) on_ring_tap(NULL);
        break;
    case PH_ANIM:
        if ((int32_t)(t - B.next_ev_at) < 0) break;
        if (B.ev_index < B.b.ev_count) {
            int d = play(&B.b.ev[B.ev_index++]);
            if (R.g.auto_battle) d = d * 2 / 3;
            B.next_ev_at = t + (uint32_t)d;
        } else {
            after_events();
        }
        break;
    case PH_TELEGRAPH:
        if (t - B.phase_at > (R.g.auto_battle ? 350u : 650u)) {
            if (B.b.foe_dodge || R.g.auto_battle || B.b.foe_move == FOE_HEAL) {
                rpg_battle_foe(&B.b, WF_Q_GOOD);
                play_events(AFTER_FOE);
                break;
            }
            set_info(parry_prompt());
            wf_rng r;
            wf_rng_seed(&r, wf_platform_random());
            wf_parry p;
            const rpg_foe *f = &B.b.foe[B.b.acting];
            wf_parry_make(&p, &r, B.b.h.st.stat[ST_AGI], f->agi, f->boss);
            uint32_t color = B.b.foe_move == FOE_HIT ? 0xff4f7a : 0xff8a3a;
            if (B.illustrated) lv_obj_add_flag(B.buttons[5], LV_OBJ_FLAG_HIDDEN);
            if (B.combat_rig)
                hero_obj_set_pose(B.hero, &B.look, HX_IDLE, 3,
                                  B.pending.kind == ACT_GUARD ? HP_GUARD : HP_GUARD_ENTRY);
            parry_open(&B.parry, B.scr, &p, color, ri(RI_SHIELD), on_parry_tap);
            if (B.illustrated) {
                if (B.combat_rig) lv_obj_move_foreground(B.hero);
                lv_obj_remove_flag(B.info, LV_OBJ_FLAG_CLICKABLE);
                lv_obj_move_foreground(B.info);
                lv_obj_move_foreground(B.vitals);
            }
            phase(PH_PARRY);
        }
        break;
    case PH_PARRY:
        parry_update(&B.parry);
        if (parry_expired(&B.parry)) on_parry_tap(NULL);
        break;
    default:
        break;
    }
}

bool battle_key(int key) {
    if (key == WF_KEY_BOOT_DOWN) {
        if (waiting_for_input()) return true;
        if (B.phase == PH_RING) { on_ring_tap(NULL); return true; }
        if (B.phase == PH_PARRY) { on_parry_tap(NULL); return true; }
        return false;
    }
    if (key != WF_KEY_BOOT_SHORT) return B.phase != PH_END;
    if (B.phase == PH_RING) { on_ring_tap(NULL); return true; }
    if (B.phase == PH_PARRY) { on_parry_tap(NULL); return true; }
    if (B.phase == PH_SKILLS) { close_skills(); show_buttons(true); phase(PH_CHOOSE); return true; }
    return true;
}

/* Test hooks for the host preview. */
int rpg_battle_ring_quality_now(void) { return B.phase == PH_RING ? ring_judge(&B.ring) : -1; }
int rpg_battle_parry_quality_now(void) { return B.phase == PH_PARRY ? parry_judge(&B.parry) : -1; }
int rpg_battle_phase(void) { return B.phase; }
int rpg_battle_target_now(void) { return B.target; }
lv_obj_t *rpg_battle_target_view(int index, lv_area_t *area) {
    if ((unsigned)index >= B.b.nfoes) return NULL;
    lv_obj_get_coords(B.foe_hit[index], area);
    return B.foe_img[index];
}

void r_classic_suspend(void) {
    if (R.screen != R_BATTLE || B.suspended) return;
    uint32_t now = lv_tick_get();
    if (B.ready_until && (int32_t)(B.ready_until - now) > 0) {
        uint32_t remaining = B.ready_until - now;
        B.phase_at -= remaining; B.next_ev_at -= remaining;
        if (B.striking) B.strike_at -= remaining;
        if (B.ring.active) B.ring.start -= remaining;
        if (B.parry.active) B.parry.start -= remaining;
    }
    B.ready_until = 0;
    B.suspended = true;
    B.suspended_at = now;
    r_dirty();
}
void r_classic_wake(void) {
    if (R.screen != R_BATTLE || !B.suspended) return;
    uint32_t now = lv_tick_get(), delta = now - B.suspended_at + 650u;
    B.phase_at += delta; B.next_ev_at += delta;
    if (B.striking) B.strike_at += delta;
    if (B.ring.active) B.ring.start += delta;
    if (B.parry.active) B.parry.start += delta;
    B.suspended = false;
    B.ready_until = now + 650u;
    if (B.phase != PH_END) set_info(TR("Preparati...", "Get ready..."));
}
