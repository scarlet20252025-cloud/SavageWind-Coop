// Part of runtime/coop.c (included there, same translation unit): townspeople (placed Npc_* actors) in the same
// place for both players. (2026-11-20, audit S12, worker npc)
//
// Before this every game ran its own NPCs on its own schedule. Time is shared, so schedules mostly lined up, but a
// walking NPC, one reacting to a talk, or one walking off after a chat stood in different places for the two players.
// Now (visible state only) the NPCs near the players are run like the shared enemies:
//  - one owner per NPC: the player nearer to it (NPC_MARGIN m nearer to take it over, NPC_HOLD_NS between changes);
//    the host decides (COOP_ENEMY_GUEST_RUNS in its entry), as for enemies (enemies.inc enemy_owner);
//  - the owner's game runs the NPC (its own AI and schedule) and sends where it stands (its actor matrix: feet +
//    facing, COOP_ENEMY_MTXPOS) and the AS it plays in slot 0 (Walk / Wait / Talk / Sit ...);
//  - the other game's copy has its AI off (the skip-AI bit, enemies.inc enemy_ai), is moved there gently (30% a frame,
//    a snap only over 8 m) and plays the same AS; its animation keeps running through the thawed jobs (enemies.inc
//    thaw_call: npc_thawed / npc_reapply);
//  - a follower whose own player is close to the NPC (NPC_TALK_R: about to talk, trading) or whose game runs an event
//    (talk, cutscene: evcalm_held) never follows: its NPC runs its own AI, so talking, shops, quest choices and
//    cutscenes stay each player's own and are never frozen. Nothing of a conversation is sent.
// Wire: no change. Our NPCs ride in the enemy packet's entries (coop_net_set_enemies: hash = the NPC's map HashId,
// damage 0), after the real enemies and before wild animals, at most NPC_SEND_MAX of them; they are looked up by
// HashId only, so the enemy code never sees them (it keeps its own table of Enemy_* / Animal_* actors).
// Not synced: run-time NPCs (no HashId), story NPCs (the old man, Great Fairies, Koroks, Hestu, Sidon - a mount in
// horse.inc -, Kass, Yiga in disguise, NPCs under attack, the escort Goron, minigame hosts), dialogue, shops, quest
// flags, rupees, cooking results.
// Cap: the NPC_SYNC_MAX nearest NPCs within NPC_RADIUS m of our player.
// SAVAGEWIND_COOP_NPC=0: off (each game runs its own NPCs, as before). Dev: `coop npc` logs the table;
// SAVAGEWIND_COOP_NPCLOG=1 logs every tracked NPC's position once a second (tests).
#define NPC_SYNC_MAX 16
// (NPCSEND, 2026-12-19) Was 10 while the table holds 16: in Zora's Domain 16 NPCs are tracked at once and the 6
// farthest were never in any packet, so the other side only saw their LOADED flag go stale and handed them back and
// forth. The packet slots still cap what actually leaves (real enemies first); npc_frame orders the most important
// entries first below.
#define NPC_SEND_MAX NPC_SYNC_MAX
#define NPC_RADIUS 60.0f
// NPC_TALK_R / NPC_TALK_LEAVE_R / NPC_MARGIN / NPC_HOLD_NS, npc_owner_choice(), NPC_MAX_AGE, npc_host_runs(),
// npc_follow_step() and npc_keep_pick() live in sync_policy.h (testable; NPCMULTI: all world guests are candidates,
// not only the world partner).
#define NPC_SCAN_NS 2000000000ull
static bool npc_on(void) {
    static int on = -1;
    if (on < 0) on = look_on("SAVAGEWIND_COOP_NPC");
    return on;
}
static bool npclog_on(void) {
    static int on = -1;
    if (on < 0) on = getenv("SAVAGEWIND_COOP_NPCLOG") && !strcmp(getenv("SAVAGEWIND_COOP_NPCLOG"), "1");
    return on;
}
static bool npc_name(const char *n) {
    if (strncmp(n, "Npc_", 4) || road_rider(n)) return false;
    static const char *const skip[] = {
        "Npc_King",         // the old man (story, paraglider)
        "Npc_DressFairy",   // Great Fairies
        "Npc_HiddenKorok",  // Koroks (puzzles)
        "Npc_OldKorok",     // Hestu
        "Npc_ZoraB",        // Prince Sidon (a mount: horse.inc)
        "Npc_Assassin",     // Yiga in disguise (turn into enemies)
        "Npc_Attacked",     // travellers under attack (an enemy event)
        "Npc_Musician",     // Kass (shrine quests, songs)
        "Npc_FollowGoron",  // the escort Goron: follows the player who has the quest
        // (2026-11-20 evening play) the shrine monk plays its own end cutscene (Demo033, each player's own): a
        // follower copy (AI off) stayed sunk in the floor; the invisible combat-tutorial guide (Npc_TutorialDungeon)
        // restarted its steps each time its owner flipped. Each game runs its own.
        "Npc_DungeonPriest", "Npc_TutorialDungeon",
        "Npc_OasisGoddess", "Npc_Strange_Beacon", "Npc_Gerudo_FruitMelon", "Npc_Bottle_Mes",
        "Npc_MiniGame", "Npc_Minigame", "Npc_Bowling", "Npc_Challenge",  // minigame hosts (personal games)
    };
    for (size_t i = 0; i < sizeof skip / sizeof *skip; i++)
        if (!strncmp(n, skip[i], strlen(skip[i]))) return false;
    return true;
}

