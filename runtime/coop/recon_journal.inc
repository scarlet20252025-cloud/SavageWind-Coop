// ---- (RECON) host-authoritative session journal of shared world state (flags + their item grants) --------------
// (2026-12-16) Every shared world event the host sees is kept by flag crc: the EvWorld and the EV_ITEMs that came
// with it. A guest that joins or rejoins (a new player bit in the world mask) asks the host for the snapshot
// (COOP_EV_WORLD_REQ); the host sends each entry as COOP_EV_WORLD_REPLAY + its EV_ITEM grants, paced over the
// reliable event channel. A receiver applies an entry with force (world_force_apply: the area / distance rules of
// live events do not apply) if the flag is still off, so a late or returning player ends up with the chests /
// pickups / progress the host has; a flag already set is skipped (no item is given twice). While a guest loads,
// entries wait in the WORLD_PEND table (force) and are applied once it is back in the world. New event types 56/57:
// older builds ignore them (protocol 126 unchanged). SAVAGEWIND_COOP_RECON=0 turns the journal off.
#define RECON_MAX 512
#define RECON_ITEMS COOP_GRANT_MAX
typedef struct {
    char flag[80];
    uint32_t crc, hashid, area;
    float pos[3];
    uint8_t n_items;
    struct { char name[64]; int32_t count; } items[RECON_ITEMS];
} ReconEntry;
static ReconEntry recon_entries[RECON_MAX];
static int recon_n;
static int recon_cur_o[8] = {-1, -1, -1, -1, -1, -1, -1, -1};  // journal entry the EV_ITEMs from each origin go to
static int world_ev_origin = -1;  // (59) while an event is handled: the player it comes from (objects.inc)
static bool recon_on(void) {
    static int on = -1;
    if (on < 0) on = !(getenv("SAVAGEWIND_COOP_RECON") && !strcmp(getenv("SAVAGEWIND_COOP_RECON"), "0"));
    return on;
}
static int recon_find(const char *flag, uint32_t crc) {
    for (int i = 0; i < recon_n; i++)
        if (recon_entries[i].crc == crc && !strcmp(recon_entries[i].flag, flag)) return i;
    return -1;
}
static int recon_upsert(const char *flag, uint32_t hashid, uint32_t area, const float *pos) {
    if (!flag || !flag[0] || !recon_on()) return -1;
    // (VERIFY) flags whose live event takes a special early branch (never a normal world flag) are not journaled:
    // replaying them would just be rejected every retry (and Location_* has side effects in its handler).
    if (!strncmp(flag, "Location_", 9) || !strncmp(flag, "Open_Dungeon", 12) || !strncmp(flag, "Enter_Dungeon", 13))
        return -1;
    uint32_t crc = crc_of(flag);
    int i = recon_find(flag, crc);
    if (i < 0) {
        if (recon_n >= RECON_MAX) return -1;
        i = recon_n++;
        memset(&recon_entries[i], 0, sizeof recon_entries[i]);
        snprintf(recon_entries[i].flag, sizeof recon_entries[i].flag, "%s", flag);
        recon_entries[i].crc = crc;
    }
    if (hashid && !recon_entries[i].hashid) recon_entries[i].hashid = hashid;
    if (area && !recon_entries[i].area) recon_entries[i].area = area;
    if (pos) memcpy(recon_entries[i].pos, pos, 12);
    return i;
}
// Repeated wallet chunks are positional. A repeat from a second player
// must not double the same chest, but two 999 chunks are distinct.
static int recon_wallet_part[COOP_MAX_PLAYERS];
static void recon_note_world(const EvWorld *w) {  // (host) an accepted / stashed EV_WORLD
    int o = (world_ev_origin >= 0 ? world_ev_origin : 0) & 7;
    recon_wallet_part[o] = 0;
    recon_cur_o[o] = recon_upsert(w->flag, w->hashid, w->area, w->pos);
}
static void recon_note_item_o(int o, const EvItem *it) {  // (host) an EV_ITEM that followed the origin's EV_WORLD
    if (!it || !it->name[0] || it->count <= 0 || it->count > 999) return;
    int i = recon_cur_o[o & 7];
    if (i < 0 || i >= recon_n) return;
    ReconEntry *e = &recon_entries[i];
    int skip = !strcmp(it->name, "CurrentRupee") ? recon_wallet_part[o & 7]++ : 0;
    for (int k = 0; k < e->n_items; k++)
        if (!strcmp(e->items[k].name, it->name) && !skip--) { e->items[k].count = it->count; return; }
    if (e->n_items >= RECON_ITEMS) return;
    snprintf(e->items[e->n_items].name, sizeof e->items[e->n_items].name, "%s", it->name);
    e->items[e->n_items].count = it->count;
    e->n_items++;
}
static void recon_note_item(const EvItem *it) { recon_note_item_o((world_ev_origin >= 0 ? world_ev_origin : 0) & 7, it); }
static void recon_note_local(const EvWorld *w, const EvItem *items, int n) {  // (host) our own acq_send
    int i = recon_upsert(w->flag, w->hashid, w->area, w->pos);
    if (i < 0 || i >= recon_n) return;
    recon_wallet_part[0] = 0;
    recon_cur_o[0] = i;
    for (int k = 0; k < n; k++) recon_note_item_o(0, &items[k]);
}
