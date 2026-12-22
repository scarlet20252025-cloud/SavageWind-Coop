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

// (NPCTTL, 2026-12-19) How long a guest trusts the last host flag entry for an NPC before running its own AI.
// Inlined with NPC_MAX_AGE = 1.0 s until now. One Zora's Domain session (2026-12-19 00:00-00:22, guest 2, 3 players)
// logged 262 "follows the other side" and 253 "own AI again"; most releases said "no position from the other side"
// within 1 s of the last packet. Enemies raised the same window to 3 s (LYNELHOLD, ENEMY_FOLLOW_MAX_AGE) for exactly
// this flap: a lost packet or a missing slot made both sides run the AI, then snap back on the next packet.
// known: a flag entry exists for this hash; age: seconds since it arrived; flags: its low flags bits.
#define NPC_MAX_AGE 3.0
static bool npc_host_runs(bool known, double age, uint32_t flags, double max_age) {
    return known && age >= 0 && age < max_age && (flags & COOP_ENEMY_LOADED) && !(flags & COOP_ENEMY_GUEST_RUNS);
}
// (NPCSTEP) The follower's catch-up fraction for one frame lasting dt_s seconds. The old fixed 0.3 per frame meant
// 30% at 60 fps, 15% at 30 fps and 45% at 120 fps; same formula as enemies' follow_step, so the catch-up per second
// stays 1 - 0.7^60 at any frame rate.
static float npc_follow_step(float dt_s) {
    float f = dt_s * 60.0f;
    if (f < 0.01f) f = 0.01f;
    if (f > 6.0f) f = 6.0f;
    float k = 1.0f - powf(0.7f, f);
    if (k > 1.0f) k = 1.0f;
    return k;
}
// (NPCKEEP) Which candidates stay in the NPC_SYNC_MAX table. dist[] is nearest first; known[] marks actors already
// tracked (and alive). A known entry needs a newcomer at least NPC_KEEP_BONUS m nearer to lose its slot: without it
// Npc_Zora028/029 were re-"tracked" 42/34 times in one session at the 16-slot boundary of Zora's Domain (30 NPCs
// came within range of the three players), each time losing follow state and re-running own AI. Returns the picked
// candidate indices in their original (distance) order.
#define NPC_KEEP_BONUS 5.0f
static int npc_keep_pick(const float *dist, const bool *known, int n, int max, int *out) {
    if (n > 64) n = 64;
    if (max > 64) max = 64;
    float score[64];
    int order[64];
    for (int i = 0; i < n; i++) score[i] = dist[i] - (known[i] ? NPC_KEEP_BONUS : 0.0f), order[i] = i;
    for (int a = 1; a < n; a++) {
        int t = order[a], b = a;
        while (b > 0 && score[order[b - 1]] > score[t]) order[b] = order[b - 1], b--;
        order[b] = t;
    }
    bool chosen[64] = {false};
    int c = 0;
    for (int k = 0; k < n && c < max; k++) chosen[order[k]] = true, c++;
    int m = 0;
    for (int i = 0; i < n && m < max; i++)
        if (chosen[i]) out[m++] = i;
    return m;
}

// (OBJARB, 2026-12-19) Shared physics body ownership (objects.inc). An active local interaction (carry / Stasis /
// Magnesis / gyro) keeps the body and bumps its generation above an equal or newer remote claim; without the bump
// the remote side adopted the newer claim while the holder kept its old one, so both sent different poses of the
// same body (the "Magnesis-controlled item twitches" report). theirs: a fresh owned remote sample; gens wrap at 16 bit.
static bool obj_active_keep(bool local_owner, bool theirs, int remote_gen, int local_gen) {
    return !local_owner || (theirs && (int16_t)(remote_gen - local_gen) >= 0);
}
// (MENUDROP2, 2026-12-21) A real item dropped from the menu lies 1.6-3.5 m in front of Link and at least ~1.5 m from
// his bones (live log). Opening the weapon wheel moved the equipped weapon actor to 0.7 m from Link and 0.61 m from a
// bone, which the old 0.7 m / 0.6 m thresholds accepted as a menu drop: a weapon copy appeared and flew on the other
// players' screens, then vanished when the pouch never lost it. Keep a clear margin between both shapes.
static inline bool drop_menu_shape_ok(float dx, float dz, float bone_dist, bool was_held) {
    return dx * dx + dz * dz >= 1.2f * 1.2f && bone_dist >= (was_held ? 1.0f : 0.8f);
}

