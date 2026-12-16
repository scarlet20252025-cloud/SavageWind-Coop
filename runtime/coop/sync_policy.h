#pragma once
// Retaliation requires the local attacker and bird, absent from EV_STORY.
static bool local_reaction(const char *flow) { return !strcmp(flow, "Demo013_0"); }

typedef struct { uint32_t hash; uint64_t until[COOP_MAX_PLAYERS]; } PlateLease;
static bool plate_active(const PlateLease *p, uint64_t now) {
    for (int i = 0; i < COOP_MAX_PLAYERS; ++i)
        if (p->until[i] > now) return true;
    return false;
}
static void plate_update(PlateLease *slots, int count, uint32_t hash, int sender,
                         uint64_t now, uint64_t duration) {
    if (!hash || (unsigned)sender >= COOP_MAX_PLAYERS) return;
    PlateLease *free_slot = NULL;
    for (int i = 0; i < count; ++i) {
        if (slots[i].hash == hash) {
            slots[i].until[sender] = duration ? now + duration : 0;
            return;
        }
        if (!free_slot && !plate_active(&slots[i], now)) free_slot = &slots[i];
    }
    if (!duration || !free_slot) return;
    *free_slot = (PlateLease){.hash = hash};
    free_slot->until[sender] = now + duration;
}
// A one-shot plate becomes the game's responsibility once it emits.
// Never unfix the latched rigid body to replay a delayed press.
static bool plate_finished(bool once, bool emitted, bool finished) {
    return finished || (once && emitted);
}
// Creation is stricter than keeping a visible copy during packet loss.
static bool wildlife_spawn_fresh(double pose_age, double loaded_age) {
    return pose_age >= 0 && pose_age < 0.65 && loaded_age >= 0 && loaded_age < 0.75;
}
