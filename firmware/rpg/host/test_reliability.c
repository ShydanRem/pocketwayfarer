/* Regressions converted from the original audit reproductions. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "rpg.h"
#include "timing.h"

static const uint32_t T0 = 9800u * 86400u + 10u * 3600u;
static void fresh(rpg_game *g) {
    rpg_new_hero n = {0}; strcpy(n.name, "Recovery"); n.cls = FAM_ARCHER;
    rpg_game_new(g, &n, T0, 7);
}
static rpg_game reload(const rpg_game *g) {
    uint8_t data[4096]; rpg_game back;
    size_t n = rpg_save_encode(g, data, sizeof data);
    assert(n && rpg_save_decode(data, n, &back)); return back;
}
static uint32_t crc32(const uint8_t *p, size_t n) {
    uint32_t c = ~0u;
    while (n--) { c ^= *p++; for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xedb88320u & (uint32_t)-(int32_t)(c & 1)); }
    return ~c;
}
static rpg_game legacy(const rpg_game *g, uint16_t version, uint32_t size) {
    uint8_t data[4096] = {0}; rpg_game back;
    uint32_t magic = RPG_SAVE_MAGIC, crc = crc32((const uint8_t *)g, size);
    memcpy(data, &magic, 4); memcpy(data+4, &version, 2); memcpy(data+8, &size, 4); memcpy(data+12, &crc, 4);
    memcpy(data+16, g, size); assert(rpg_save_decode(data, size+16, &back)); return back;
}

static void family_progress(void) {
    rpg_game g;
    fresh(&g);
    g.hero.cls = 29; /* Stormbow from a v4 save */
    g.hero.level = 57;
    g.hero.job_level = 18;
    g.hero.job_xp = 6;
    g.hero.skill_points = 7;
    g.hero.equip[SLOT_WEAPON].plus = 4;
    g.hero.hp = 9;
    g.coach.learned = LNC_ATTACK;
    ln_start(&g.lantern, LN_MAGE, 24);
    rpg_game migrated = legacy(&g, 4, RPG_V4_PROFILE_BYTES);
    assert(migrated.coach.learned == LNC_ATTACK && migrated.lantern.state == LN_ROUTE);
    assert(!memcmp(&g.hero, &migrated.hero, sizeof g.hero));
    assert(rpg_family_class(&migrated, FAM_ARCHER) == 29);
    for (int family = 0; family < FAM_COUNT; family++) {
        if (family == FAM_ARCHER) continue;
        g = migrated;
        assert(rpg_switch_family(&g, family) == RPG_OK && g.hero.cls == family);
        assert(g.hero.level == 57 && g.hero.hp == 9 && g.hero.job_level == 1 && g.hero.skill_points == 1);
        assert(g.hero.skill[rpg_class(family)->skills[0]] == 1);
        for (int slot = 0; slot < SLOT_COUNT; slot++)
            assert(rpg_item_empty(&g.hero.equip[slot]) || rpg_can_equip(&g, &g.hero.equip[slot]));
        g.hero.job_xp = 44;
        g = reload(&g);
        assert(rpg_switch_family(&g, FAM_ARCHER) == RPG_OK && g.hero.cls == 29);
        assert(g.hero.job_level == 18 && g.hero.job_xp == 6 && g.hero.skill_points == 7 && g.hero.hp == 9);
        for (int slot = 0; slot < SLOT_COUNT; slot++) {
            const rpg_item *original = &migrated.hero.equip[slot];
            if (rpg_item_empty(original)) continue;
            bool owned = !memcmp(&g.hero.equip[slot], original, sizeof *original);
            for (int i = 0; i < RPG_BAG; i++) owned |= !memcmp(&g.bag[i], original, sizeof *original);
            assert(owned);
        }
        assert(g.gold == migrated.gold && g.lantern.state == LN_ROUTE);
        int count = rpg_bag_count(&g);
        assert(rpg_switch_family(&g, family) == RPG_OK && g.hero.job_xp == 44);
        assert(rpg_switch_family(&g, FAM_ARCHER) == RPG_OK && rpg_bag_count(&g) == count);
    }
    g = migrated;
    for (int i = 0; i < RPG_BAG; i++) g.bag[i] = g.hero.equip[SLOT_WEAPON];
    rpg_game before = g;
    assert(rpg_switch_family(&g, FAM_MAGE) == RPG_ERR_BAG && !memcmp(&g, &before, sizeof g));
    g.hunt.active = 1;
    before = g;
    assert(rpg_switch_family(&g, FAM_MAGE) == RPG_ERR_BUSY && !memcmp(&g, &before, sizeof g));
    printf("families: v4 migration, seven switch/return paths, exact rank/skills/gear, full bag and active hunt: passed\n");
}

