typedef struct {
    uint64_t session, next_ns;
    int cursor, end;
} ReconTransfer;
static ReconTransfer recon_tx[COOP_MAX_PLAYERS];

// Merge a missed local grant into this guest's replay range. Queue admission
// verifies the session again and waits for the live backlog to drain first.
static void recon_repair(const EvWorld *w, const uint64_t *missed) {
    if (!recon_on()) return;
    int i = recon_find(w->flag, crc_of(w->flag));
    if (i < 0) return;
    for (int pid = 1; pid < COOP_MAX_PLAYERS; pid++) {
        if (!missed[pid]) continue;
        ReconTransfer *t = &recon_tx[pid];
        if (t->session != missed[pid]) *t = (ReconTransfer){.session = missed[pid], .cursor = i, .end = i + 1};
        if (i < t->cursor) t->cursor = i;
        if (i >= t->end) t->end = i + 1;
    }
}

static void recon_req_ev(int origin) {
    if (!recon_on() || !coop_net_is_host() || origin <= 0 || origin >= COOP_MAX_PLAYERS) return;
    uint64_t session = coop_net_player_session(origin);
    if (session) recon_tx[origin] = (ReconTransfer){.session = session, .end = recon_n};
}

static uint64_t recon_requested, recon_requester;
// (RECONALL, 2026-12-18: late joiners / reloads missed quest and Divine Beast progress flags that were only sent
// as one-off EV_WORLD events: chest/quest flags the host itself set never entered the journal unless acq_send did.)
// The host periodically scans the known named progress flags (world.inc named table: quest steps, terminals,
// Clear_Remains, Die_PGanon, IsGet_App_*Relic, towers, rune flags...) and records the ones that are set. Receivers
// get them through the existing force replay, where the usual area/distance rule is bypassed.
#ifndef COOP_SYNC_TEST
static uint64_t recon_scan_ns;
static int recon_scan_i;
static void recon_scan_local_flags(uint64_t now) {
    if (now < recon_scan_ns || !local_in_world() || !player_info_ptr()) return;
    recon_scan_ns = now + 1000000000ull;
    char area[96];
    uint32_t ar = local_area(area, sizeof area);
    float pos[3] = {0};
    memcpy(pos, (const void *)(uintptr_t)(player_info_ptr() + 0x88), 12);
    for (int k = 0; k < 32; k++) {
        if (recon_scan_i >= named_n) { recon_scan_i = 0; break; }
        const char *nm = named[recon_scan_i++].name;
        if (!nm[0] || !strncmp(nm, "MainField_Enemy_", 16) || !strncmp(nm, "Location_", 9) ||
            !strncmp(nm, "Open_Dungeon", 12) || !strncmp(nm, "Enter_Dungeon", 13) || strstr(nm, "TBox_") ||
            !strncmp(nm, "MainField_Obj_", 14))
            continue;
        if (gdt_get_bool(nm) != 1) continue;
        EvWorld w;
        memset(&w, 0, sizeof w);
        snprintf(w.flag, sizeof w.flag, "%s", nm);
        w.area = ar;
        memcpy(w.pos, pos, 12);
        int before = recon_n;
        recon_note_local(&w, NULL, 0);
        if (recon_n > before) LOG("[coop] recon: local progress recorded %s\n", nm);
    }
}
#endif
static void recon_frame(Cpu *c, uint64_t now) {
    (void)c;
    if (!recon_on() || !coop_net_on()) {
        recon_requested = 0;
        memset(recon_tx, 0, sizeof recon_tx);
        return;
    }
    if (!coop_net_is_host()) {
        // Other guests joining do not invalidate our copy.
        uint64_t ours, host;
        if (!(coop_net_world_players(5.0) & 1) || !coop_net_dish_session(0, &ours, &host)) {
            recon_requested = 0;
            return;
        }
        static const uint8_t empty = 0;
        static bool was_in;
        bool in = local_in_world();
        if (!in) recon_requested = 0;  // (RECONALL) a reload/respawn leaves the world: ask for a fresh snapshot on return
        else if (!was_in) recon_requested = 0, recon_requester = 0;
        was_in = in;
        if (host && (host != recon_requested || ours != recon_requester) && local_in_world() &&
            coop_net_send_event(COOP_EV_WORLD_REQ, &empty, 0)) recon_requested = host, recon_requester = ours;
        return;
    }
    recon_requested = 0;
#ifndef COOP_SYNC_TEST
    recon_scan_local_flags(now);
#endif
    for (int pid = 1; pid < COOP_MAX_PLAYERS; pid++) {
        ReconTransfer *t = &recon_tx[pid];
        if (!t->session || now < t->next_ns) continue;
        if (t->session != coop_net_player_session(pid)) {
            *t = (ReconTransfer){0};
            continue;
        }
        int budget = 8;
        while (t->cursor < t->end) {
            const ReconEntry *e = &recon_entries[t->cursor];
            int cost = 1 + e->n_items;
            if (cost > budget && budget != 8) break;  // allow a single nine-event record
            EvWorld w = {.hashid = e->hashid, .area = e->area};
            memcpy(w.pos, e->pos, sizeof w.pos);
            snprintf(w.flag, sizeof w.flag, "%s", e->flag);
            EvItem items[RECON_ITEMS] = {0};
            for (int k = 0; k < e->n_items; k++) {
                items[k].count = e->items[k].count;
                snprintf(items[k].name, sizeof items[k].name, "%s", e->items[k].name);
            }
            if (!coop_net_queue_replay(pid, t->session, &w, items, e->n_items)) break;
            t->cursor++;
            budget -= cost;
        }
        t->next_ns = now + 50000000ull;
        if (t->cursor >= t->end) *t = (ReconTransfer){0};
    }
}