static struct Npc {
    uint32_t hash;
    uint64_t actor, unit;
    uint32_t unit_id;
    float dist;           // from our player at the last scan / frame
    bool guest_runs;      // host's decision: a guest's player is nearer, that guest runs it
    int8_t owner_pid;     // host's decision: which guest runs it (0 = none/the host; NPC entries carry it as OWNER)
    uint64_t owner_ns;    // host: when guest_runs/owner_pid last changed
    bool mine;            // our game runs its AI now
    bool lock;            // our player is close / in an event: never followed (own AI)
    bool following;       // AI off, moved to the owner's pose
    uint64_t body;        // follower: its physics body (0: moved by its matrices)
    float off[3];         // follower with a body: body position minus matrix position (when it began to follow)
    float shown[3], rot[4];  // follower: the pose we put it in (feet, quaternion)
    char playing[32];     // follower: the owner's AS we last told it to play
    char name[48];
} npcs[NPC_SYNC_MAX];
static int npc_count;
static uint64_t npc_scan_ns;
static uint32_t npc_area;
static volatile int npc_report;  // `coop npc`
// (job threads: enemies.inc thaw_call) the following copies and their poses, rebuilt each frame
static volatile uint64_t npc_pub_actor[NPC_SYNC_MAX], npc_pub_body[NPC_SYNC_MAX];
static float npc_pub_pos[NPC_SYNC_MAX][3], npc_pub_off[NPC_SYNC_MAX][3], npc_pub_rot[NPC_SYNC_MAX][4];

static bool npc_alive(const struct Npc *n) {
    if (!in_guest(n->actor) || !in_guest(n->unit)) return false;
    return LD32(n->unit + UNIT_ID) == n->unit_id && LD64(n->unit + UNIT_ACTOR) == n->actor &&
           LD8(n->actor + PROC_STATE) != 3;
}
static void npc_ai(struct Npc *n, bool on) {
    uint8_t f = LD8(n->actor + ENEMY_FLAGS);
    ST8(n->actor + ENEMY_FLAGS, on ? (uint8_t)(f & ~ENEMY_SKIP_AI) : (uint8_t)(f | ENEMY_SKIP_AI));
}
static void npc_release(struct Npc *n, const char *why) {
    if (n->following && npc_alive(n)) npc_ai(n, true);
    if (n->following) LOG("[coop] npc %s %u own AI again (%s)\n", n->name, n->hash, why);
    n->following = false;
    n->playing[0] = 0;
}
static void npc_release_all(const char *why) {
    for (int i = 0; i < npc_count; i++) npc_release(&npcs[i], why);
    for (int k = 0; k < NPC_SYNC_MAX; k++) npc_pub_actor[k] = 0;
}

