// Part of runtime/coop.c (included there, same translation unit): house doors the other player opens open here too.
// (2026-11-21, 11-20 evening play: "the other Link goes right through the doors, the door they open stays shut in my
// game".) Facts (map data + Ghidra, 2026-11-21): village doors are TwnObj_*Door*
// actors (Kakariko TwnObj_Village_SheikerDoor_A_01: AI SlideDoor, AS "Slide" / "Close_Slide"; Hateno push doors: AI
// Door, AS "Push_L" / "Push_R" / "Close_L" / "Close_R", auto close after 135 frames; double doors: AI GatefoldDoor, AS
// "In" / "InClose" / "Out" / "OutClose"). The player opens one with a Door* AS (DoorSlideOpenL/R, DoorPushOpenL/R,
// DoorPushDouble, DoorPullOpen) while the door's AI plays its own open AS.
// Here: when an avatar starts a Door* AS (it plays the other player's own AS: tree mode), the nearest TwnObj_*Door*
// within DOOR_NEAR_M plays its open AS in our game, and its close AS DOOR_OPEN_NS later. Only the look: the door's
// AI and collision stay as they are (our own Link still opens it normally). SAVAGEWIND_COOP_DOORS=0: off.
#define DOOR_NEAR_M 3.0f
#define DOOR_OPEN_NS 3500000000ull
#define DOOR_MAX 4
static struct {
    uint64_t actor, rb;
    unsigned id;
    uint64_t close_ns;
    char close_as[16];
    float orig[12];
    bool shifted;
} doors[DOOR_MAX];
// (2026-12-17, DOORSTATE) Off by default: this is animation-only (the door's AI and collision stay local), so the
// remote side can look open while its real door is still closed and the local player cannot pass or gets stuck inside.
// A real state sync needs the door AI/collision, not play_anim. SAVAGEWIND_COOP_DOORS=1 brings the old look back.
// (DOORSLIDE, 2026-12-17) DISABLED BY DEFAULT after a real regression: after remote opens/closes, playing the door's
// look AS on the local door actor left the local player unable to open that door from inside (19:55 report, armor
// shop). The old look-only path already had that hazard; the rigid-body shift did not cure the interaction state.
// Keep the implementation behind SAVAGEWIND_COOP_DOORS=1 for experiments only; DOORAI stays off too.
static bool doors_on(void) {
    static int c_ = -1;
    if (c_ < 0) c_ = getenv("SAVAGEWIND_COOP_DOORS") && !strcmp(getenv("SAVAGEWIND_COOP_DOORS"), "1");
    return c_;
}
static bool door_name(const char *n) { return !strncmp(n, "TwnObj_", 7) && strstr(n, "Door"); }
struct DoorFind { float p[3], best; uint64_t a; char name[48]; };
static void door_seen(Cpu *c, uint64_t a, const char *name, void *ctx) {
    (void)c;
    struct DoorFind *f = ctx;
    float dx = LDF32(a + ACTOR_MTX + 12) - f->p[0], dy = LDF32(a + ACTOR_MTX + 28) - f->p[1],
          dz = LDF32(a + ACTOR_MTX + 44) - f->p[2];
    float d = dx * dx + dy * dy + dz * dz;
    if (d < f->best) f->best = d, f->a = a, snprintf(f->name, sizeof f->name, "%s", name);
}
static void door_alive(Cpu *c, uint64_t a, const char *name, void *ctx) {
    (void)c, (void)name;
    struct DoorFind *f = ctx;
    if (a == f->a) f->best = 1;
}
// (DOORAI, 2026-12-17) Native house-door opening through the game's own AI. The .sbactorpack of TwnObj_*Door*
// contains AI program Root(BasicStatusRoot) -> DoorRoot with children Close / Open / Wait (SInst: Open_L_AS/Open_R_AS
// Slide, Close_L_AS/Close_R_AS Close_Slide, CloseWaitFrame 135; push/pull doors have their own AS in the same child
// actions). A_AI_CHANGE_CHILD(ai, "Open", NULL) makes the door AI open itself: real animation, collision and the
// automatic close. The DoorRoot AI object hangs under actor+0x558 (same tree walk as water.inc wp_find_ai,
// LD64(obj+8)==actor); it is identified by its four AS-name fields at +0x50/+0x60/+0x70/+0x80 (the action object has
// a copy of the strings at other offsets and is not an AI). If no AI object is found the caller falls back to the
// legacy look-only path only when SAVAGEWIND_COOP_DOORS=1.
static bool door_ai_on(void) {
    // EXPERIMENTAL, OFF BY DEFAULT: switching the DoorRoot AI child to "Open" only makes A_AI_IS_CHILD say Open for
    // one update; the DoorOpenAndClose action returns to Wait within 0.1 s without opening the door (measured in
    // single-player, Kakariko SheikerDoor). The real door trigger (player action signal / params / collision) is not
    // reproduced yet. SAVAGEWIND_COOP_DOORAI=1 enables this probe only.
    static int c_ = -1;
    if (c_ < 0) c_ = getenv("SAVAGEWIND_COOP_DOORAI") && !strcmp(getenv("SAVAGEWIND_COOP_DOORAI"), "1");
    return c_;
}
static uint64_t door_ai_mem;
static uint64_t door_ai_ensure(void) {
    if (!door_ai_mem) door_ai_mem = (uint64_t)(uintptr_t)hle_alloc(0x200);
    return door_ai_mem;
}
static bool door_ai_is_child(Cpu *c, uint64_t ai, const char *name) {
    uint64_t mem = door_ai_ensure();
    if (!mem || !in_guest(ai)) return false;
    ST64(mem, LD64(A_SAFESTRING_VT_SLOT) + 0x10);
    ST64(mem + 8, mem + 0x40);
    snprintf((char *)(uintptr_t)(mem + 0x40), 0x40, "%s", name);
    Cpu saved = *c;
    c->x[0] = ai, c->x[1] = mem;
    guest_call(c, A_AI_IS_CHILD);
    bool r = (c->x[0] & 1) != 0;
    *c = saved;
    return r;
}
static void door_ai_change(Cpu *c, uint64_t ai, const char *name) {
    uint64_t mem = door_ai_ensure();
    if (!mem || !in_guest(ai)) return;
    snprintf((char *)(uintptr_t)(mem + 0x100), 0x40, "%s", name);
    memset((void *)(uintptr_t)(mem + 0x180), 0, 0x80);
    Cpu saved = *c;
    c->x[0] = ai, c->x[1] = mem + 0x100, c->x[2] = mem + 0x180;
    guest_call(c, A_AI_CHANGE_CHILD);
    *c = saved;
}
// The DoorRoot AI's four AS-name fields (Open_L, Open_R, Close_L, Close_R) are SafeString-like pointers to short
// identifier strings at +0x50/+0x60/+0x70/+0x80 (observed in Kakariko's TwnObj_Village_SheikerDoor_A_01).
static bool door_ai_as_strings(uint64_t p) {
    static const uint32_t offs[] = {0x50, 0x60, 0x70, 0x80};
    if (!in_guest(p) || !in_guest(p + 0x200)) return false;
    for (unsigned i = 0; i < sizeof offs / sizeof *offs; i++) {
        uint64_t q = LD64(p + offs[i]);
        if (!in_guest(q) || !in_guest(q + 32)) return false;
        const char *str = (const char *)(uintptr_t)q;
        int k = 0;
        while (k < 31 && str[k] && ((str[k] >= 'A' && str[k] <= 'Z') || (str[k] >= 'a' && str[k] <= 'z') ||
                                   (str[k] >= '0' && str[k] <= '9') || str[k] == '_')) k++;
        if (k < 1 || str[k]) return false;
    }
    return true;
}
// DoorRoot AI objects of this actor (under actor+0x558), matching the four AS-name fields above.
static int door_ai_find(uint64_t actor, uint64_t *out, int max) {
    int n = 0;
    uint64_t ctrl = LD64(actor + 0x558);
    if (!in_guest(ctrl) || (ctrl & 7) || !in_guest(ctrl + 0x300)) return 0;
#define DOOR_AI_TRY(x) do { \
        uint64_t _p = (x); \
        if (n < max && in_guest(_p) && !(_p & 7) && LD64(_p + 8) == actor && door_ai_as_strings(_p)) { \
            bool _dup = false; \
            for (int _k = 0; _k < n; _k++) _dup = _dup || out[_k] == _p; \
            if (!_dup) out[n++] = _p; \
        } \
    } while (0)
    DOOR_AI_TRY(ctrl);
    for (uint32_t o = 0; o < 0x300; o += 8) {
        uint64_t p = LD64(ctrl + o);
        if (!in_guest(p) || (p & 7) || !in_guest(p + 0x48)) continue;
        DOOR_AI_TRY(p);
        for (uint32_t o2 = 0; o2 < 0x200 && in_guest(p + o2 + 8); o2 += 8) {
            uint64_t q = LD64(p + o2);
            if (!in_guest(q) || (q & 7) || !in_guest(q + 0x48)) continue;
            DOOR_AI_TRY(q);
            for (uint32_t o3 = 0; o3 < 0x100 && in_guest(q + o3 + 8); o3 += 8) DOOR_AI_TRY(LD64(q + o3));
        }
    }