static void first_clear_rewards(void) {
    rpg_game g;
    fresh(&g);
    assert(rpg_dungeon_enter(&g, 0, 0, T0) == RPG_OK);
    assert(!rpg_dungeon_first_clear_xp(&g) && rpg_dungeon_descend(&g) < 0);
    g.run.row = RPG_ROWS;
    g = reload(&g);
    uint32_t xp = rpg_dungeon_first_clear_xp(&g);
    assert(xp == rpg_xp_next(1) / 2u);
    rpg_game expected = g;
    rpg_gain_xp(&expected, xp, xp * 7u / 10u, NULL);
    assert(rpg_dungeon_descend(&g) == 0 && g.best_floor[0] == 1 && g.run.floor == 2);
    assert(!memcmp(&g.hero, &expected.hero, sizeof g.hero));
    rpg_dungeon_leave(&g, false);
    g = reload(&g);
    assert(rpg_dungeon_enter(&g, 0, 0, T0) == RPG_OK);
    g.run.row = RPG_ROWS;
    assert(!rpg_dungeon_first_clear_xp(&g));
    rpg_dungeon_leave(&g, false);
    assert(!memcmp(&g.hero, &expected.hero, sizeof g.hero));

    assert(rpg_dungeon_enter(&g, 0, 0, T0) == RPG_OK);
    g.run.floor = 5;
    rpg_dungeon_floor(&g.run);
    g.run.row = RPG_ROWS;
    assert(!rpg_dungeon_first_clear_xp(&g) && rpg_dungeon_descend(&g) < 0);
    g.run.cleared[RPG_ROWS] = 1u << g.run.col;
    xp = rpg_dungeon_first_clear_xp(&g);
    expected = g;
    assert(xp > 0);
    rpg_gain_xp(&expected, xp, xp * 7u / 10u, NULL);
    rpg_dungeon_leave(&g, false);
    g = reload(&g);
    assert(rpg_dungeon_checkpoint(&g, 0) && !g.run.active);
    assert(!memcmp(&g.hero, &expected.hero, sizeof g.hero));
    assert(rpg_dungeon_enter(&g, 0, 1, T0) == RPG_OK && g.run.floor == 6);
    puts("first clears: XP awarded once across restarts and checkpoint return; unfinished floors reject descent");
}