// The pose of a following copy: body (when it has one) and both actor matrices. Also from the job threads, after
// every thawed job (they move the copy on their own: enemies.inc thaw_call).
static void npc_put(uint64_t a, uint64_t body, const float p[3], const float off[3], const float q[4]) {
    if (in_guest(body) && LD64(body) == RIGID_BODY_VT) {
        float bp[3] = {p[0] + off[0], p[1] + off[1], p[2] + off[2]};
        static const uint32_t pos_at[] = {0x1a0, 0x1b0, 0x1c0, 0x250};  // (enemies.inc enemy_reapply)
        for (int k = 0; k < 4; k++) memcpy((void *)(uintptr_t)(body + pos_at[k]), bp, 12);
        memcpy((void *)(uintptr_t)(body + 0x1d0), q, 16);
        memcpy((void *)(uintptr_t)(body + 0x1e0), q, 16);
    }
    enemy_put_mtx(a, p, q);
}
static bool road_thawed(uint64_t a);  // (coop/roadnpc.inc: following road travellers)
static void road_reapply(uint64_t a);
static bool npc_thawed(uint64_t a) {
    for (int i = 0; i < NPC_SYNC_MAX; i++)
        if (npc_pub_actor[i] == a) return true;
    return road_thawed(a);
}
static void npc_reapply(uint64_t a) {
    if (road_thawed(a)) { road_reapply(a); return; }
    for (int i = 0; i < NPC_SYNC_MAX; i++)
        if (npc_pub_actor[i] == a) {
            npc_put(a, npc_pub_body[i], npc_pub_pos[i], npc_pub_off[i], npc_pub_rot[i]);
            return;
        }
}

