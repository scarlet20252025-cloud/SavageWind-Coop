static bool pot_scene(const char *event) {
    return event && !strcmp(event, "Demo001_0");
}
static bool ingredient_candidate(const char *name) {
    return !strncmp(name, "Item_", 5) || !strncmp(name, "Animal_Insect_", 14) ||
           !strncmp(name, "Animal_Fish_", 12) || !strncmp(name, "Animal_Crab_", 12);
}
// Start the grace period at release, not when the inventory menu opened.
static bool pot_defer(uint64_t *since, uint64_t now, bool near_pot, bool paused) {
    if (!near_pot) return false;
    if (!*since || paused) *since = now;
    return paused || now - *since < 450000000ull;
}
struct RiderMark { uint64_t actor, until; uint32_t id; };
static bool rider_recent(struct RiderMark *m, uint64_t actor, uint32_t id, uint64_t now) {
    return m->actor == actor && m->id == id && now < m->until;
}

// Riders stay paired with their native mount. Neither side may adopt, remove or replay them as pedestrians.
static bool road_rider(const char *name) {
    static const uint8_t n[] = {5, 6, 8, 14, 17, 21, 23, 25, 26, 33, 34, 35, 36, 40, 41};
    if (strncmp(name, "Npc_Road_", 9)) return false;
    int v = atoi(name + 9);
    for (size_t i = 0; i < sizeof n; i++)
        if (n[i] == v) return true;
    return false;
}
static bool road_sync_name(const char *n) {
    return (!strncmp(n, "Npc_Road_", 9) && !road_rider(n)) || !strncmp(n, "Animal_Donkey_", 14);
}

// A saddle alone cannot establish ownership, even when no rider has loaded.
static bool horse_pre_mount_enabled(const char *setting) {
    return setting && !strcmp(setting, "1");
}

// Presentation only. No save ownership is inferred from tack or actor name.
static bool horse_tack_matches(float distance) {
    return distance >= 0 && distance < 0.75f;
}
static bool horse_seat_mismatch(const float rel[12]) {
    return !isfinite(rel[3]) || !isfinite(rel[7]) || !isfinite(rel[11]) ||
           hypotf(rel[3], rel[11]) > 1.15f || fabsf(rel[7]) > 1.5f;
}
