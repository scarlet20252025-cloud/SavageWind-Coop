// Reliable order is per sender. Local retries use a separate slot.
static int pending_by_origin[COOP_MAX_PLAYERS + 1] = {-1,-1,-1,-1,-1,-1,-1,-1,-1};
#define world_pend_cur pending_by_origin[(unsigned)world_ev_origin < COOP_MAX_PLAYERS ? world_ev_origin : COOP_MAX_PLAYERS]
static void pending_remove(int index, int last) {
    for (int o = 0; o <= COOP_MAX_PLAYERS; o++) {
        if (pending_by_origin[o] == index) pending_by_origin[o] = -1;
        else if (pending_by_origin[o] == last) pending_by_origin[o] = index;
    }
}