static bool npc_known_actor(uint64_t a) {
    for (int j = 0; j < npc_count; j++)
        if (npcs[j].actor == a) return true;
    return false;
}
// ---- scan (every NPC_SCAN_NS): the nearest placed NPCs within NPC_RADIUS
typedef struct { uint64_t actor; float dist; char name[48]; } NpcSeen;
static struct { NpcSeen s[64]; int n; } npc_seen;
// (2026-11-21, 11-20 play: "NPCs in different places", log: the same NPCs tracked again and again at 55-60 m) The
// distance is from the NEARER player (an NPC by the partner but over 60 m from us ran its own schedule here), and a
// known NPC stays tracked up to NPC_KEEP_R (no drop / re-track at the edge). (NPCMULTI) On the host every world guest
// is considered, not only the world partner: the extra guests' NPCs near them must be tracked and reported too.
// SAVAGEWIND_COOP_NPCBOTH=0: the old rule.
#define NPC_KEEP_R (NPC_RADIUS + 15.0f)
static float npc_world_pos[COOP_MAX_PLAYERS][3];
static bool npc_world_have[COOP_MAX_PLAYERS];
static bool npc_known_actor(uint64_t a);
static void npc_seen_one(Cpu *c, uint64_t a, const char *name, void *ctx) {
    (void)c, (void)ctx;
    float p[3], d = actor_dist(a, (const float *)(uintptr_t)(player_info_ptr() + 0x88), p);
    for (int w = 0; w < COOP_MAX_PLAYERS; w++) {
        if (!npc_world_have[w]) continue;
        float dp = dist3(p, npc_world_pos[w]);
        if (dp < d) d = dp;
    }
    if (d > (npc_known_actor(a) ? NPC_KEEP_R : NPC_RADIUS) || npc_seen.n >= 64) return;
    NpcSeen *s = &npc_seen.s[npc_seen.n++];
    s->actor = a, s->dist = d;
    snprintf(s->name, sizeof s->name, "%s", name);
}
static void npc_scan(Cpu *c) {
    npc_seen.n = 0;
    static int both_c = -1;
    static char npc_area_buf[96];
    memset(npc_world_have, 0, sizeof npc_world_have);
    uint32_t here = local_area(npc_area_buf, sizeof npc_area_buf);
    if (env_on("SAVAGEWIND_COOP_NPCBOTH", &both_c)) {
        uint32_t w = coop_net_world_players(2.0);
        for (int p = 0; p < COOP_MAX_PLAYERS; p++) {
            if (!(w & (1u << p)) || p == coop_net_my_id()) continue;
            CoopState rs;
            double age = 99;
            coop_net_view(p);
            bool ok = coop_net_get_remote(&rs, &age);
            coop_net_view(-1);
            if (!ok || age >= 2.0 || !(rs.flags & COOP_FLAG_IN_WORLD) || rs.area != here) continue;
            memcpy(npc_world_pos[p], rs.pos, sizeof npc_world_pos[p]);
            npc_world_have[p] = true;
        }
    }
    walk_actors(c, npc_name, npc_seen_one, NULL);
    // nearest first (insertion sort, a few dozen at most)
    for (int i = 1; i < npc_seen.n; i++) {
        NpcSeen t = npc_seen.s[i];
        int k = i;
        while (k > 0 && npc_seen.s[k - 1].dist > t.dist) npc_seen.s[k] = npc_seen.s[k - 1], k--;
        npc_seen.s[k] = t;
    }
    static struct Npc next[NPC_SYNC_MAX];
    int nn = 0;
    bool kept[NPC_SYNC_MAX] = {0};
    // (NPCKEEP, 2026-12-19) keep known entries against slightly nearer newcomers (sync_policy.h npc_keep_pick):
    // Zora's Domain had 30 NPCs within range of 3 players and 16 table slots; Npc_Zora028/029 were re-tracked
    // 42/34 times in one session, each time losing follow state and re-running their own AI.
    static uint64_t cactor[64];
    static float cdist[64];
    static bool cknown[64];
    static int cj[64];
    static uint32_t chash[64];
    static char cname[64][48];
    int cn = 0;
    for (int i = 0; i < npc_seen.n && i < 64; i++) {
        uint64_t a = npc_seen.s[i].actor;
        int j = 0;
        while (j < npc_count && npcs[j].actor != a) j++;
        bool alive = j < npc_count && npc_alive(&npcs[j]);
        uint32_t hash = alive ? npcs[j].hash : actor_hash(c, a);
        if (!alive && !hash) continue;  // (run-time NPC: each game its own)
        cactor[cn] = a, cdist[cn] = npc_seen.s[i].dist, cknown[cn] = alive, cj[cn] = alive ? j : -1, chash[cn] = hash;
        snprintf(cname[cn], sizeof cname[cn], "%s", npc_seen.s[i].name);
        cn++;
    }
    int pick[64];
    int pn = npc_keep_pick(cdist, cknown, cn, NPC_SYNC_MAX, pick);
    for (int pi = 0; pi < pn; pi++) {
        int i = pick[pi];  // original (nearest first) order
        if (cknown[i]) {  // (known: keep its state)
            next[nn] = npcs[cj[i]];
            next[nn++].dist = cdist[i];
            kept[cj[i]] = true;
            continue;
        }
        struct Npc *n = &next[nn++];
        memset(n, 0, sizeof *n);
        n->hash = chash[i], n->actor = cactor[i], n->unit = LD64(cactor[i] + PROC_UNIT), n->unit_id = LD32(cactor[i] + PROC_ID);
        n->dist = cdist[i], n->mine = true;
        snprintf(n->name, sizeof n->name, "%s", cname[i]);
        LOG("[coop] npc %s %u tracked (%.1f m)\n", n->name, n->hash, n->dist);
    }
    for (int j = 0; j < npc_count; j++)
        if (!kept[j]) npc_release(&npcs[j], "out of range");
    for (int k = 0; k < NPC_SYNC_MAX; k++) npc_pub_actor[k] = 0;  // (rebuilt by npc_frame below)
    memcpy(npcs, next, sizeof next[0] * (size_t)nn);
    npc_count = nn;
}

