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
static struct { uint64_t actor; unsigned id; uint64_t close_ns; char close_as[16]; } doors[DOOR_MAX];
// (2026-12-17, DOORSTATE) Off by default: this is animation-only (the door's AI and collision stay local), so the
// remote side can look open while its real door is still closed and the local player cannot pass or gets stuck inside.
// A real state sync needs the door AI/collision, not play_anim. SAVAGEWIND_COOP_DOORS=1 brings the old look back.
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
// Make the game's own door AI play its Open child (animation + collision + auto close). False if no door AI was found.
static bool door_ai_open(Cpu *c, uint64_t actor, bool verbose) {
    uint64_t ais[8];
    int n = door_ai_find(actor, ais, 8);
    bool ok = false;
    for (int i = 0; i < n; i++) {
        bool was = door_ai_is_child(c, ais[i], "Open");
        if (!was) door_ai_change(c, ais[i], "Open");
        bool now = door_ai_is_child(c, ais[i], "Open");
        if (verbose || now)
            LOG("[coop] doors: door AI %d/%d vt %llx Open %d -> %d\n", i, n, (unsigned long long)LD64(ais[i]), was, now);
        if (now) ok = true;
    }
    return ok;
}
// (diagnostic, SAVAGEWIND_COOP_DOORAI_TEST=1) open the nearest door once and follow the game's AI/AS after it.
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
            if (live.best > 0 && LD32(doors[i].actor + PROC_ID) == doors[i].id) play_anim(c, doors[i].actor, doors[i].close_as, 0);
            LOG("[coop] doors: closed again (%s)\n", doors[i].close_as);
            doors[i].actor = 0;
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
    const char *open, *close;
    bool right = as[strlen(as) - 1] == 'R';
    if (strstr(f.name, "Double") || strstr(as, "Double")) open = "In", close = "InClose";
    else if (strstr(as, "Slide") || strstr(f.name, "Sheiker")) open = "Slide", close = "Close_Slide";
    else if (strstr(as, "Pull")) open = right ? "Pull_R" : "Pull_L", close = right ? "Close_R" : "Close_L";
    else open = right ? "Push_R" : "Push_L", close = right ? "Close_R" : "Close_L";
    int k = 0;
    while (k < DOOR_MAX && doors[k].actor) k++;
    if (k == DOOR_MAX) k = 0;
    play_anim(c, f.a, open, 0);
    doors[k].actor = f.a, doors[k].id = LD32(f.a + PROC_ID), doors[k].close_ns = now + DOOR_OPEN_NS;
    snprintf(doors[k].close_as, sizeof doors[k].close_as, "%s", close);
    LOG("[coop] doors: the other player plays %s: %s opens here (%s, %.1f m)\n", as, f.name, open, sqrtf(f.best));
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
