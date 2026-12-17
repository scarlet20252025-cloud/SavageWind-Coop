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

// (NPCMULTI) Placed NPC ownership across all world guests (was: the world partner only). The guest nearest to the
// NPC runs it; the host (0) keeps it unless a guest is NPC_MARGIN m nearer, or someone is close enough to talk, or
// the host is paused. Changes wait NPC_HOLD_NS to stop owner flapping, except a forced hand-over (paused, talk) or
// the current owner no longer having the NPC loaded. mask: guests in this area that have it loaded; d[pid]: their
// player distance to the NPC; host_d: our player distance; cur: current owner (0 host); since_ns: when it changed.
#define NPC_TALK_R 4.0f
#define NPC_TALK_LEAVE_R 5.0f
#define NPC_MARGIN 20.0f
#define NPC_HOLD_NS 10000000000ull
static int npc_owner_choice(unsigned mask, const float d[COOP_MAX_PLAYERS], float host_d,
                            int cur, uint64_t since_ns, uint64_t now, bool host_paused) {
    int best = -1;
    float best_d = 1e30f;
    for (int g = 1; g < COOP_MAX_PLAYERS; g++)
        if ((mask & (1u << g)) && d[g] < best_d) best = g, best_d = d[g];
    if (best < 0) return 0;  // no guest has it loaded: the host runs it
    if (host_paused) return best;  // a paused host hands it to the nearest guest at once
    if (host_d < NPC_TALK_R && host_d <= best_d) return 0;  // our player is about to talk
    if (best_d < NPC_TALK_R && best_d < host_d) return best;  // that guest is about to talk
    bool cur_ok = cur > 0 && (mask & (1u << cur));
    int want = cur;
    if (cur > 0 && !cur_ok) want = best;  // the guest that had it lost it: pick another now
    else if (cur == 0) {
        if (best_d + NPC_MARGIN < host_d) want = best;
    } else {
        float cd = d[cur];
        if (best != cur && best_d + NPC_MARGIN < cd) want = best;
        else if (host_d + NPC_MARGIN < cd) want = 0;
    }
    if (want == cur) return cur;
    if (cur > 0 && !cur_ok) return want;  // forced: the owner is gone
    if (now >= since_ns && now - since_ns < NPC_HOLD_NS) return cur;
    return want;
}