static void crypt_fork(void) {
    for (int entrance = 0; entrance <= 2; entrance += 2) {
        rpg_game g;
        fresh(&g);
        assert(rpg_dungeon_enter(&g, 0, 0, T0) == RPG_OK && rpg_crypt_fork(&g.run));
        rpg_game legacy = g;
        rpg_dungeon_floor(&legacy.run);
        legacy = reload(&legacy);
        assert(!rpg_crypt_fork(&legacy.run) && legacy.run.active);

        rpg_foe foes[RPG_MAX_FOES];
        int count;
        rpg_room_result room;
        assert(rpg_room_enter(&g, 0, entrance, foes, &count) == (entrance ? ROOM_ELITE : ROOM_FOUNTAIN));
        assert(count == (entrance ? 1 : 0));
        if (entrance) {
            assert(foes[0].species == SP_SKELETON && foes[0].elite);
            g.run.cleared[0] = 1u << entrance; /* Win settlement is tested through the native UI. */
        } else rpg_room_resolve(&g, &room, foes, &count);
        assert(!rpg_room_reachable(&g.run, 1, 2 - entrance));
        assert(rpg_crypt_reward(&g, NULL) == CRYPT_REWARD_NONE);

        const int columns[] = {0, entrance, 1, 0, 1};
        for (int row = 1; row <= RPG_ROWS; row++) {
            assert(rpg_room_enter(&g, row, columns[row], foes, &count) > 0 && !count);
            rpg_room_resolve(&g, &room, foes, &count);
        }
        g = reload(&g);
        rpg_item reward;
        int potions = g.cons[CO_POTION];
        assert(rpg_crypt_reward(&g, &reward) == (entrance ? CRYPT_REWARD_WEAPON : CRYPT_REWARD_POTION));
        if (entrance) {
            assert(reward.type == IT_BOW && reward.plus == 1 && reward.level == 1 && rpg_can_equip(&g, &reward));
            rpg_game full = g;
            for (int i = 0; i < RPG_BAG; i++) full.bag[i] = reward;
            assert(rpg_crypt_reward(&full, NULL) == CRYPT_REWARD_GOLD);
            rpg_dungeon_leave(&full, false);
            assert(full.gold == g.gold + CRYPT_REWARD_FALLBACK_GOLD && rpg_bag_count(&full) == RPG_BAG);
            rpg_dungeon_leave(&g, false);
            assert(rpg_bag_count(&g) == 1 && !memcmp(&g.bag[0], &reward, sizeof reward));
        } else {
            assert(rpg_dungeon_descend(&g) == 0 && g.run.floor == 2 && rpg_crypt_fork(&g.run));
            assert(g.cons[CO_POTION] == potions + 1);
        }
        g = reload(&g);
        assert(g.best_floor[0] == 1 && rpg_crypt_reward(&g, NULL) == CRYPT_REWARD_NONE);
        rpg_dungeon_leave(&g, false);
        assert(rpg_dungeon_enter(&g, 0, 0, T0) == RPG_OK && rpg_crypt_fork(&g.run));
        g.run.row = RPG_ROWS; g.run.col = 1; g.run.cleared[0] = 1u << entrance;
        assert(rpg_crypt_reward(&g, NULL) == CRYPT_REWARD_NONE);
    }
    puts("Crypt fork: distinct lanes, legacy entrance, reward saved once on descent or return, full-bag conversion");
}

