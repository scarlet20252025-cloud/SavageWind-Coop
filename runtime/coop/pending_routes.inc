// Reliable order is per sender. Local retries use a separate slot.
static int pending_by_origin[COOP_MAX_PLAYERS + 1] = {-1,-1,-1,-1,-1,-1,-1,-1,-1};
#define world_pend_cur pending_by_origin[(unsigned)world_ev_origin < COOP_MAX_PLAYERS ? world_ev_origin : COOP_MAX_PLAYERS]
static void pending_remove(int index, int last) {
    for (int o = 0; o <= COOP_MAX_PLAYERS; o++) {
        if (pending_by_origin[o] == index) pending_by_origin[o] = -1;
        else if (pending_by_origin[o] == last) pending_by_origin[o] = index;
    }
}

// A reward can arrive several packets after its flag. Local pending retries
// and each network origin have independent chest, map and held-scene context.
typedef struct {
    bool taken, chest, map;
    bool clear_done;  // (#31 v0.6.9.4) Clear_<shrine> was already on before CompleteTreasure arrived
    char shrine[16];
    int held;  // one-based index, zero = no held scene
} RewardRoute;
static RewardRoute reward_routes[COOP_MAX_PLAYERS + 1];
static RewardRoute *reward_route(void) {
    return &reward_routes[(unsigned)world_ev_origin < COOP_MAX_PLAYERS ? world_ev_origin : COOP_MAX_PLAYERS];
}
static void reward_begin(void) {
    *reward_route() = (RewardRoute){0};
    world_pend_cur = -1;
}
static void reward_release(int slot) {
    for (int i = 0; i <= COOP_MAX_PLAYERS; i++)
        if (reward_routes[i].held == slot + 1) reward_routes[i].held = 0;
}
static void reward_reset(void) {
    memset(reward_routes, 0, sizeof reward_routes);
    for (int i = 0; i <= COOP_MAX_PLAYERS; i++) pending_by_origin[i] = -1;
}

// Keep only the unobserved balance after a partial grant. Credits from the
// local monk apply to this shrine only, never to a different shrine's item.
static int orb_due(int same, int other, int before, int current) {
    if (before < 0 || current < 0) return -1;
    int gained = current > before ? current - before : 0;
    return (same > gained ? same - gained : 0) + other;
}
