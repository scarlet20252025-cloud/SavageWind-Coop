// Exercise the actual game-thread handler with two synthetic saves.
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "coop/kill_probe.h"
#define COOP_MAX_PLAYERS 8
#define ENEMY_LIFE 0
#define ACTOR_DELETE_REASON 0
#define LOG(...) ((void)0)
#define LD32(x) (x)
typedef int Cpu;
static struct Enemy {
    bool spawned;
    uint32_t hash, unit_id, actor, erag_wait_ns;
    char name[48];
} enemies[1] = {{false, 123, 41, 10, 0, "Enemy_Bokoblin_Junior"}};
static int enemy_count = 1, killed, removed, sent;
static bool host, loading;
static KillProbe msg;
static bool sk_on(void) { return true; }
static bool local_in_world(void) { return true; }
static bool reload_guard(void) { return loading; }
static void local_area(char *a, size_t n) { snprintf(a, n, "MainField"); }
static bool enemy_alive(struct Enemy *e) { return e->actor != 0; }
static bool coop_net_is_host(void) { return host; }
static uint64_t coop_net_player_session(int p) { return 8; }
static bool player_pos(float *p) { return true; }
static float actor_dist(int a, float *p, float *q) { return 20; }
static uint64_t plat_now_ns(void) { return 200; }
static int gdt_get_bool(const char *f) {
    assert(!strcmp(f, "MainField_Enemy_Bokoblin_Junior_123"));
    return killed;
}
static bool coop_net_send_event_to(int pid, int type, const void *q, int len) {
    assert(pid == (host ? 2 : 0) && type == (host ? COOP_EV_KILL_CONFIRM : COOP_EV_KILL_QUERY));
    assert(len == sizeof msg);
    memcpy(&msg, q, len);
    sent++;
    return true;
}
static bool despawn_now(Cpu *c, int a, int reason) { removed++; return true; }
#include "coop/kill_probe.inc"
static void receive(void) {
    kill_probe_event(NULL, host ? COOP_EV_KILL_QUERY : COOP_EV_KILL_CONFIRM,
                     (const uint8_t *)&msg, sizeof msg, host ? 2 : 0);
}
int main(void) {
    kill_probe_frame(100);
    assert(sent == 1);
    host = true;
    receive(); // Flag off
    killed = 1;
    receive(); // Live host actor takes precedence
    enemy_count = 0;
    loading = true;
    receive();
    assert(sent == 1);
    loading = false;
    receive();
    assert(sent == 2);
    host = false;
    enemy_count = 1;
    enemies[0].spawned = true;
    receive();
    assert(!removed);
    enemies[0].spawned = false;
    receive();
    receive();
    assert(removed == 1);
    puts("PASS save mismatch: flag off, live host, loading, host cleared, runtime spawn, duplicate confirmation");
}
