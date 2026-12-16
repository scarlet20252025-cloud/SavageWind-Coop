// Reproduce the temple reward with independent host and guest progress.
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "coop/plateau_reward.inc"
#define COOP_MAX_PLAYERS 8
#define LOG(...) ((void)0)
typedef int Cpu;
static int soul, dlc, beast, unlocked, soul_grants;
static struct { uint32_t crc; uint64_t at_ns; } applied[64];
static int applied_next, have, grants, shown, sends;
static uint8_t flags, msg;
static bool host, shared = true, event, loading, cleared, refused;
static bool shared_prog_on(void) { return shared; }
static bool local_in_world(void) { return !loading; }
static bool reload_guard(void) { return loading; }
static bool local_paused(void) { return false; }
static bool event_running(void) { return event; }
static bool spawn_hold(void) { return false; }
static bool coop_net_is_host(void) { return host; }
static int gdt_get_bool(const char *f) {
    if (!strcmp(f, "FindDungeon_AllClear")) return cleared;
    if (!strncmp(f,"Clear_Remains",13)) return !strcmp(f, champion_keys[0].clear) && beast;
    if (!strcmp(f,"IsGet_Obj_HeroSoul_Rito")) return unlocked;
    if (!strcmp(f,"IsGet_Obj_DLC_HeroSoul_Rito")) return dlc;
    assert(plateau_index(f) >= 0);
    return (flags >> plateau_index(f)) & 1;
}
static bool gdt_set_bool(Cpu *c, const char *f, bool on) {
    if (!strcmp(f,"IsGet_Obj_HeroSoul_Rito")) { unlocked = on; return true; }
    assert(on && plateau_index(f) >= 0);
    flags |= 1 << plateau_index(f);
    return true;
}
static uint32_t coop_net_world_players(double t) { return host ? 6 : 1; }
static uint64_t coop_net_player_session(int p) { return 45; }
static void coop_net_send_event_to(int p, int type, uint8_t *data, int n) {
    assert(host && (p == 1 || p == 2) && type == COOP_EV_PLATEAU && n == 1);
    sends++;
    msg = *data;
}
static int plateau_has_glider(void) { return host ? 1 : have; }
static int key_present(const char *s) { return !strcmp(s,champion_keys[0].item) ? soul : dlc; }
static void give_shared_item(Cpu *c, const char *name, int n) {
    if (!strcmp(name,champion_keys[0].item)) { assert(!soul && !dlc); soul_grants++; soul=1; return; }
    assert(!strcmp(name, "PlayerStole2") && n == 1 && !have);
    if (!refused) grants++, have++;
}
static void session_flag_record(const char *f, int a, int b) {}
static uint32_t crc_of(const char *f) { return 1; }
static int getdemo_mode(void) { return 0; }
static void getdemo_push(const char *f) { shown++; }
#include "coop/plateau_frame.inc"
static void tick(int seconds) { plateau_frame(NULL, seconds * 1000000000ull); }
int main(void) {
    assert(plateau_busy("HorseRace_Finish", true, true));
    assert(plateau_busy("FindDungeon_Finish", true, false));
    for (int i = 0; i < 4; i++) assert(!plateau_busy(plateau_steps[i], true, true));
    assert(!plateau_proof(2, 1, 15) && !plateau_proof(0, 1, 2) && !plateau_proof(0, 2, 15));
    host = true;
    flags = 1;
    tick(1); tick(3);
    assert(!sends);
    flags = 15;
    tick(5);
    assert(sends == 2 && msg == 15);
    host = false;
    flags = 0;
    memset(&plateau, 0, sizeof plateau);
    plateau.host = 45;
    plateau.proof_at = 5000000000ull;
    plateau.flags = msg;
    tick(6); tick(9);
    assert(!grants && !flags);
    cleared = event = true;
    tick(10);
    assert(!grants);
    event = false;
    refused = true;
    tick(11); tick(13);
    assert(!flags && !have);
    refused = false;
    tick(15);
    assert(flags == 15 && have == 1 && grants == 1 && shown == 1);
    plateau.flags = msg;
    tick(18);
    assert(grants == 1 && shown == 1);
    have = flags = 0;
    plateau.host = 44;
    plateau.flags = msg;
    tick(21);
    assert(!have && !flags);
    loading = true;
    tick(22);
    assert(!plateau.flags);
    uint8_t packet[] = {0xc1,1};
    assert(champion_packet(0,packet,2) && !champion_packet(1,packet,2));
    packet[1]=16; assert(!champion_packet(0,packet,2));
    loading = false;
    plateau = (ProgressState){.host=45,.champions=1,.champion_at=23000000000ull};
    tick(23); tick(26);
    assert(!soul_grants);
    beast=1; dlc=1; tick(29);
    assert(!soul_grants && unlocked);
    dlc=unlocked=0; plateau.champions=1;
    tick(32); assert(soul_grants==1 && soul && unlocked && champion_snapshot()==1);
    plateau.champions=1; tick(46); assert(soul_grants==1);
    soul=0; plateau.champions=1; tick(52); assert(soul_grants==1);
    plateau.flags=15; plateau.proof_at=53000000000ull; refused=true;
    tick(54); tick(56); tick(58); tick(60); assert(!have && !plateau.flags);
    refused=false; plateau.flags=15; plateau.proof_at=61000000000ull;
    tick(62); assert(have && grants==2);
    puts("PASS champion proof, stale snapshot, upgraded item, delayed glider recovery");
    puts("PASS plateau: host lock, real challenge, two guests, eligibility, cutscene, refusal, retry, duplicate, session, load");
}