// A body the other side is actively moving is not taken over by our passive proximity alone: only our own active
// interaction (carry / Stasis / Magnesis / gyro) may claim it while moving. (MAGPROX-REVERT, 2026-12-22: removing the
// old near-player exception broke Magnesis takeover: MAGDIAG showed mag_held is the Magnesis component this, not
// actor/rb/body, so local_active is never true for a real Magnesis grab; a player pulling an object the other side
// owns was then never allowed to claim it while moving. The user confirmed Magnesis sync worked before the 9abcca4
// MAGPROX change. Restore the upstream/pre-change exception: within 2 m of the body and closer than its remote owner
// (plus BOTHNEAR margin when the owner is within 3 m) may still claim it.)
static bool obj_moving_claim_ok(bool shrine_calm, bool remote_moving, bool local_active,
                                float my_d, float owner_d, float near_margin) {
    return !shrine_calm || !remote_moving || local_active ||
           (my_d < 2.0f && my_d + near_margin < owner_d);
}

// (WOODFIX, 2026-12-21) Fire events for run-time firewood bundles (hash 0) are matched by position. Two bundles lying
// 0.8-0.9 m apart are different fires, not duplicates: only merge events with the same map hash, or with the same
// wanted state and within 0.2 m (a retransmission / the same fire reported twice).
static inline bool fire_event_dup(bool same_hash, float dist_sq, bool same_want) {
    return same_hash || (dist_sq < 0.04f && same_want);
}
// Prefer a local still-unlit Obj_FireWoodBundle when the other game says a bundle was lit: it turns into the same
// FireWoodFromBundle by itself, while an already lit fire of the same kind must not swallow the event.
static inline int fire_match_rank(bool want_lit, bool is_bundle, bool lit) {
    return want_lit && is_bundle && !lit ? 0 : 1;
}
// If a lit run-time fire (hash 0) has no matching object here after 0.5 s (the sender's dropped bundle was replaced
// by FireWoodFromBundle and its copy removed here), the receiver creates the campfire itself.
static inline bool fire_spawn_missing(uint32_t hash, bool want_lit, uint64_t age_ns) {
    return hash == 0 && want_lit && age_ns >= 500000000ull;
}
// (HELD2, 2026-12-21) Same-area world players stay in ObjNear regardless of distance: the overworld 120 m limit made
// "together" false when the carrier walked away from every teammate, freezing remote-owned copies at the last spot.
// Discovery is still limited to 120 m in obj_found; claim/parking radii are unchanged in objects_frame.
static inline bool obj_peer_syncable(bool have, double age, bool in_world, bool same_area) {
    return have && age < 3.0 && in_world && same_area;
}
// (WILDORIGIN, 2026-12-21) A wildlife poll's previous token is valid only against the roster last sent to that same
// guest (host keeps one per origin now) and only while it is less than 4 s old. The old shared roster/token made one
// guest's poll invalidate another guest's caught[] removal and CATCHONE race check.
static inline bool wild_prev_ok(uint32_t previous, uint32_t sent_token, uint64_t sent_ns, uint64_t now_ns) {
    return previous && previous == sent_token && sent_ns && now_ns > sent_ns && now_ns - sent_ns < 4000000000ull;
}
// (STORYOLDEST, 2026-12-21) When the fixed story pending/ACK queues are full, evict the OLDEST entry (smallest
// timestamp), not always slot 0: slot 0 could be the newest while older retries are still pending.
static inline int slot_oldest(const uint64_t *at, int n) {
    int k = 0;
    for (int i = 1; i < n; i++)
        if (at[i] < at[k]) k = i;
    return k;
}
// (FARARROW-HEAD, 2026-12-21) With partner arrows "Always" (ARROWONSCREEN=0) and the over-head arrow on, an on-screen
// teammate within LOOKS_TAG_FAR still gets the small overhead arrow even when it has no rendered actor yet (far_av
// entry with sent position): in_tag_frustum_ok required an actor, so an on-screen far entry <=15 m got no arrow at all.
static inline bool arrow_head_frustum(float dist, float tag_far, float z, float x, float y) {
    return dist <= tag_far && z >= 0.3f && fabsf(x) <= 1.2f && fabsf(y) <= 1.2f;
}
