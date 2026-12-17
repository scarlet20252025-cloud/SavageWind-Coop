// All helpers except coop_net_send_grant run under the network lock.
// Separate per-link queues avoid stalling a fast guest behind a slow guest. Only
// assign reliable IDs on admission; leave most wire slots free for other traffic.
_Static_assert(COOP_GRANT_MAX + 1 <= EVENT_QUEUE, "largest grant fits an empty queue");
#define GRANT_WINDOW (EVENT_QUEUE / 4)
static void grant_drain(int L) {
    WorldLink *w = &wl[L];
    while (w->queued) {
        int cost = (int)w->pending[w->head].id;
        if (w->out_count && w->out_count + cost > GRANT_WINDOW) break;
        for (int i = 0; i < cost; i++) {
            const CoopEvent *e = &w->pending[w->head];
            link_push(L, e->type & 255, e->data, e->len, e->type >> 8);
            w->head = (w->head + 1) % GRANT_BACKLOG;
        }
        w->queued -= cost;
    }
}
static void grant_append(WorldLink *w, int origin, uint16_t type, const void *data, int len, int cost) {
    CoopEvent *e = &w->pending[(w->head + w->queued++) % GRANT_BACKLOG];
    e->id = (uint32_t)cost;
    e->type = (uint16_t)(type | origin << 8);
    e->len = (uint16_t)len;
    memcpy(e->data, data, (size_t)len);
}

bool coop_net_send_grant(const EvWorld *world, const EvItem *items, int count, uint64_t *missed) {
    if (missed) memset(missed, 0, COOP_MAX_PLAYERS * sizeof *missed);
    if (!world || count < 0 || count > COOP_GRANT_MAX || (count && !items)) return false;
    pthread_mutex_lock(&lock);
    // Standalone flags are retried by their callers. Preflight the whole
    // broadcast so a retry cannot duplicate one already accepted elsewhere.
    if (!missed) {
        for (int L = 0; L < COOP_MAX_PLAYERS; L++) {
            if (link_on(L) && wl[L].queued + 1 + count > GRANT_BACKLOG) {
                pthread_mutex_unlock(&lock);
                return false;
            }
        }
    }
    bool any = false, all = true;
    for (int L = 0; L < COOP_MAX_PLAYERS; L++) {
        if (!link_on(L) || ((!host_mode || L == partner_pid) && !(have_peer && peer_session))) continue;
        WorldLink *w = &wl[L];
        any = true;
        if (w->queued + 1 + count > GRANT_BACKLOG) {
            if (missed) missed[L] = host_mode ? conn[L].session : peer_session;
            LOG("[coop] grant backlog full for player %d, rejected entire grant (%d items)\n", L, count);
            all = false;
            continue;
        }
        grant_append(w, 0, COOP_EV_WORLD, world, sizeof *world, 1 + count);
        for (int i = 0; i < count; i++) grant_append(w, 0, COOP_EV_ITEM, &items[i], sizeof *items, 0);
        grant_drain(L);
    }
    pthread_mutex_unlock(&lock);
    return any && all;
}

// A relayed grant arrives as individual events. Preserve each origin's FIFO and
// withhold the sender's ACK when even one destination cannot buffer the event.
static bool relay_room(int L, uint16_t type) {
    return type == COOP_EV_WORLD || type == COOP_EV_ITEM ? wl[L].queued < GRANT_BACKLOG :
                                                          wl[L].out_count < EVENT_QUEUE;
}
static bool relay_enqueue(int L, uint16_t type, const void *data, int len, int origin) {
    if (type != COOP_EV_WORLD && type != COOP_EV_ITEM) return link_push(L, type, data, len, origin);
    if (!relay_room(L, type)) return false;
    grant_append(&wl[L], origin, type, data, len, 1);
    grant_drain(L);
    return true;
}
