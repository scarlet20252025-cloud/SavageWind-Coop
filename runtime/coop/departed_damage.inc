// A receiver keeps a high-water mark for the host's combined damage. If a
// guest disappears and the sum drops, later hits are swallowed until the sum
// catches up. Keep the departed contribution without retaining its actor/pose.
// Eight ways per bucket, oldest replaced on pressure. Network lock held.
typedef struct {
    uint64_t session, stamp;
    uint32_t hash, damage, floor;
} DepartedDamage;
#define DAMAGE_WAYS 8
static DepartedDamage departed[512][DAMAGE_WAYS];

static DepartedDamage *damage_bucket(uint32_t hash) {
    return departed[(hash * 2654435761u) >> 23];
}
static void damage_depart(int pid, uint64_t now) {
    if (!host_mode || !link_world(pid) || !other_world_guest(pid)) return;
    WorldLink *w = &wl[pid];
    for (int k = 0; k < w->n; k++) {
        if (!w->en[k].damage) continue;
        uint32_t h = w->en[k].hash;
        DepartedDamage *bucket = damage_bucket(h), *slot = bucket;
        for (int i = 0; i < DAMAGE_WAYS; i++) {
            if (!bucket[i].session) { slot = &bucket[i]; break; }
            if (bucket[i].stamp < slot->stamp) slot = &bucket[i];
        }
        *slot = (DepartedDamage){conn[pid].session, now, h, w->en[k].damage, w->dmg_floor[k]};
    }
}
static void damage_resume(int pid, int k, uint32_t hash) {
    if (!host_mode || pid <= 0 || !conn[pid].session) return;
    DepartedDamage *b = damage_bucket(hash);
    for (int i = 0; i < DAMAGE_WAYS; i++) {
        if (b[i].hash != hash || b[i].session != conn[pid].session) continue;
        wl[pid].en[k].damage = b[i].damage;
        wl[pid].dmg_floor[k] = b[i].floor;
        b[i] = (DepartedDamage){0};
        break;
    }
}
static uint64_t departed_sum(uint32_t hash, int except) {
    if (!host_mode) return 0;
    uint64_t sum = 0;
    DepartedDamage *b = damage_bucket(hash);
    for (int i = 0; i < DAMAGE_WAYS; i++) {
        if (!b[i].session || b[i].hash != hash || (except > 0 && b[i].session == conn[except].session)) continue;
        sum += b[i].damage - (except < 0 ? b[i].floor : 0);
    }
    return sum;
}