#undef DOOR_AI_TRY
    return n;
}
// The DoorRoot AI is the candidate whose children include Wait / Open / Close (only that one is touched).
static bool door_ai_is_door(Cpu *c, uint64_t ai) {
    return door_ai_is_child(c, ai, "Wait") || door_ai_is_child(c, ai, "Open") || door_ai_is_child(c, ai, "Close");
}
static uint64_t door_ai_pick(Cpu *c, uint64_t actor) {
    uint64_t ais[16];
    int n = door_ai_find(actor, ais, 16);
    for (int i = 0; i < n; i++)
        if (door_ai_is_door(c, ais[i])) return ais[i];
    return 0;
}
// Make the game's own door AI play its Open child (animation + collision + auto close). False if no door AI was found.
static bool door_ai_open(Cpu *c, uint64_t actor, bool verbose) {
    uint64_t ais[16];
    int n = door_ai_find(actor, ais, 16);
    bool ok = false;
    for (int i = 0; i < n; i++) {
        bool cand = door_ai_is_door(c, ais[i]);
        if (verbose) LOG("[coop] doors: candidate %d/%d vt %llx door=%d\n", i, n, (unsigned long long)LD64(ais[i]), cand);
        if (!cand) continue;
        bool was = door_ai_is_child(c, ais[i], "Open");
        if (!was) door_ai_change(c, ais[i], "Open");
        bool now = door_ai_is_child(c, ais[i], "Open");
        LOG("[coop] doors: door AI %d/%d vt %llx Open %d -> %d\n", i, n, (unsigned long long)LD64(ais[i]), was, now);
        if (now || was) ok = true;
    }
    return ok;
}
// (DOORPROBE, SAVAGEWIND_COOP_DOORPROBE=1) read-only engine probe: while the local Link opens a door, log the local
// Door* AS, each nearby DoorRoot AI child transition (Open/Close/Wait) and every qword that changes in the AI object
// (first 0x180 bytes). This captures the real trigger chain (action params / flags / state) without changing the game.
static bool door_probe_on(void) {
    static int c_ = -1;
    // Production default OFF; SAVAGEWIND_COOP_DOORPROBE=1 enables the read-only probe in test builds.
    if (c_ < 0) c_ = getenv("SAVAGEWIND_COOP_DOORPROBE") && !strcmp(getenv("SAVAGEWIND_COOP_DOORPROBE"), "1");
    return c_;
}
struct DoorProbeSeen { uint64_t a; char name[48]; float d; };
static struct { struct DoorProbeSeen s[16]; int n; float p[3]; } dp_seen;
static void dp_seen_cb(Cpu *c, uint64_t a, const char *name, void *ctx) {
    (void)c, (void)ctx;
    if (dp_seen.n >= 16) return;
    float q[3];
    float d = actor_dist(a, dp_seen.p, q);
    if (d > 25.0f) return;
    dp_seen.s[dp_seen.n].a = a, dp_seen.s[dp_seen.n].d = d;
    snprintf(dp_seen.s[dp_seen.n].name, sizeof dp_seen.s[dp_seen.n].name, "%s", name);
    dp_seen.n++;
}
struct DoorProbeState { uint64_t actor, ai, body; char name[48]; int state, frames; uint64_t snap[48]; bool snap_ok; float last_mtx[3], last_bpos[3]; int mtx_ok; };
static struct DoorProbeState door_pr[16];
static int door_pr_n;
static void door_probe_frame(Cpu *c) {
    if (!door_probe_on() || !player_info_ptr() || spawn_hold()) return;
    uint64_t now = plat_now_ns();
    uint64_t pi = player_info_ptr();
    uint64_t pa = in_guest(pi) && in_guest(pi + 0x60) ? LD64(pi + 0x60) : 0;
    char as[32] = "";
    if (in_guest(pa)) as_name_slot(c, pa, 0, as, sizeof as);
    static char last_as[32];
    if (strcmp(as, last_as) == 0) { /* same */ }
    else if (!strncmp(as, "Door", 4)) LOG("[coop] doors: PROBE local AS -> %s\n", as);
    else if (!strncmp(last_as, "Door", 4)) LOG("[coop] doors: PROBE local AS %s -> %s\n", last_as, as[0] ? as : "(none)");
    snprintf(last_as, sizeof last_as, "%s", as);
    static uint64_t scan_ns;
    if (now >= scan_ns) {
        scan_ns = now + 500000000ull;
        player_pos(dp_seen.p);
        dp_seen.n = 0;
        walk_actors(c, door_name, dp_seen_cb, NULL);
        for (int i = 0; i < door_pr_n; i++) {
            bool seen = false;
            for (int k = 0; k < dp_seen.n; k++) if (dp_seen.s[k].a == door_pr[i].actor) seen = true;
            if (!seen) { LOG("[coop] doors: PROBE untrack %s\n", door_pr[i].name); door_pr[i--] = door_pr[--door_pr_n]; }
        }
        for (int k = 0; k < dp_seen.n; k++) {
            bool have = false;
            for (int i = 0; i < door_pr_n; i++) if (door_pr[i].actor == dp_seen.s[k].a) have = true;
            if (have || door_pr_n >= 16) continue;
            struct DoorProbeState *d = &door_pr[door_pr_n++];
            memset(d, 0, sizeof *d);
            d->actor = dp_seen.s[k].a, d->ai = door_ai_pick(c, d->actor), d->state = -1;
            d->body = enemy_body(d->actor);
            snprintf(d->name, sizeof d->name, "%s", dp_seen.s[k].name);
            LOG("[coop] doors: PROBE track %s dist=%.1f actor=%llx ai=%llx body=%llx\n", d->name, dp_seen.s[k].d,
                (unsigned long long)d->actor, (unsigned long long)d->ai, (unsigned long long)d->body);
        }
    }
    for (int i = 0; i < door_pr_n; i++) {
        if (!door_pr[i].ai || !in_guest(door_pr[i].ai)) continue;
        int st = door_ai_is_child(c, door_pr[i].ai, "Open") ? 1 :
                 door_ai_is_child(c, door_pr[i].ai, "Close") ? 2 :
                 door_ai_is_child(c, door_pr[i].ai, "Wait") ? 3 : 0;
        if (st != door_pr[i].state) {
            LOG("[coop] doors: PROBE %s actor=%llx ai=%llx AI state %d -> %d (%s) localAS=%s\n", door_pr[i].name,
                (unsigned long long)door_pr[i].actor, (unsigned long long)door_pr[i].ai, door_pr[i].state, st,
                st == 1 ? "Open" : st == 2 ? "Close" : st == 3 ? "Wait" : "other", as[0] ? as : "-");
            door_pr[i].state = st;
            uint64_t snap[48];
            for (uint32_t o = 0; o < 48; o++) snap[o] = LD64(door_pr[i].ai + o * 8);
            if (door_pr[i].snap_ok) {
                for (uint32_t o = 0; o < 48; o++)
                    if (snap[o] != door_pr[i].snap[o])
                        LOG("[coop] doors: PROBE %s ai+0x%x: %llx -> %llx\n", door_pr[i].name, o * 8,
                            (unsigned long long)door_pr[i].snap[o], (unsigned long long)snap[o]);
            }
            memcpy(door_pr[i].snap, snap, sizeof snap);
            door_pr[i].snap_ok = true;
        }
        // (DOORPROBE) actor matrix and rigid-body position: shows when the door (and its collision body) really moves.
        if (door_pr[i].body && in_guest(door_pr[i].body)) {
            float mtx[3] = {LDF32(door_pr[i].actor + ACTOR_MTX + 12), LDF32(door_pr[i].actor + ACTOR_MTX + 28),
                            LDF32(door_pr[i].actor + ACTOR_MTX + 44)};
            float bp[3] = {LDF32(door_pr[i].body + 0x1a0), LDF32(door_pr[i].body + 0x1a4), LDF32(door_pr[i].body + 0x1a8)};
            bool moved = !door_pr[i].mtx_ok;
            for (int k = 0; k < 3 && !moved; k++)
                if (fabsf(mtx[k] - door_pr[i].last_mtx[k]) > 0.02f || fabsf(bp[k] - door_pr[i].last_bpos[k]) > 0.02f) moved = true;
            if (moved) {
                LOG("[coop] doors: PROBE %s actor %.2f %.2f %.2f body %.2f %.2f %.2f\n", door_pr[i].name, mtx[0], mtx[1],
                    mtx[2], bp[0], bp[1], bp[2]);
                memcpy(door_pr[i].last_mtx, mtx, sizeof mtx), memcpy(door_pr[i].last_bpos, bp, sizeof bp);
                door_pr[i].mtx_ok = 1;
            }
        }
    }
}
// (DOORSLIDE experiment) the door's main rigid-body wrapper (havok body at actor+0x190 -> +0x78, wrapper +0x18) and
// a keyframed shift of that body along the door actor's local X axis (same direction the door AS slides the mesh).
static uint64_t door_body_rb(uint64_t actor) {
    if (!in_guest(actor) || !in_guest(actor + 0x200)) return 0;
    uint64_t pi = LD64(actor + 0x190), body = in_guest(pi) ? LD64(pi + 0x78) : 0;
    if (in_guest(body) && LD64(body) == RIGID_BODY_VT) {
        uint64_t rb = LD64(body + 0x18);
        if (in_guest(rb) && LD64(rb + 0x78) == body) return rb;
    }
    body = enemy_body(actor);
    if (in_guest(body) && LD64(body) == RIGID_BODY_VT) {
        uint64_t rb = LD64(body + 0x18);
        if (in_guest(rb) && LD64(rb + 0x78) == body) return rb;
    }
    return 0;
}
static void door_body_shift(const float base[12], float shift, float out[12]) {
    memcpy(out, base, 48);
    for (int r = 0; r < 3; r++) out[r * 4 + 3] += base[r * 4] * shift;  // local X column in the 3x4 matrix
}