// ---- who runs it
static void npc_owner(struct Npc *n, uint32_t area, bool in_event, bool paused, uint64_t now) {
    const float *me = (const float *)(uintptr_t)(player_info_ptr() + 0x88);
    float p[3], dh = actor_dist(n->actor, me, p);
    n->dist = dh;
    // our player about to talk / trade with it, or in an event: our own AI, never followed
    bool lock = in_event || dh < (n->lock ? NPC_TALK_LEAVE_R : NPC_TALK_R);
    n->lock = lock;
    uint32_t f = 0;
    double age = 99;
    bool known = coop_net_remote_enemy_flags(n->hash, &f, &age);
    if (!coop_net_is_host()) {  // guest: ours unless the host says it runs it (NPCTTL: 3 s flag window)
        bool host_runs = npc_host_runs(known, age, f, NPC_MAX_AGE);
        n->mine = !host_runs || lock;
        return;
    }
    // (NPCMULTI) Any world guest in this area that reports this NPC loaded is a candidate; pick by distance and
    // ownership is sent per guest through the existing OWNER bits (build_enemies_for turns them into that guest's
    // GUEST_RUNS, or relays the owner's pose to the others).
    unsigned mask = 0;
    float d[COOP_MAX_PLAYERS] = {0};
    for (int g = 1; g < COOP_MAX_PLAYERS; g++) {
        float gp[3];
        uint64_t sample = 0;
        bool incumbent = n->guest_runs && g == n->owner_pid;
        if (!coop_net_enemy_candidate(incumbent, g, n->hash, area, gp, &sample)) continue;
        mask |= 1u << g;
        d[g] = dist3(gp, p);
    }
    int cur = n->guest_runs && n->owner_pid > 0 ? n->owner_pid : 0;
    int want = npc_owner_choice(mask, d, dh, cur, n->owner_ns, now, paused);
    if (want != cur || n->guest_runs != (want > 0)) {
        n->owner_ns = now;
        n->guest_runs = want > 0;
        n->owner_pid = (int8_t)want;
        if (want > 0) LOG("[coop] npc %s %u: guest %d runs it now\n", n->name, n->hash, want);
        else LOG("[coop] npc %s %u: host runs it now\n", n->name, n->hash);
    }
    n->mine = !n->guest_runs || lock;
}