static void crypt_second_floor(void) {
    rpg_game g;
    fresh(&g);
    rpg_game before = g;
    assert(!rpg_crypt_shortcut(&g, 0));
    assert(rpg_dungeon_enter(&g, 0, RPG_DUNGEON_FLOOR_TWO, T0) == -RPG_ERR_LOCKED);
    assert(!memcmp(&g, &before, sizeof g));
    g.zone_unlocked = 1;
    g.best_floor[0] = g.best_floor[1] = 1;
    assert(!rpg_crypt_shortcut(&g, 1));
    assert(rpg_dungeon_enter(&g, 1, RPG_DUNGEON_FLOOR_TWO, T0) == -RPG_ERR_LOCKED);
    assert(rpg_dungeon_enter(&g, 1, RPG_DUNGEON_ENTRANCE, T0) == RPG_OK && !rpg_crypt_fork(&g.run));
    rpg_dungeon_leave(&g, false);

    assert(rpg_dungeon_enter(&g, 0, RPG_DUNGEON_FLOOR_TWO, T0) == RPG_OK && rpg_crypt_fork(&g.run));
    rpg_game legacy = g;
    rpg_dungeon_floor(&legacy.run);
    legacy = reload(&legacy);
    assert(legacy.run.active && legacy.run.floor == 2 && !rpg_crypt_fork(&legacy.run));
    legacy.run.row = RPG_ROWS;
    assert(rpg_dungeon_first_clear_xp(&legacy) && rpg_crypt_reward(&legacy, NULL) == CRYPT_REWARD_NONE);

    for (int col = 0; col <= 2; col += 2) {
        rpg_game route = g;
        rpg_foe foes[RPG_MAX_FOES];
        rpg_room_result room;
        int count;
        assert(rpg_room_enter(&route, 0, col, foes, &count) == (col ? ROOM_FIGHT : ROOM_FOUNTAIN));
        assert(!rpg_room_reachable(&route.run, 1, 2 - col));
        if (col) {
            assert(count == 2 && foes[0].species == SP_SKELETON && foes[1].species == SP_BAT);
            for (int i = 0; i < count; i++) assert(!foes[i].elite && foes[i].level == 2);
            route.run.cleared[0] = 1u << col; /* The native UI test settles a real win. */
        } else {
            assert(!count);
            rpg_room_resolve(&route, &room, foes, &count);
        }
        assert(!rpg_dungeon_first_clear_xp(&route) && rpg_crypt_reward(&route, NULL) == CRYPT_REWARD_NONE);
        rpg_game early = route;
        rpg_dungeon_retreat(&early);
        assert(!early.run.active && early.best_floor[0] == 1 && early.cons[CO_ORE] == g.cons[CO_ORE]);
        const int kinds[] = {ROOM_NONE, col ? ROOM_EVENT : ROOM_MERCHANT, ROOM_EVENT, ROOM_FOUNTAIN, ROOM_STAIRS};
        for (int row = 1; row <= RPG_ROWS; row++) {
            assert(rpg_room_enter(&route, row, row == 1 ? col : 1, foes, &count) == kinds[row]);
            assert(!count);
            rpg_room_resolve(&route, &room, foes, &count);
        }
        route = reload(&route);
        assert(rpg_crypt_fork(&route.run) && rpg_dungeon_first_clear_xp(&route));
        assert(rpg_crypt_reward(&route, NULL) == (col ? CRYPT_REWARD_ORE : CRYPT_REWARD_NONE));
        int ore = route.cons[CO_ORE];
        if (col) {
            rpg_game full = route;
            full.cons[CO_ORE] = 98;
            assert(rpg_crypt_reward(&full, NULL) == CRYPT_REWARD_GOLD);
            rpg_dungeon_leave(&full, false);
            assert(full.cons[CO_ORE] == 98 && full.gold == route.gold + CRYPT_REWARD_FALLBACK_GOLD);
            route.cons[CO_ORE] = 99 - CRYPT_REWARD_ORE_COUNT;
            assert(rpg_dungeon_descend(&route) == 0 && route.run.floor == 3 && !rpg_crypt_fork(&route.run));
            assert(route.cons[CO_ORE] == 99);
            rpg_dungeon_leave(&route, false);
        } else {
            rpg_dungeon_leave(&route, false);
            assert(route.cons[CO_ORE] == ore);
        }
        route = reload(&route);
        assert(route.best_floor[0] == 2 && !route.run.active);
        assert(rpg_dungeon_enter(&route, 0, RPG_DUNGEON_FLOOR_TWO, T0) == RPG_OK);
        route.run.row = RPG_ROWS;
        route.run.cleared[0] = 1u << 2;
        assert(!rpg_dungeon_first_clear_xp(&route) && rpg_crypt_reward(&route, NULL) == CRYPT_REWARD_NONE);
    }
    puts("Crypt floor 2: shortcut, legacy maps, two routes, first-clear ore, capacity and retreat");
}

static void crypt_final_shortcut(void) {
    rpg_game g;
    fresh(&g);
    g.best_floor[0] = RPG_FLOORS - 2;
    rpg_game locked = g;
    assert(!rpg_crypt_final_shortcut(&g, 0));
    assert(rpg_dungeon_enter(&g, 0, RPG_DUNGEON_FLOOR_TEN, T0) == -RPG_ERR_LOCKED);
    assert(!memcmp(&locked, &g, sizeof g));
    assert(rpg_dungeon_enter(&g, 0, RPG_DUNGEON_CHECKPOINT, T0) == RPG_OK && g.run.floor == 6);
    g.run.floor = RPG_FLOORS - 1;
    rpg_dungeon_floor(&g.run);
    g.run.row = RPG_ROWS - 1;
    for (int col = 0; col < RPG_COLS; col++) {
        g.run.col = (int8_t)col;
        if (rpg_room_reachable(&g.run, RPG_ROWS, 1)) break;
    }
    rpg_game early = g;
    rpg_dungeon_retreat(&early);
    assert(!rpg_crypt_final_shortcut(&early, 0) && early.best_floor[0] == RPG_FLOORS - 2);
    rpg_foe foes[RPG_MAX_FOES];
    int count;
    assert(rpg_room_enter(&g, RPG_ROWS, 1, foes, &count) == ROOM_STAIRS && !count);
    g = reload(&g);
    uint32_t xp = rpg_dungeon_first_clear_xp(&g);
    assert(xp && !rpg_crypt_final_shortcut(&g, 0));
    rpg_game expected = g;
    rpg_gain_xp(&expected, xp, xp * 7u / 10u, NULL);
    rpg_game descent = g;
    assert(rpg_dungeon_descend(&descent) == 0 && descent.run.floor == RPG_FLOORS);
    assert(rpg_crypt_final_shortcut(&descent, 0) && !memcmp(&expected.hero, &descent.hero, sizeof g.hero));
    rpg_dungeon_leave(&g, false);
    g = reload(&g);
    assert(rpg_crypt_final_shortcut(&g, 0) && !memcmp(&expected.hero, &g.hero, sizeof g.hero));
    rpg_game other = g;
    other.zone_unlocked = 1;
    other.best_floor[1] = RPG_FLOORS - 1;
    assert(!rpg_crypt_final_shortcut(&other, 1));
    assert(rpg_dungeon_enter(&other, 1, RPG_DUNGEON_FLOOR_TEN, T0) == -RPG_ERR_LOCKED);

    const int stamina = g.hero.stamina;
    assert(rpg_dungeon_enter(&g, 0, RPG_DUNGEON_FLOOR_TEN, T0) == RPG_OK);
    g = reload(&g);
    assert(g.run.floor == RPG_FLOORS && g.run.row == -1 && g.hero.stamina == stamina);
    assert(g.run.rooms[RPG_ROWS][1] == ROOM_BOSS && !rpg_room_reachable(&g.run, RPG_ROWS, 1));
    assert(!rpg_dungeon_first_clear_xp(&g) && !g.zone_unlocked);
    rpg_dungeon_leave(&g, true);
    g = reload(&g);
    assert(!g.run.active && rpg_crypt_final_shortcut(&g, 0) && !g.zone_unlocked);
    puts("Crypt floor 10: lock before floor 9, one clear reward, saved entry across return and defeat");
}