// (DOORNATIVE, experimental opt-in) The game's own DoorRoot action start (1.9.0 main): Open = 0x700082790c,
// owner = 0x700151ec28. Guarded by first-instruction checks; disabled unless SAVAGEWIND_COOP_DOORS_NATIVE=1.
#define DOOR_FN_OPEN32  0x700082790cull
#define DOOR_FN_OWNER   0x700151ec28ull
static bool door_native_on(void) {
    static int c_ = -1;
    if (c_ < 0) c_ = getenv("SAVAGEWIND_COOP_DOORS_NATIVE") && !strcmp(getenv("SAVAGEWIND_COOP_DOORS_NATIVE"), "1");
    return c_;
}
static bool door_native_ok(void) {
    static int ok = -1;
    if (ok < 0) {
        ok = LD32(DOOR_FN_OPEN32) == 0xa9ba7bfdu && LD32(DOOR_FN_OWNER) == 0xf0004ba0u;
        if (!ok) LOG("[coop] doors: native door code check failed (1.9.0 addresses); native open disabled\n");
    }
    return ok != 0;
}
static uint64_t door_native_mem;
static bool door_native_call(Cpu *c, uint64_t ai, const char *as) {
    if (!door_native_ok() || !in_guest(ai) || !as || !as[0]) return false;
    if (!door_native_mem) door_native_mem = (uint64_t)(uintptr_t)hle_alloc(0x100);
    if (!door_native_mem) return false;
    ST64(door_native_mem, LD64(A_SAFESTRING_VT_SLOT) + 0x10);
    ST64(door_native_mem + 8, door_native_mem + 0x40);
    snprintf((char *)(uintptr_t)(door_native_mem + 0x40), 0x40, "%s", as);
    Cpu saved = *c;
    c->x[0] = door_native_mem;
    guest_call(c, DOOR_FN_OWNER);
    uint64_t owner = c->x[0];
    *c = saved;
    if (!in_guest(owner)) return false;
    c->x[0] = ai, c->x[1] = owner, c->x[2] = door_native_mem;
    guest_call(c, DOOR_FN_OPEN32);
    *c = saved;
    return true;
}
static bool door_native_open(Cpu *c, uint64_t actor, const char *as) {
    uint64_t ais[16];
    int n = door_ai_find(actor, ais, 16);
    const char *open = "Slide";
    if (strstr(as, "Double")) open = "In";
    else if (strstr(as, "Push")) open = strstr(as, "R") || strstr(as, "Right") ? "Push_R" : "Push_L";
    else if (strstr(as, "Pull")) open = strstr(as, "R") || strstr(as, "Right") ? "Pull_R" : "Pull_L";
    bool done = false;
    for (int i = 0; i < n; i++) if (door_native_call(c, ais[i], open)) done = true;
    if (done) LOG("[coop] doors: native DoorRoot Open(%s) called for %s\n", open, as);
    return done;
}
// (diagnostic, SAVAGEWIND_COOP_DOORAI_TEST=1) open the nearest door once and follow the game's AI/AS after it.
static void doors_open(Cpu *c, const float at[3], const char *as, uint64_t now);
static void doors_frame(Cpu *c, uint64_t avatar_actor);
static void door_ai_test_frame(Cpu *c) {
    static int on = -1, phase;
    static uint64_t door, t0;
    if (on < 0) on = getenv("SAVAGEWIND_COOP_DOORAI_TEST") && !strcmp(getenv("SAVAGEWIND_COOP_DOORAI_TEST"), "1");
    if (!on || !player_info_ptr() || spawn_hold()) return;
    uint64_t now = plat_now_ns();
    if (phase == 0) {
        static uint64_t next_ns;
        static bool said_none;
        if (now < next_ns) return;
        next_ns = now + 2000000000ull;
        float me[3];
        if (!player_pos(me)) return;
        struct DoorFind f = {{me[0], me[1], me[2]}, 200.0f * 200.0f, 0, ""};
        walk_actors(c, door_name, door_seen, &f);
        if (!f.a) {
            if (!said_none) said_none = true, LOG("[coop] doors: DOORAI TEST no door within 200 m\n");
            return;
        }
        LOG("[coop] doors: DOORAI TEST found %s %.1f m\n", f.name, sqrtf(f.best));
        bool ok = door_ai_open(c, f.a, true);
        LOG("[coop] doors: DOORAI TEST result=%s\n", ok ? "OPENED" : "FAILED");
        // (DOORSLIDE) exercise the real doors_open path from the door's own position and close it at +4 s via doors_frame.
        float dp[3] = {LDF32(f.a + ACTOR_MTX + 12), LDF32(f.a + ACTOR_MTX + 28), LDF32(f.a + ACTOR_MTX + 44)};
        LOG("[coop] doors: DOORSLIDE TEST doors_open at door\n");
        doors_open(c, dp, "DoorSlideOpenR", now);
        door = f.a, t0 = now, phase = 1;
        return;
    }
    static const uint64_t at_ns[] = {100000000ull, 300000000ull, 600000000ull, 1000000000ull, 2000000000ull, 4000000000ull};
    if (phase >= 1 && phase <= 6 && now - t0 >= at_ns[phase - 1]) {
        uint64_t ais[8];
        int n = door_ai_find(door, ais, 8);
        LOG("[coop] doors: DOORAI TEST +%llus AI=%d vt=%llx Open=%d Close=%d Wait=%d\n",
            (unsigned long long)(now - t0) / 1000000000ull, n, (unsigned long long)(n ? LD64(ais[0]) : 0),
            n ? door_ai_is_child(c, ais[0], "Open") : -1, n ? door_ai_is_child(c, ais[0], "Close") : -1,
            n ? door_ai_is_child(c, ais[0], "Wait") : -1);
        if (phase == 6) {
            doors_frame(c, 0);  // close timer + rigid body restore
            LOG("[coop] doors: DOORSLIDE TEST close via doors_frame\n");
        }
        phase++;
    }
}
// Every frame for each avatar (multi_run): open the door it opens; close the doors whose time is up.
static void doors_open(Cpu *c, const float at[3], const char *as, uint64_t now);
static void doors_frame(Cpu *c, uint64_t avatar_actor) {
    if (!doors_on() && !door_ai_on()) return;
    uint64_t now = plat_now_ns();
    if (doors_on())
        for (int i = 0; i < DOOR_MAX; i++) {
            if (!doors[i].actor || now < doors[i].close_ns) continue;
            struct DoorFind live = {{0, 0, 0}, 0, doors[i].actor, ""};  // (still a live door actor? walk_actors checks)
            walk_actors(c, door_name, door_alive, &live);
            if (doors[i].shifted && doors[i].rb && in_guest(doors[i].rb)) {
                wp_move_keyframed(c, doors[i].rb, doors[i].orig);  // restore the door's rigid body (collision) first
                doors[i].shifted = false;
            }
            if (live.best > 0 && LD32(doors[i].actor + PROC_ID) == doors[i].id) play_anim(c, doors[i].actor, doors[i].close_as, 0);
            LOG("[coop] doors: closed again (%s, body restored)\n", doors[i].close_as);
            doors[i].actor = 0, doors[i].rb = 0;
        }
    if (!avatar_actor || !in_guest(avatar_actor)) return;
    const char *as = as_layer_name(as_layer_rec(avatar_actor, 0, 0));
    for (int l = 1; l < 3 && strncmp(as, "Door", 4); l++) {  // (the tree may cross-fade into another layer)
        const char *n = as_layer_name(as_layer_rec(avatar_actor, 0, l));
        if (!strncmp(n, "Door", 4)) as = n;
    }
    static struct { uint64_t avatar; char as[32]; } seen[8];  // (per avatar: multi.inc runs this for each player)
    int si = 0;
    while (si < 7 && seen[si].avatar && seen[si].avatar != avatar_actor) si++;
    bool fresh = seen[si].avatar != avatar_actor || strncmp(as, seen[si].as, sizeof seen[si].as - 1);
    seen[si].avatar = avatar_actor;
    snprintf(seen[si].as, sizeof seen[si].as, "%s", as);
    if (!fresh || strncmp(as, "Door", 4)) return;
    float at[3] = {LDF32(avatar_actor + ACTOR_MTX + 12), LDF32(avatar_actor + ACTOR_MTX + 28), LDF32(avatar_actor + ACTOR_MTX + 44)};
    doors_open(c, at, as, now);
}
// Open the nearest door within DOOR_NEAR_M of `at` the way a Link playing `as` opens it (also `coop door <AS>`, dev).
static void doors_open(Cpu *c, const float at[3], const char *as, uint64_t now) {
    struct DoorFind f = {{at[0], at[1], at[2]}, DOOR_NEAR_M * DOOR_NEAR_M, 0, ""};
    walk_actors(c, door_name, door_seen, &f);
    if (!f.a) {
        LOG("[coop] doors: the other player plays %s, no door within %.0f m\n", as, DOOR_NEAR_M);
        return;
    }
    for (int i = 0; i < DOOR_MAX; i++)
        if (doors[i].actor == f.a) return;  // (open already)
    if (door_native_on() && door_native_open(c, f.a, as)) return;
    // (DOORAI) The game's own door AI: real animation + collision + automatic close. Only if it cannot be found does the
    // old look-only path below run (and only with SAVAGEWIND_COOP_DOORS=1, never by default).
    if (door_ai_on()) {
        if (door_ai_open(c, f.a, false)) {
            LOG("[coop] doors: door AI child switched (experimental) for %s (the other player plays %s, %.1f m)\n", f.name, as, sqrtf(f.best));
            return;
        }
        if (!doors_on()) {
            LOG("[coop] doors: no door AI found on %s (look-only sync is off; SAVAGEWIND_COOP_DOORS=1 enables it)\n", f.name);
            return;
        }
    }
    bool right = as[strlen(as) - 1] == 'R';
    // (DOORSLIDE) Only sliding doors are synced: the look AS slides the model, and the door's keyframed rigid body (its
    // collision) is moved sideways by the same amount and restored when the timer says close. Push/pull/gatefold doors
    // are NOT animation-only synced (that left their real collision closed); they stay local until handled the same way.
    if (!(strstr(as, "Slide") || strstr(f.name, "Sheiker"))) {
        LOG("[coop] doors: %s (%s) is not a sliding door: left local for now\n", f.name, as);
        return;
    }
    uint64_t rb = door_body_rb(f.a);
    if (!rb) {
        LOG("[coop] doors: %s has no rigid body found: left local (no look-only sync)\n", f.name);
        return;
    }
    const char *open = "Slide", *close = "Close_Slide";
    float base[12], moved[12];
    memcpy(base, (const void *)(uintptr_t)(f.a + ACTOR_MTX), sizeof base);
    float ax = base[0], ay = base[4], az = base[8];  // local X column (the sliding direction)
    float al = sqrtf(ax * ax + ay * ay + az * az);
    if (al < 1e-4f) ax = 1, ay = 0, az = 0, al = 1;
    float shift = (right ? 1.0f : -1.0f) * 1.5f;  // unit direction x 1.5 m: clears a ~1 m doorway
    float dx = ax / al * shift, dy = ay / al * shift, dz = az / al * shift;
    memcpy(moved, base, sizeof moved);
    moved[3] += dx, moved[7] += dy, moved[11] += dz;
    int k = 0;
    while (k < DOOR_MAX && doors[k].actor) k++;
    if (k == DOOR_MAX) k = 0;
    play_anim(c, f.a, open, 0);
    wp_move_keyframed(c, rb, moved);
    doors[k].actor = f.a, doors[k].rb = rb, doors[k].id = LD32(f.a + PROC_ID), doors[k].close_ns = now + DOOR_OPEN_NS;
    memcpy(doors[k].orig, base, sizeof base);
    doors[k].shifted = true;
    snprintf(doors[k].close_as, sizeof doors[k].close_as, "%s", close);
    LOG("[coop] doors: the other player plays %s: %s opens here (%s + body shift %.2f m, %.1f m away)\n", as, f.name, open, shift, sqrtf(f.best));
}
// (dev) `coop door <AS>`: on the game thread (doors_dev_frame from rt_coop_game_frame via the pending flag)
static struct { volatile int pending; char as[32]; } door_dev;
static void doors_dev_frame(Cpu *c) {
    door_ai_test_frame(c);
    if (!door_dev.pending) return;
    door_dev.pending = 0;
    float p[3];
    if (!player_pos(p)) return;
    doors_open(c, p, door_dev.as, plat_now_ns());
}
