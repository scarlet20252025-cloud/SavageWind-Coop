#include "kill_probe.h"
// The session journal cannot contain deaths from before the host started.
// Query only live placed actors. A reply is bound to one local actor lifetime.
static struct KillPending {
    KillProbe sent;
    uint64_t host, at;
    uint32_t unit;
} kill_pending[64];
static uint32_t kill_ticket;

static bool kill_field(void) {
    char area[96];
    if (!sk_on() || !local_in_world() || reload_guard()) return false;
    local_area(area, sizeof area);
    return !strcmp(area, "MainField");
}
static bool kill_live(struct Enemy *e) {
    return !e->spawned && e->hash && e->unit_id && enemy_alive(e) && !e->erag_wait_ns &&
           (int32_t)LD32(e->actor + ENEMY_LIFE) > 0;
}
static void kill_probe_frame(uint64_t now) {
    static uint64_t next;
    static int cursor;
    if (now < next) return;
    next = now + 100000000ull;
    if (coop_net_is_host() || !kill_field()) {
        memset(kill_pending, 0, sizeof kill_pending);
        return;
    }
    uint64_t host = coop_net_player_session(0);
    float me[3], p[3];
    if (!host || !player_pos(me)) return;
    for (int j = 0; j < enemy_count; j++) {
        if (cursor >= enemy_count) cursor = 0;
        struct Enemy *e = &enemies[cursor++];
        if (!kill_live(e) || actor_dist(e->actor, me, p) > 120.0f) continue;
        bool recent = false;
        for (int k = 0; k < 64; k++) {
            struct KillPending *r = &kill_pending[k];
            if (r->host == host && r->unit == e->unit_id && r->sent.hash == e->hash &&
                now - r->at < 6000000000ull) { recent = true; break; }
        }
        if (recent) continue;
        KillProbe q = {.hash = e->hash, .ticket = kill_ticket + 1};
        if (!q.ticket) q.ticket = 1;
        snprintf(q.name, sizeof q.name, "%s", e->name);
        if (!kill_probe_valid(&q)) continue;
        if (coop_net_send_event_to(0, COOP_EV_KILL_QUERY, &q, sizeof q)) {
            kill_ticket = q.ticket;
            kill_pending[q.ticket % 64] = (struct KillPending){q, host, now, e->unit_id};
        }
        break;
    }
}
static void kill_probe_event(Cpu *c, int type, const uint8_t *data, int len, int origin) {
    if (len != sizeof(KillProbe) || !kill_field()) return;
    KillProbe q;
    memcpy(&q, data, sizeof q);
    if (!kill_probe_valid(&q)) return;
    if (coop_net_is_host()) {
        if (type != COOP_EV_KILL_QUERY || origin <= 0 || origin >= COOP_MAX_PLAYERS) return;
        char flag[96];
        snprintf(flag, sizeof flag, "MainField_%s_%u", q.name, q.hash);
        if (gdt_get_bool(flag) != 1) return;
        for (int i = 0; i < enemy_count; i++)
            if (enemies[i].hash == q.hash && kill_live(&enemies[i])) return;
        coop_net_send_event_to(origin, COOP_EV_KILL_CONFIRM, &q, sizeof q);
        return;
    }
    if (type != COOP_EV_KILL_CONFIRM || origin != 0) return;
    struct KillPending *r = &kill_pending[q.ticket % 64];
    uint64_t host = coop_net_player_session(0), now = plat_now_ns();
    for (int i = 0; i < enemy_count; i++) {
        struct Enemy *e = &enemies[i];
        if (e->hash != q.hash || strcmp(e->name, q.name) || !kill_live(e) ||
            !kill_probe_current(&q, &r->sent, now - r->at, host, r->host, e->unit_id, r->unit)) continue;
        r->sent.ticket = 0;
        bool ok = despawn_now(c, e->actor, ACTOR_DELETE_REASON);
        LOG("[coop] host kill: %s %u already cleared in host save, local copy %s\n",
            q.name, q.hash, ok ? "removed" : "will retry");
        return;
    }
}
