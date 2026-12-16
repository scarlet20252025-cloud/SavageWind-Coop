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
        if (host && (host != recon_requested || ours != recon_requester) && local_in_world() &&
            coop_net_send_event(COOP_EV_WORLD_REQ, &empty, 0)) recon_requested = host, recon_requester = ours;
        return;
    }
    recon_requested = 0;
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