// ---- follower: the owner's pose and AS
static void npc_follow(Cpu *c, struct Npc *n, float step) {
    float p[3], rot[4];
    double age = 99;
    char as[32] = "";
    uint32_t f = 0;
    uint64_t stamp = 0;
    int source = -1;
    // (NPCMULTI) The host must read the running guest's own link: the merged link_for() could pick another guest's
    // LOADED-only report of the same NPC (no MTXPOS), which released the follower. A guest reads the host's packet.
    int runner = coop_net_is_host() && n->guest_runs && n->owner_pid > 0 ? n->owner_pid : 0;
    bool fresh = coop_net_enemy_pose(n->hash, runner, p, rot, &age, as, sizeof as, &stamp, &source, &f) &&
                 age < NPC_MAX_AGE && (f & COOP_ENEMY_MTXPOS);
    if (!fresh) { npc_release(n, "no position from the other side"); return; }
    // Moving a traveller independently of its local mount detaches the rider.
    if (horse_rider_name(n->name)) {
        char local[64] = "";
        player_as_name(c, n->actor, local, sizeof local);
        if (strstr(as, "Horse") || strstr(as, "Ride") || strstr(local, "Horse") || strstr(local, "Ride")) {
            npc_release(n, "traveller follows local mount");
            return;
        }
    }
    float ql = rot[0] * rot[0] + rot[1] * rot[1] + rot[2] * rot[2] + rot[3] * rot[3];
    if (!(ql > 0.8f && ql < 1.2f)) { npc_release(n, "bad rotation"); return; }
    const float *am = (const float *)(uintptr_t)(n->actor + ACTOR_MTX);
    if (!n->following) {
        uint64_t body = enemy_body(n->actor);
        n->body = body;
        for (int k = 0; k < 3; k++) {
            n->shown[k] = am[3 + 4 * k];
            n->off[k] = body ? ((const float *)(uintptr_t)(body + 0x1a0))[k] - am[3 + 4 * k] : 0.0f;
        }
        npc_ai(n, false);
        n->following = true;
        n->playing[0] = 0;
        float dx = p[0] - n->shown[0], dz = p[2] - n->shown[2];
        LOG("[coop] npc %s %u follows the other side (AI off; %.1f m apart; %s)\n", n->name, n->hash,
            sqrtf(dx * dx + dz * dz), body ? "body + matrix" : "matrix only");
    }
    if (!(LD8(n->actor + ENEMY_FLAGS) & ENEMY_SKIP_AI)) npc_ai(n, false);  // (something cleared it)
    if (n->body && !(in_guest(n->body) && LD64(n->body) == RIGID_BODY_VT)) n->body = 0;
    float d2 = 0;
    for (int k = 0; k < 3; k++) d2 += (p[k] - n->shown[k]) * (p[k] - n->shown[k]);
    // (NPCPUT, 2026-12-19) Always write the pose while following. The old `same` skip (remote within 2 cm of the
    // already-smoothed shown and near-equal facing -> no npc_put) compared the remote pose with shown, not with
    // where the actor really is: a slow NPC's shown converges inside 2 cm of p, the write stops, and if its
    // per-frame jobs do not all pass npc_reapply the actor stays put while its forced Walk/Run AS keeps playing
    // (the "NPC walks in place" report). npc_reapply already writes shown after every thawed job; the same write
    // once per frame costs nothing and removes that failure class.
    for (int k = 0; k < 3; k++) n->shown[k] = d2 > 64.0f ? p[k] : n->shown[k] + (p[k] - n->shown[k]) * step;
    memcpy(n->rot, rot, sizeof n->rot);
    npc_put(n->actor, n->body, n->shown, n->off, n->rot);
    if (as[0]) {
        char cur[64];
        player_as_name(c, n->actor, cur, sizeof cur);
        if (strcmp(cur, as)) {
            play_anim(c, n->actor, as, 0);
            if (strcmp(n->playing, as)) {
                snprintf(n->playing, sizeof n->playing, "%s", as);
                LOG("[coop] npc %s %u plays the other side's %s (was %s)\n", n->name, n->hash, as, cur);
            }
        }
    }
}