static void shore_patrol(void) {
    rpg_game g;
    fresh(&g);
    rpg_foe foes[RPG_MAX_FOES];
    int count;
    const uint32_t seed = g.rng_state;
    const int stamina = g.hero.stamina;
    assert(rpg_shore_patrol(&g, foes, &count) == RPG_ERR_LOCKED && !count);
    assert(g.rng_state == seed && g.hero.stamina == stamina);
    g.zone_unlocked = 1;
    g.hero.stamina = 0;
    assert(rpg_shore_patrol(&g, foes, &count) == RPG_ERR_STAMINA && !count);
    g.hero.stamina = (int16_t)stamina;
    assert(rpg_shore_patrol(&g, foes, &count) == RPG_OK && count == 2);
    assert(g.hero.stamina == stamina - 1);
    assert(foes[0].species == SP_BLUE_SLIME && foes[1].species == SP_CRAB);
    for (int i = 0; i < count; i++) assert(foes[i].level == rpg_zone(1)->min_level && !foes[i].elite);

    bool healed = false;
    for (uint32_t battle_seed = 1; battle_seed <= 32 && !healed; battle_seed++) {
        rpg_battle b;
        rpg_battle_start(&b, &g, foes, count, battle_seed, 0);
        const rpg_action guard = {.kind = ACT_GUARD};
        rpg_battle_hero(&b, &g, &guard, WF_Q_GOOD);
        b.foe[1].hp = b.foe[1].max_hp / 2;
        assert(rpg_battle_next_foe(&b) && b.acting == 0);
        if (b.foe_move != FOE_HEAL) continue;
        rpg_battle_foe(&b, WF_Q_GOOD);
        assert(b.foe[1].hp == b.foe[1].max_hp / 2 + b.foe[1].max_hp / 5);
        healed = true;
    }
    assert(healed);
    puts("Glass Shore patrol: unlock and stamina checks, fixed pair and healer can recover a wounded ally on its first turn");
}

