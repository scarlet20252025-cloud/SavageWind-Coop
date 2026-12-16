// Unit test for the RECON session journal helpers (runtime/coop/recon_journal.inc): no game files needed.
// Build: clang -O1 -I runtime tests/test_recon.c -o test_recon.exe && ./test_recon.exe
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { float pos[3]; uint32_t hashid; char flag[96]; uint32_t area; } EvWorld;
typedef struct { int32_t count; char name[64]; } EvItem;
static uint32_t crc_of(const char *s) { uint32_t h = 2166136261u; for (; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u; return h; }
#include "../runtime/coop/recon_journal.inc"
static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)
int main(void) {
    EvWorld w; memset(&w, 0, sizeof w);
    w.hashid = 100; w.area = 7; w.pos[0] = 1.5f; strcpy(w.flag, "MainField_TBox_Test_1");
    world_ev_origin = -1;
    recon_note_world(&w);
    CHECK(recon_n == 1);
    CHECK(recon_find("MainField_TBox_Test_1", crc_of("MainField_TBox_Test_1")) == 0);
    CHECK(!strcmp(recon_entries[0].flag, "MainField_TBox_Test_1"));
    CHECK(recon_entries[0].hashid == 100 && recon_entries[0].area == 7 && recon_entries[0].pos[0] == 1.5f);
    EvItem it; memset(&it, 0, sizeof it); it.count = 2; strcpy(it.name, "Item_Enemy_00");
    recon_note_item(&it);
    EvItem it2; memset(&it2, 0, sizeof it2); it2.count = 1; strcpy(it2.name, "Weapon_Sword_001");
    recon_note_item(&it2);
    CHECK(recon_entries[0].n_items == 2);
    CHECK(recon_entries[0].items[0].count == 2 && !strcmp(recon_entries[0].items[0].name, "Item_Enemy_00"));
    CHECK(recon_entries[0].items[1].count == 1 && !strcmp(recon_entries[0].items[1].name, "Weapon_Sword_001"));
    it.count = 3; recon_note_item(&it);  // same item again: count updated, no duplicate
    CHECK(recon_entries[0].n_items == 2 && recon_entries[0].items[0].count == 3);
    // items attach per origin: player 2's item after an event from origin 2 must not touch origin 0's entry
    world_ev_origin = 0;
    EvWorld wb; memset(&wb, 0, sizeof wb); wb.hashid = 101; wb.area = 7; strcpy(wb.flag, "MainField_Item_B");
    EvWorld wa; memset(&wa, 0, sizeof wa); wa.hashid = 102; wa.area = 7; strcpy(wa.flag, "MainField_Item_A");
    recon_note_world(&wa);   // origin 0
    world_ev_origin = 2;
    recon_note_world(&wb);   // origin 2
    EvItem it3; memset(&it3, 0, sizeof it3); it3.count = 1; strcpy(it3.name, "Item_Fruit_A");
    recon_note_item(&it3);   // origin 2
    CHECK(recon_entries[recon_find("MainField_Item_B", crc_of("MainField_Item_B"))].n_items == 1);
    CHECK(recon_entries[recon_find("MainField_Item_A", crc_of("MainField_Item_A"))].n_items == 0);
    // local acq_send: items attach to its entry whatever the current world_ev_origin is
    EvWorld wl; memset(&wl, 0, sizeof wl); wl.hashid = 103; wl.area = 9; strcpy(wl.flag, "MainField_TBox_Local");
    EvItem li[2]; memset(li, 0, sizeof li); li[0].count = 1; strcpy(li[0].name, "Armor_001_Upper");
    li[1].count = 4; strcpy(li[1].name, "Item_Enemy_01");
    world_ev_origin = 2;
    recon_note_local(&wl, li, 2);
    int li_i = recon_find("MainField_TBox_Local", crc_of("MainField_TBox_Local"));
    CHECK(li_i >= 0 && recon_entries[li_i].n_items == 2 && recon_entries[li_i].items[1].count == 4);
    CHECK(recon_entries[recon_find("MainField_Item_A", crc_of("MainField_Item_A"))].n_items == 0);
    // special flags / empty flag are not journaled, and no stale attachment happens after them
    world_ev_origin = -1;
    EvWorld bad; memset(&bad, 0, sizeof bad); strcpy(bad.flag, "Location_Dungeon_1"); recon_note_world(&bad);
    strcpy(bad.flag, "Open_Dungeon010"); recon_note_world(&bad);
    strcpy(bad.flag, "Enter_Dungeon001"); recon_note_world(&bad);
    EvItem orphan; memset(&orphan, 0, sizeof orphan); orphan.count = 1; strcpy(orphan.name, "Item_Orphan");
    recon_note_item(&orphan);  // origin -1 -> slot 0 was set to -1 by the rejected upserts: no entry
    for (int i = 0; i < recon_n; i++) CHECK(strcmp(recon_entries[i].items[0].name, "Item_Orphan") != 0);
    // over-long flag is truncated safely; empty flag rejected
    int before = recon_n;
    EvWorld wlong; memset(&wlong, 0, sizeof wlong); memset(wlong.flag, 'A', 90); wlong.flag[90] = 0;
    recon_note_world(&wlong);
    CHECK(recon_n == before + 1 && strlen(recon_entries[recon_n - 1].flag) == sizeof recon_entries[0].flag - 1);
    EvWorld wempty; memset(&wempty, 0, sizeof wempty); wempty.flag[0] = 0; recon_note_world(&wempty);
    CHECK(recon_n == before + 1);
    // capacity bound
    for (int i = 0; i < RECON_MAX + 20; i++) {
        EvWorld wc; memset(&wc, 0, sizeof wc); wc.hashid = (uint32_t)i;
        snprintf(wc.flag, sizeof wc.flag, "MainField_TBox_Fill_%04d", i);
        recon_note_world(&wc);
    }
    CHECK(recon_n <= RECON_MAX);
    printf(fails ? "FAILED %d\n" : "PASS recon: journal upsert, item attach by origin, local acq, filters, capacity (%d entries)\n", fails ? fails : recon_n);
    return fails ? 1 : 0;
}