// Each frame (from enemies_frame, before its packet is built): scan, owners, followers; writes up to max entries
// for the packet into out (nearest first) and returns how many.
static int npc_frame(Cpu *c, uint64_t now, CoopEnemyDamage *out, int max) {
    static bool was_on;
    char area[96];
    uint32_t here = local_area(area, sizeof area);
    bool placed = last_local.placed_since_ns && now - last_local.placed_since_ns > 3000000000ull;
    bool on = npc_on() && local_in_world() && placed;
    if (!on || here != npc_area) {
        if (was_on || npc_count) {
            npc_release_all(!on ? "off / loading" : "area changed");
            npc_count = 0;
        }
        npc_area = here;
        was_on = false;
        if (!on) return 0;
    }
    was_on = true;
    // (NPCSTEP, 2026-12-19) frame time for the follower smoothing; same clamp as enemies_frame's enemy_frame_dt.
    static uint64_t last_frame_ns;
    float dt = 1.0f / 60.0f;
    if (last_frame_ns && now > last_frame_ns) {
        float d = (float)((now - last_frame_ns) / 1e9);
        if (d >= 0.002f && d <= 0.1f) dt = d;
    }
    last_frame_ns = now;
    float step = npc_follow_step(dt);
    if (now >= npc_scan_ns) {
        npc_scan_ns = now + NPC_SCAN_NS;
        npc_scan(c);
    }
    // (NPCMULTI: npc_owner checks every world guest as a candidate through coop_net_enemy_candidate.)
    // (NPCEVENT, GitHub #22, 2026-12-14: the road to Zora's Domain, both players stuck for good in GotoZoraVillage /
    // Ready_Npc_Zora025_Call.) An NPC's own event (it calls Link over, then turns, talks, points: actions on the NPC with
    // IsWaitFinish) needs the NPC's AI running until the event ends. "Our Link held" alone dropped out whenever his AS
    // left Demo*/Talk* for a moment while the event still ran (the guest's log: Jump, WeaponEquipOn), and the NPC went
    // back to following with its AI off: the event waited on it forever. Now any event running in our game keeps
    // every NPC on its own AI. SAVAGEWIND_COOP_NPCEVENT=0: Link held only, as before.
    static int npcevent_c = -1;
    bool in_event = evcalm_held() || (env_on("SAVAGEWIND_COOP_NPCEVENT", &npcevent_c) && framepace_in_event());
    // (2026-12-04: NPCs froze for the other player while one player had the game paused nearby.) A paused game's NPCs stand frozen, and its owner kept sending that frozen pose, so the
    // other player's copy stood still too. Now a paused player hands its NPCs over: the host gives them to the guest at
    // once (npc_owner), a paused guest sends no NPC entries, so the host runs them again within NPC_MAX_AGE / 3 s.
    // SAVAGEWIND_COOP_NPCPAUSE=0: as before.
    static int pause_c = -1;
    bool paused = env_on("SAVAGEWIND_COOP_NPCPAUSE", &pause_c) && local_paused();
    static bool was_paused;
    if (paused != was_paused) LOG("[coop] npc: %s (%d tracked)\n", paused ? "paused: the other player runs our NPCs" :
                                  "unpaused", npc_count);
    was_paused = paused;
    int pub = 0;
    for (int i = 0; i < npc_count; i++) {
        struct Npc *n = &npcs[i];
        if (!npc_alive(n)) {
            if (n->actor) LOG("[coop] npc %s %u gone\n", n->name, n->hash);
            n->actor = 0, n->following = false;
            continue;
        }
        npc_owner(n, here, in_event, paused, now);
        if (n->mine) {
            if (n->following) npc_release(n, n->lock ? "our player is close / in an event" : "this side runs it now");
        } else {
            npc_follow(c, n, step);
        }
        if (n->following && pub < NPC_SYNC_MAX) {
            npc_pub_actor[pub] = 0;  // (invalid while rewritten)
            npc_pub_body[pub] = n->body;
            memcpy(npc_pub_pos[pub], n->shown, 12), memcpy(npc_pub_off[pub], n->off, 12);
            memcpy(npc_pub_rot[pub], n->rot, 16);
            npc_pub_actor[pub++] = n->actor;
        }
    }
    for (int k = pub; k < NPC_SYNC_MAX; k++) npc_pub_actor[k] = 0;
    // packet entries: the nearest loaded NPCs (npcs[] is nearest first from the last scan)
    int m = 0;
    if (paused && !coop_net_is_host()) max = 0;  // (a paused guest: the host runs them, see above)
    // (NPCSEND, 2026-12-19) when the 16-entry enemy packet cuts the tail off, emit the entries that matter first:
    // (0) the NPCs we run now (their POS/AS must reach the followers), (1, host) the NPCs a guest runs (the
    // GUEST_RUNS + owner routing tells that guest to run them), (2) the rest by distance (LOADED flags only, used
    // for the candidate votes and to keep the host's view of who has the NPC loaded).
    for (int pass = 0; pass < 3 && m < max; pass++) {
        for (int i = 0; i < npc_count && m < max; i++) {
            struct Npc *n = &npcs[i];
            if (!n->actor) continue;
            bool runs_here = n->mine && !n->following;
            bool host_runs_guest = coop_net_is_host() && n->guest_runs;
            int cls = runs_here ? 0 : host_runs_guest ? 1 : 2;
            if (cls != pass) continue;
            CoopEnemyDamage *o = &out[m++];
            *o = (CoopEnemyDamage){.hash = n->hash, .flags = COOP_ENEMY_LOADED};
            if (host_runs_guest) {
                o->flags |= COOP_ENEMY_GUEST_RUNS;
                if (n->owner_pid > 0) o->flags |= (uint32_t)(n->owner_pid & 7) << COOP_ENEMY_OWNER_SHIFT;
            }
            if (runs_here) {
                const float *mt = (const float *)(uintptr_t)(n->actor + ACTOR_MTX);
                o->flags |= COOP_ENEMY_POS | COOP_ENEMY_MTXPOS;
                o->pos[0] = mt[3], o->pos[1] = mt[7], o->pos[2] = mt[11];
                mtx_quat(mt, o->rot);
                player_as_name(c, n->actor, o->as, sizeof o->as);
            }
        }
    }
    if (npclog_on() || npc_report) {
        static uint64_t log_ns;
        if (npc_report || now - log_ns > 1000000000ull) {
            log_ns = now;
            for (int i = 0; i < npc_count; i++) {
                struct Npc *n = &npcs[i];
                if (!n->actor) continue;
                const float *mt = (const float *)(uintptr_t)(n->actor + ACTOR_MTX);
                char cur[64];
                player_as_name(c, n->actor, cur, sizeof cur);
                // (NPCDIAG, 2026-12-19) with SAVAGEWIND_COOP_NPCLOG=1 or `coop npc`: the local actor position vs the
                // smoothed pose we write, whether the skip-AI bit is really set, and the owner's remote pose/age.
                float rp[3] = {0, 0, 0}, rr[4] = {0, 0, 0, 1};
                char ras[32] = "";
                double rage = -1;
                int rsrc = -1;
                uint64_t rstamp = 0;
                uint32_t rflags = 0;
                int runner = coop_net_is_host() && n->guest_runs && n->owner_pid > 0 ? n->owner_pid : 0;
                coop_net_enemy_pose(n->hash, runner, rp, rr, &rage, ras, sizeof ras, &rstamp, &rsrc, &rflags);
                LOG("[coop] npcpos %u %s at %.2f %.2f %.2f as %s %s%s dist %.1f shown %.2f %.2f %.2f ai %s body %d "
                    "remote %.2f %.2f %.2f %s age %.2f flags %x\n",
                    n->hash, n->name, mt[3], mt[7], mt[11], cur[0] ? cur : "-",
                    n->following ? "follows" : n->mine ? "runs" : "waits", n->lock ? " (close)" : "", n->dist,
                    n->shown[0], n->shown[1], n->shown[2],
                    (LD8(n->actor + ENEMY_FLAGS) & ENEMY_SKIP_AI) ? "off" : "on", n->body ? 1 : 0,
                    rp[0], rp[1], rp[2], ras[0] ? ras : "-", rage, rflags);
            }
            if (npc_report) LOG("[coop] npc: %d tracked, %s\n", npc_count, coop_net_is_host() ? "host" : "guest");
            npc_report = 0;
        }
    }
    return m;
}