int main(void) {
    rpg_game g, a, b;
    fresh(&g); g.hero.hunger = 0; g.hero.morale = 100; a = b = g;
    for (int i = 1; i <= 60; i++) rpg_tick(&a, T0 + (uint32_t)i * 60);
    rpg_tick(&b, T0 + 3600);
    assert(a.hero.morale == 98 && b.hero.morale == 98);
    puts("morale: minute updates and offline hour agree (98/98)");

    fresh(&g); memset(g.quests, 0, sizeof g.quests);
    g.quests[0] = (rpg_quest){.kind=Q_GOLD,.goal=4};
    uint32_t before = g.gold;
    for (int i = 0; i < 10; i++) {
        rpg_foe f; rpg_battle battle; rpg_loot loot;
        rpg_foe_make(&f, SP_SLIME, 1, false); rpg_battle_start(&battle, &g, &f, 1, (uint32_t)i+1, 0);
        battle.state = B_WON; battle.foe[0].hp = 0; rpg_battle_finish(&g, &battle, &loot);
    }
    assert(g.gold == before+70 && g.quests[0].progress == 1 && g.gold_remainder == 20);
    g = reload(&g); rpg_gold_add(&g, 30);
    assert(g.quests[0].progress == 2 && g.gold_remainder == 0);
    g.gold = UINT32_MAX - 2; rpg_gold_add(&g, 100); assert(g.gold == UINT32_MAX);
    puts("gold: fractional payouts survive reload, accumulate and saturate safely");

    fresh(&g);
    for (uint32_t day = 1; day <= 365; day++) {
        rpg_roll_day(&g, g.day + 1);
        for (int q = 0; q < RPG_QUESTS; q++) assert(g.quests[q].kind != Q_GREET);
    }
    g.quests[0] = (rpg_quest){.kind=Q_GREET,.goal=2,.gold=44};
    a = reload(&g); assert(a.quests[0].kind != Q_GREET && a.quests[0].gold == 44);
    puts("quests: unavailable social goals excluded and existing unclaimed goals repaired");

    fresh(&g); assert(rpg_dungeon_enter(&g, 0, 0, T0) == RPG_OK);
    int c = 0; while (!rpg_room_reachable(&g.run, 0, c)) c++;
    g.run.rooms[0][c] = ROOM_FIGHT;
    a = g; rpg_classic_begin(&g);
    rpg_foe foes[3]; int n;
    assert(rpg_room_enter(&g, 0, c, foes, &n) == ROOM_FIGHT && n > 0);
    g.cons[CO_POTION]--; g.hero.hp = 1; g.gold_remainder = 17;
    g.lantern.seen = 1u << LN_ROOT;
    b = reload(&g);
    assert(!memcmp(&a, &b, RPG_V1_PROFILE_BYTES));
    assert(b.classic.active == 0 && b.run.row == -1 && b.lantern.seen == (1u << LN_ROOT));
    assert(rpg_room_reachable(&b.run, 0, c));
    puts("classic fight: interrupted transaction restores consumables, vitals and actual parent room");

    fresh(&g); assert(rpg_dungeon_enter(&g, 0, 0, T0) == RPG_OK);
    g.run.floor = 5; rpg_dungeon_floor(&g.run); g.run.row = RPG_ROWS - 1;
    for (c = 0; c < RPG_COLS && !g.run.rooms[RPG_ROWS-1][c]; c++) {}
    g.run.col = (int8_t)c; a = g; rpg_classic_begin(&g);
    assert(rpg_room_enter(&g, RPG_ROWS, 1, foes, &n) == ROOM_BOSS);
    b = reload(&g); assert(b.run.row == a.run.row && b.run.col == a.run.col);
    assert(rpg_room_reachable(&b.run, RPG_ROWS, 1));
    b = legacy(&g, 2, RPG_V2_PROFILE_BYTES);
    assert(b.run.row == RPG_ROWS-1 && rpg_room_reachable(&b.run, RPG_ROWS, 1));
    puts("boss: v3 transaction and v2 orphan migration both leave the encounter reachable");

    fresh(&g); g.hero.level = 6;
    for (int s = 0; s < ST_COUNT; s++) g.hero.stat[s] = 25;
    for (int i = 0; i < RPG_BAG; i++) g.bag[i] = g.hero.equip[SLOT_WEAPON];
    assert(rpg_hunt_start(&g, 0, T0) == RPG_OK); a = g;
    rpg_haul h; assert(rpg_hunt_collect(&g, T0+12*3600, &h) == RPG_ERR_BAG);
    assert(h.nitems > 0 && !memcmp(&a, &g, sizeof g));
    int items = h.nitems;
    for (int i = 0; i < items; i++) rpg_bag_remove(&g, 0);
    assert(rpg_hunt_collect(&g, T0+12*3600, &h) == RPG_OK && h.nitems == items);
    assert(rpg_bag_count(&g) == RPG_BAG && !g.hunt.active);
    before = g.gold; assert(rpg_hunt_collect(&g, T0+12*3600, &h) == RPG_ERR_NONE && g.gold == before);
    puts("idle haul: full bag rejects atomically, gear remains claimable and cannot be claimed twice");

    fresh(&g); ln_start(&g.lantern, LN_MAGE, 91);
    assert(ln_enter(&g.lantern, 0) && ln_action(&g.lantern, LN_BASIC, 0));
    g.lantern.elapsed_ms = 550;
    a = legacy(&g, 2, RPG_V2_PROFILE_BYTES);
    assert(a.lantern.state == LN_ATTACK && a.lantern.elapsed_ms == 550 && a.lantern.equipped == 0);
    a.lantern.blueprints = (1u << LR_HEART) | (1u << LR_GLASS);
    a.lantern.equipped = LR_HEART+1; a.lantern.seen = 0x7f;
    ln_start(&a.lantern, LN_ROGUE, 12);
    assert(a.lantern.relics == (1u << LR_HEART) && a.lantern.seen == 0x7f);
    b = reload(&a); assert(b.lantern.equipped == LR_HEART+1);
    puts("v2 run migration and equipped blueprint/bestiary persistence: passed");
    fresh(&g); ln_start(&g.lantern, LN_SENTINEL, 55); assert(ln_enter(&g.lantern, 1));
    g.gold = 173; g.gold_remainder = 17; g.coach.learned = LNC_ALL;
    g.lantern.effect_flags = 0xff; /* former v3 padding is not trusted */
    a = legacy(&g, 3, RPG_V3_PROFILE_BYTES);
    assert(a.gold == 173 && a.gold_remainder == 17 && a.lantern.state == LN_CHOOSE);
    assert(!a.coach.learned && !a.coach.disabled && !a.lantern.effect_flags);
    g.lantern.wins = 1; a = legacy(&g, 3, RPG_V3_PROFILE_BYTES);
    assert(a.coach.learned == LNC_ALL); /* existing winners are not retrained */
    a.coach.learned = LNC_ATTACK; a.coach.disabled = 1; b = reload(&a);
    assert(b.coach.learned == LNC_ATTACK && b.coach.disabled && b.lantern.wins == 1);
    puts("v3 migration: exact profile/run retained; coaching and effects roundtrip: passed");
    family_progress();
    first_clear_rewards();
    crypt_fork();
    crypt_second_floor();
    crypt_final_shortcut();
    shore_patrol();

    fresh(&g);
    rpg_guide_reset(&g);
    a = legacy(&g, 4, RPG_V4_PROFILE_BYTES);
    assert(!rpg_guide_needs(&a, RPG_GUIDE_ALL));
    assert(rpg_field_encounter(&g, 0, foes, &n) == RPG_OK && n == 1 && foes[0].species == SP_SLIME && !foes[0].elite);
    rpg_classic_begin(&g);
    g.guide_done |= RPG_GUIDE_RING;
    b = reload(&g);
    assert(!rpg_guide_needs(&b, RPG_GUIDE_RING) && rpg_guide_needs(&b, RPG_GUIDE_PARRY));
    g = b;
    assert(rpg_dungeon_enter(&g, 0, 0, T0) == RPG_OK);
    g.run.gold = 24;
    before = g.gold;
    assert(rpg_dungeon_retreat(&g) == 0 && g.gold == before && !g.run.active);
    assert(rpg_dungeon_enter(&g, 0, 0, T0) == RPG_OK);
    g.run.floor = 6; g.run.row = 0; g.run.gold = 24;
    assert(rpg_dungeon_retreat(&g) == 12 && g.gold == before - 12 && g.best_floor[0] == 5);
    b = reload(&g);
    assert(rpg_dungeon_retreat(&b) == 0 && b.gold == before - 12 && !b.run.active);
    assert(rpg_dungeon_enter(&b, 0, 1, T0) == RPG_OK);
    rpg_battle down = {.state = B_LOST, .flags = B_FLAG_DUNGEON};
    rpg_loot loot;
    int morale = b.hero.morale;
    rpg_battle_finish(&b, &down, &loot);
    assert(b.hero.morale == morale);
    rpg_dungeon_leave(&b, true);
    assert(b.hero.morale == morale - 10);
    puts("guide saved in v5, old padding ignored, retreat charges once and defeat settles morale once: passed");
    puts("reliability: all audit regressions passed");
    return 0;
}
