// Synthetic contacts, interleaved grants and real host merge code.
#include "coop/contact.inc"
#include "coop/story_inbox.inc"

static void test_contacts(void) {
    float me[3] = {0}, a[3] = {-0.95f, 0, 0}, b[3] = {0.95f, 0, 0}, v[3];
    assert(contact_sweep(a, b, me, 0.93f, 1.9f, 12, 0.016));
    float uphill[3] = {0, 2.6f, 0}, downhill[3] = {1.5f, 1.7f, 0};
    assert(!contact_sweep(uphill, downhill, me, 0.93f, 1.9f, 12, 0.016));
    assert(!contact_sweep(downhill, uphill, me, 0.93f, 1.9f, 12, 0.016));
    downhill[0] = 0;
    assert(contact_sweep(uphill, downhill, me, 0.93f, 1.9f, 12, 0.016));
    me[1] = 4;
    assert(!contact_sweep(a, b, me, 0.93f, 1.9f, 12, 0.016));
    me[1] = 0;
    me[2] = 1.5f;
    assert(!contact_sweep(a, b, me, 0.93f, 1.9f, 12, 0.016));
    assert(contact_sweep(a, b, me, 2.2f, 2.5f, 25, 0.016));
    me[2] = 0;
    for (int fps = 30; fps <= 120; fps += 30) {
        double dt = 1.0 / fps;
        b[0] = a[0] + 6.0f / fps;
        assert(!contact_sweep(a, b, me, 0.93f, 1.9f, 12, dt));
        contact_velocity(true, a, b, dt, 0.05, 12, v);
        assert(fabsf(v[0] - 6) < 0.001f);
        contact_velocity(false, a, b, dt, 0, 12, v);
        assert(!v[0]);
        contact_velocity(true, a, b, dt, 0.175, 12, v);
        assert(fabsf(v[0] - 3) < 0.001f);
        contact_velocity(true, a, b, dt, 0.26, 12, v);
        assert(!v[0]);
    }
    assert(contact_sweep(a, b, me, 0.93f, 1.9f, 12, 0.25));
    contact_velocity(true, a, b, 0.25, 0, 12, v);
    assert(!v[0]);
    puts("PASS contacts: swept correction, height separation, horse, stale data, reactivation, 30/60/90/120 FPS");
}

static void test_reward_routes(void) {
    reward_reset();
    world_ev_origin = 1;
    reward_begin();
    strcpy(reward_route()->shrine, "Dungeon047");
    reward_route()->taken = reward_route()->map = reward_route()->chest = true;
    world_pend_cur = 7;
    world_ev_origin = 2;
    reward_begin();
    strcpy(reward_route()->shrine, "Dungeon009");
    reward_route()->held = 2;
    world_ev_origin = 3;
    reward_begin();
    reward_route()->held = 3;
    world_ev_origin = -1;
    reward_begin();
    reward_release(1);
    world_ev_origin = 1;
    assert(!strcmp(reward_route()->shrine,"Dungeon047"));
    assert(reward_route()->taken && reward_route()->map && reward_route()->chest && world_pend_cur == 7);
    world_ev_origin = 2;
    assert(!reward_route()->held && !reward_route()->map && !reward_route()->taken);
    world_ev_origin = 3;
    assert(reward_route()->held == 3);
    reward_reset();
    for (int i = -1; i < COOP_MAX_PLAYERS; i++) {
        world_ev_origin = i;
        assert(!reward_route()->held && !reward_route()->taken && !reward_route()->map &&
               !reward_route()->chest && world_pend_cur == -1);
    }
    world_ev_origin = -1;
    puts("PASS reward routes: chest, simultaneous held scenes, local replay, slot release, new session");
}

static void test_damage_sources(void) {
    running = host_mode = have_peer = true;
    my_id = 0;
    local_session = 70;
    partner_pid = 1;
    peer_session = 71;
    for (int i = 1; i <= 3; i++) {
        conn[i].session = 70 + i;
        conn[i].used = true;
        conn[i].last_ns = plat_now_ns();  // (v0.7.1 link_world uses conn_recent)
    }
    const uint32_t hash = 456;
    const uint32_t kind = COOP_ENEMY_HITKIND | (6u << COOP_ENEMY_HIT_KIND_SHIFT) | (2u << COOP_ENEMY_HIT_POW_SHIFT);
    CoopEnemyPacket p = {.count = 1, .seq = 1};
    p.e[0] = (CoopEnemyDamage){.hash = hash, .damage = 9, .flags = COOP_ENEMY_LOADED};
    take_remote_enemies(1, &p);

    p.e[0].flags |= kind;
    p.e[0].damage = 4;
    take_remote_enemies(2, &p);
    float player[3];
    uint64_t sample, tick = plat_now_ns();
    views[1].at_ns = views[2].at_ns = tick;
    views[1].st.flags = views[2].st.flags = COOP_FLAG_IN_WORLD;
    views[1].st.area = views[2].st.area = 7;
    assert(coop_net_enemy_candidate(false, 2, hash, 7, player, &sample));
    assert(!coop_net_enemy_candidate(false, 2, hash, 8, player, &sample));
    views[2].st.anim = COOP_ANIM_DIE;
    assert(!coop_net_enemy_candidate(false, 2, hash, 7, player, &sample));
    assert(relay_owner(hash, tick) == 1);
    views[1].st.anim = COOP_ANIM_SWIM_DIE;
    views[2].st.anim = 0;
    assert(relay_owner(hash, tick) == 2);
    views[1].st.anim = 0;
    wl[2].pos_at[0] = tick;
    strcpy(wl[2].en[0].as, "DieNormal");
    assert(!coop_net_enemy_candidate(false, 2, hash, 7, player, &sample));
    wl[2].pos_at[0] = 0;
    assert(coop_net_enemy_candidate(false, 2, hash, 7, player, &sample));
    uint64_t saved_heard = wl[2].heard[0];
    // (LYNELHOLD) view/heard freshness is now 3 s for both incumbent and non-incumbent (was 1 s / 750 ms), matching
    // ENEMY_FOLLOW_MAX_AGE; SAVAGEWIND_COOP_OWNERHOLD=0 restores the old thresholds.
    wl[2].heard[0] = tick - 1100000000ull;
    assert(coop_net_enemy_candidate(false, 2, hash, 7, player, &sample));
    assert(coop_net_enemy_candidate(true, 2, hash, 7, player, &sample));
    assert(sample == wl[2].heard[0]);
    wl[2].heard[0] = tick - 3100000000ull;
    assert(!coop_net_enemy_candidate(false, 2, hash, 7, player, &sample));
    assert(!coop_net_enemy_candidate(true, 2, hash, 7, player, &sample));
    wl[2].heard[0] = saved_heard;
    puts("PASS candidates: wrong area, dead player, dying copy, guest-only relay takeover");
    CoopDamageSample s = coop_net_damage_sample(hash);
    assert(s.total == 13 && s.pid == 2 && s.hit_flags == kind);
    p.seq++;
    p.e[0].flags = COOP_ENEMY_LOADED;
    take_remote_enemies(2, &p);
    assert(coop_net_damage_sample(hash).hit_ns == s.hit_ns && coop_net_damage_sample(hash).hit_flags == kind);
    p.seq--;
    p.e[0].damage = 1;
    take_remote_enemies(2, &p);
    assert(coop_net_remote_damage(hash) == 13);
    CoopEnemyDamage own = {.hash = hash, .flags = COOP_ENEMY_LOADED | (1u << COOP_ENEMY_OWNER_SHIFT)};
    coop_net_set_enemies(&own, 1);
    for (int g = 1; g <= 3; g++) {
        CoopEnemyPacket q = {0};
        build_enemies_for(g, &q, plat_now_ns());
        assert(q.count == 1 && q.e[0].damage == (g == 1 ? 4 : g == 2 ? 9 : 13));
        assert((q.e[0].flags & DAMAGE_HIT_MASK) == (g == 2 ? 0 : kind));
    }
    CoopEnemyDamage expired = {.hash = hash};
    merge_damage(&expired, 3, s.hit_ns + 700000000ull);
    assert(expired.damage == 13 && !(expired.flags & DAMAGE_HIT_MASK));
    damage_depart(1, plat_now_ns());
    link_reset(1);
    conn[1].used = false;
    assert(coop_net_remote_damage(hash) == 13);
    p.seq = 3;
    p.e[0].damage = 6;
    take_remote_enemies(2, &p);
    assert(coop_net_remote_damage(hash) == 15 && damage_sample(hash, 3).total == 15);
    conn[1].used = true;
    assert(damage_sample(hash, 1).total == 6);
    p.e[0].damage = 9;
    take_remote_enemies(1, &p);
    assert(coop_net_remote_damage(hash) == 15 && !wl[1].hit_ns[0]);
    damage_depart(1, plat_now_ns());
    link_reset(1);
    coop_net_damage_forget();
    assert(!coop_net_remote_damage(hash) && damage_sample(hash, 3).total == 15);
    p.seq++;
    p.e[0].damage = 11;
    take_remote_enemies(1, &p);
    assert(coop_net_remote_damage(hash) == 2);
    damage_depart(1, plat_now_ns());
    link_reset(1);
    conn[1].session = 91;
    p.e[0].damage = 3;
    take_remote_enemies(1, &p);
    assert(coop_net_remote_damage(hash) == 5 && damage_sample(hash, 3).total == 20);
    assert(coop_net_set_enemy_generation(1) && !coop_net_remote_damage(hash));
    puts("PASS combat: source vs runner, duplicates, reordering, exclusion, departure, resume, load, replacement, generation");
}
static void test_scene_delivery(void) {
    world_reset();
    EvStory a = {.flow = "SceneA", .entry = "Start", .area = 7};
    EvStory b = {.flow = "SceneB", .entry = "Start", .area = 7};
    CoopStoryReq req = {.flow = "SceneA"};
    req.m[3] = 12;
    story_matrix[1] = (StoryMatrix){req, 100};
    req.m[3] = 56;
    story_matrix[2] = (StoryMatrix){req, 200};
    assert(story_offer(1, &a, story_take_matrix(1), 300));
    assert(!story_take_matrix(1).at && story_in.matrix.q.m[3] == 12);
    story_in.retry_at = 900;
    story_in.spot = true;
    assert(story_offer(2, &a, story_take_matrix(2), 400));
    assert(story_in.origin == 1 && story_in.retry_at == 900 && story_in.spot && story_in.at == 300 && story_in.matrix.q.m[3] == 12);
    assert(story_offer(2, &b, (StoryMatrix){0}, 500));
    assert(story_offer(1, &b, (StoryMatrix){0}, 501) && story_count == 1);
    assert(!strcmp(story_in.e.flow, "SceneA"));
    story_in.pending = false;
    story_promote();
    assert(story_in.at == 500 && !story_count);
    assert(story_offer(2, &b, (StoryMatrix){0}, 600) && !story_in.spot && !story_in.matrix.at);
    assert(story_in.origin == 2 && !story_in.retry_at);
    assert(!story_offer(-1, &b, (StoryMatrix){0}, 700));
    wl[1].out_count = EVENT_QUEUE;
    wl[2].out_count = EVENT_QUEUE - 1;
    uint32_t mask = coop_net_send_story(&a, &req);
    assert(mask == ((1u << 2) | (1u << 3)));
    assert(wl[1].out_count == EVENT_QUEUE && wl[2].out_count == EVENT_QUEUE);
    assert(wl[2].out[EVENT_QUEUE-1].type == COOP_EV_STORY);
    assert(wl[3].out_count == 2 && wl[3].out[0].type == COOP_EV_STORYREQ && wl[3].out[1].type == COOP_EV_STORY);
    assert(wl[3].out[1].id == wl[3].out[0].id + 1);
    host_mode = false;
    guest_partner = true;
    wl[0].out_count = EVENT_QUEUE;
    assert(!coop_net_send_story(&a, NULL));
    wl[0].out_count = 0;
    assert(coop_net_send_story(&a, &req) == 255 && wl[0].out_count == 2);
    puts("PASS scenes: sender-bound matrix, simultaneous starts, conflict, full queue, recipient mask, guest relay");
}

#include "coop/crate_sync.inc"
static void test_crates(void) {
    const char *box = "Kibako_Contain_01";
    assert(obj_is_crate(box) && crate_source(box, true, true, true));
    assert(crate_source("DgnObj_KibakoDungeon", true, true, true));
    assert(!crate_source(box, false, true, true));
    assert(!crate_source(box, true, false, true));
    assert(!crate_source(box, true, true, false));
    assert(!crate_source("Obj_BreakBoxIron", true, true, true));
    assert(!crate_source("Barrel", true, true, true));
    assert(!crate_item("Obj_BreakBoxIron", false));
    const char *items[] = {"Item_Fruit_A", "Obj_ArrowBundle_A_01", "Obj_Rupee_R"};
    for (int i = 0; i < 3; i++) {
        CoopDrop d = {.id = COOP_DROP_ID | (i + 1)};
        strcpy(d.name, items[i]);
        assert(crate_item(d.name, i == 1) && coop_drop_ok(&d));
        assert(coop_net_send_event(COOP_EV_DROP, &d, sizeof d));
        for (int g = 1; g <= 3; g++) {
            assert(wl[g].out_count == i + 1);
            assert(!memcmp(wl[g].out[i].data, &d, sizeof d));
        }
    }
    world_reset();
    puts("PASS crates: wooden boxes, sender only, opt out, fruit, arrows and rupee packets to three guests");
}
static void test_kill_routes(void) {
    KillProbe q = {.hash = 987, .ticket = 3, .name = "Enemy_Bokoblin_Junior"};
    assert(kill_probe_valid(&q));
    CoopEventPacket p = {.count = 1};
    p.e[0] = (CoopEvent){.id = 1, .type = COOP_EV_KILL_QUERY, .len = sizeof q};
    memcpy(p.e[0].data, &q, sizeof q);
    take_events(2, &p);
    assert(in_count == 1 && !wl[1].out_count && !wl[3].out_count);
    p.e[0].id++;
    p.e[0].type = COOP_EV_KILL_CONFIRM;
    take_events(2, &p);
    assert(in_count == 1);
    assert(coop_net_send_event_to(2, COOP_EV_KILL_CONFIRM, &q, sizeof q));
    assert(!wl[1].out_count && wl[2].out_count == 1 && !wl[3].out_count);
    assert(kill_probe_route(false, 0, COOP_EV_KILL_CONFIRM, sizeof q));
    assert(!kill_probe_route(false, 2, COOP_EV_KILL_CONFIRM, sizeof q));
    assert(!kill_probe_route(true, 0, COOP_EV_KILL_QUERY, sizeof q - 1));
    assert(kill_probe_current(&q, &q, 100, 1, 1, 4, 4));
    assert(!kill_probe_current(&q, &q, 100, 1, 2, 4, 4));
    assert(!kill_probe_current(&q, &q, 100, 1, 1, 4, 5));
    assert(!kill_probe_current(&q, &q, 5000000000ull, 1, 1, 4, 4));
    strcpy(q.name, "Enemy_Stal");
    assert(!kill_probe_valid(&q));
    world_reset();
    puts("PASS kill probes: directed query and reply, rejected guest confirmation, stale session, actor reuse and expiry");
}

#include "coop/beam_watch.inc"
static void test_beam_motion(void) {
    CoopBeam ray = {.hash=888231907, .area=1, .what=COOP_BEAM_SHOT, .target=2, .pos={100,50,10}, .speed=200};
    float dir[3] = {0,0,-1};
    beam_freeze_ray(&ray, dir, 15);
    assert(coop_beam_ok(&ray) && ray.target == -1 && ray.aim[0]==100 && ray.aim[2]==-5);
    assert(beam_recovery(1,500000001) && !beam_recovery(1,550000001));
    assert(!beam_recovery(0,1) && !beam_recovery(2,1));
    assert(!wildlife_follow_range(70,false,false) && wildlife_follow_range(70,true,false));
    assert(!wildlife_follow_range(50,false,true) && wildlife_follow_range(30,false,true));
    puts("PASS Guardian fixed ray, recovery lock and wildlife streaming hysteresis");
    assert(beam_keep_lock(0.52f, 0.27f, 1.35f));
    assert(!beam_keep_lock(0.71f, 0.27f, 1.35f));
    assert(!beam_keep_lock(1.36f, 1.30f, 1.35f));
    assert(beam_firing("BeamSmall") && !beam_firing("FoldWait"));
    for (int fps = 30; fps <= 120; fps += 30) {
        BeamMotion m = {0};
        float p[3] = {-6.50f, 3.17f, -8.02f};
        uint64_t t = 1, dt = 1000000000ull / fps;
        for (int i = 0; i < 2 * fps; i++) {
            p[0] += 0.01f;
            assert(!beam_stalled(&m, p, t += dt, false));
        }
        for (int i = 0; i < fps; i++) assert(!beam_stalled(&m, p, t += dt, true));
        for (int i = 0; i < fps / 2; i++) assert(!beam_stalled(&m, p, t += dt, false));
        assert(!beam_stalled(&m, p, t += 2000000000ull, false));
        bool expired = false;
        for (int i = 0; i < fps; i++) {
            p[2] += (i & 1) ? 0.001f : -0.001f;
            expired = beam_stalled(&m, p, t += dt, false);
            if (expired) { assert((i + 1) * dt >= 800000000ull); break; }
        }
        assert(expired);
    }
    puts("PASS beam replicas: flight, pause, stall gap, jitter, expiry, scout firing at 30/60/90/120 FPS");
}
#include "coop/skull_sync.inc"
static void test_skull_motion(void) {
    assert(!skull_follow_ready(0.1, true, 0.03, "Wait"));
    assert(!skull_follow_ready(0.3, true, 0.31, "Wait"));
    assert(!skull_follow_ready(0.3, true, 0.06, "Carried"));
    assert(!skull_follow_ready(2.1, false, 0.06, "Wait"));
    assert(skull_follow_ready(0.3, true, 0.06, "Wait"));
    assert(skull_rejoin(true, 7.9, "Search", true, 0.06, "CatchArm"));
    assert(skull_rejoin(true, 12.9, "Walk", true, 0.06, "PreUnite"));
    assert(!skull_rejoin(true, 5.7, "Unite", true, 0.06, "Unite"));
    assert(!skull_rejoin(true, 12.9, "Walk", true, 0.5, "PreUnite"));
    for (int fps = 30; fps <= 120; fps += 30) {
        float d = 6.05f, dt = 1.0f / fps;
        float k = 1 - powf(0.7f, 60 * dt);
        int n = 0;
        while (d >= 0.2f && n < fps) {
            float step = skull_step(d, k, dt);
            assert(step > 0 && step <= d && step <= 12 * dt);
            d -= step;
            n++;
        }
        assert(d < 0.2f);
        printf("Skull 6.05 m fixed target, %d FPS: %.3f seconds to <0.2 m\n", fps, n * dt);
    }
    KillProbe q = {.hash = 1, .ticket = 2, .name = "Enemy_Bokoblin_Bone_Junior"};
    assert(!kill_probe_valid(&q));
    puts("PASS skull: post-throw samples, assembly divergence, stale pose, frame-rate cap, save exclusion");
}
#include "coop/travel_guard.inc"
static void test_travel_guard(void) {
    // Two blocked shrine-waypoint trips and a post-load jump from the trace.
    assert(travel_blocked(true, 0, 860, true));
    assert(travel_blocked(true, 0, 970, true));
    assert(travel_blocked(true, -1, 733, false));
    assert(travel_blocked(true, 0, 45, false));
    assert(!travel_blocked(true, 0, 45, true));
    assert(!travel_blocked(true, 1, 970, false));
    assert(!travel_blocked(false, 0, 320, true));
    assert(travel_failed("Demo048_0") && travel_failed("Demo006_0"));
    assert(!travel_failed("Demo005_1") && !travel_failed(NULL));
    assert(travel_absent(false, 0, false));
    assert(travel_absent(true, COOP_ANIM_WARP, false));
    assert(!travel_absent(false, COOP_ANIM_DIE, false));
    assert(!travel_absent(false, COOP_ANIM_WARP, true));
    assert(!travel_absent(true, 0, false));
    assert(!revive_linked(COOP_REVIVE_OFF) && !revive_linked(COOP_REVIVE_WINDOW_SOLO));
    assert(revive_linked(COOP_REVIVE_SHARED) && revive_linked(COOP_REVIVE_WINDOW));
    puts("PASS travel: plateau, grounded short jump, fall return, interrupted warp, loading, four death modes");
}
#include "coop/combat_visual.inc"
#include "coop/social_visual.inc"
#include "coop/oct_motion.inc"
#include "coop/sync_policy.h"
#include "coop/net_budget.h"
#include "coop/pose_motion.h"
static int contact_main(void) {
    uint64_t pin=0;
    assert(!contact_pinned(&pin,100,true,true));
    assert(!contact_pinned(&pin,50000000,true,false));
    assert(!contact_pinned(&pin,100000000,true,true));
    assert(contact_pinned(&pin,240000000,true,true));
    assert(!contact_pinned(&pin,300000000,false,true) && !pin);
    CoopBeam shot = {.hash=1234,.area=7,.what=COOP_BEAM_AIM_END,.target=-1};
    local_enemy_count = 1;
    local_enemies[0] = (CoopEnemyDamage){.hash=1234,.flags=2u<<COOP_ENEMY_OWNER_SHIFT};
    assert(!beam_origin_ok(1,(uint8_t*)&shot,sizeof shot));
    assert(beam_origin_ok(2,(uint8_t*)&shot,sizeof shot));
    local_enemy_count = 0;
    PoseMotion trace = {0};
    float point[3] = {0};
    pose_step(&trace,point,100000000,1,0);
    point[0]=.5f;
    pose_step(&trace,point,150000000,1,.08);
    assert(point[0]>.9f && point[0]<=.951f);
    point[0]=1;
    pose_step(&trace,point,200000000,2,.06);
    assert(point[0]==1);
    point[0]=1.5f;
    pose_step(&trace,point,600000000,2,.06);
    assert(point[0]==1.5f);
    assert(local_reaction("Demo013_0") && !local_reaction("Demo013_01"));
    assert(wildlife_spawn_fresh(.1,.2) && !wildlife_spawn_fresh(.9,.1) && !wildlife_spawn_fresh(.1,1));
    PlateLease slots[1] = {0};
    plate_update(slots,1,7,1,100,10);
    plate_update(slots,1,7,2,101,10);
    plate_update(slots,1,7,1,102,0);
    plate_update(slots,1,7,-1,103,0);
    assert(plate_active(slots,110) && !plate_active(slots,111));
    plate_update(slots,1,8,1,112,10);
    assert(slots[0].hash == 8 && plate_active(slots,113));
    bool done = false;
    for (int i=0; i<17; ++i) {
        done = plate_finished(true, i==0, done);
        assert(done && !plate_finished(false, true, false));
    }
    const char *bat = "Enemy_Keese";
    assert(!keese_replacement(bat, "Enemy_Keese_Swarm", true, 1, 200000000, .01));
    assert(!keese_replacement(bat, bat, false, 1, 200000000, .01));
    assert(!keese_replacement(bat, bat, true, 0, 200000000, .01));
    assert(!keese_replacement(bat, bat, true, 1, 100000000, .01));
    assert(!keese_replacement(bat, bat, true, 1, 200000000, .4));
    assert(keese_replacement(bat, bat, true, 1, 200000000, .01));
    puts("PASS Keese: controller, pending, dead, warmup, stale and following");
    assert(!chuchu_can_wake("DieNoCloth") && !chuchu_can_wake("Dead") && !chuchu_can_wake("DisappearEnd"));
    assert(!chuchu_can_wake("") && chuchu_can_wake("Move"));
    assert(oct_view(COOP_SHOTV_OCT_SNOW) && !oct_view(COOP_SHOTV_GIANT_ROCK));
    assert(oct_repeat(0, 0.016) && !oct_repeat(0, 0.05) && !oct_repeat(43, 0.016));
    assert(oct_contact_time(48)*48 <= 1.001f);
    float at[3] = {0.3f,0,0}, last[3] = {0}, vel[3] = {45,0,0};
    oct_step(at, last, vel, 0.02f);
    assert(at[0] > 0.3f && at[0] < 0.9f);
    at[0] = -10;
    oct_step(at, last, vel, 0.02f);
    assert(at[0] == -10);
    puts("PASS Oct rock timing, contact limit, flight continuity and Chuchu death guard");
    assert(!enemy_pose_ready(15, false, true, false));
    assert(!enemy_pose_ready(11, false, true, true));
    assert(enemy_pose_ready(0, false, true, false));
    assert(enemy_pose_ready(11, true, true, false));
    assert(enemy_pose_ready(11, false, false, true));
    assert(!enemy_anim_retry(99000001, 1, true, false));
    assert(enemy_anim_retry(100000001, 1, true, false));
    assert(!enemy_anim_retry(80000001, 1, false, true));
    assert(enemy_anim_retry(85000001, 1, false, true));
    assert(enemy_anim_retry(2, 1, false, false));
    puts("PASS combat: death ordering, live knockdowns, animation retries and interrupts");
    assert(pot_scene("Demo001_0") && !pot_scene("Demo001_01") && !pot_scene(NULL));
    assert(ingredient_candidate("Item_Mushroom_E") && ingredient_candidate("Animal_Insect_A"));
    assert(!ingredient_candidate("Weapon_Sword_001"));
    uint64_t release = 0;
    assert(!pot_defer(&release, 10, false, false));
    assert(pot_defer(&release, 100, true, true));
    assert(pot_defer(&release, 450000099, true, false));
    assert(!pot_defer(&release, 450000100, true, false));
    assert(!road_sync_name("Npc_Road_026") && !road_sync_name("Npc_Road_005"));
    assert(road_sync_name("Npc_Road_001") && road_sync_name("Animal_Donkey_A"));
    assert(!road_sync_name("GameRomHorse04"));
    float nd[COOP_MAX_PLAYERS] = {0};
    nd[1] = 20, nd[2] = 10;
    assert(npc_owner_choice(6, nd, 60, 0, 0, 20000000000ull, false) == 2);  // nearest loaded guest takes a far host's NPC
    assert(npc_owner_choice(6, nd, 25, 0, 0, 20000000000ull, false) == 0);  // inside NPC_MARGIN: host keeps it
    assert(npc_owner_choice(6, nd, 60, 0, 0, 100, false) == 0);             // host->guest change waits NPC_HOLD_NS
    assert(npc_owner_choice(6, nd, 60, 1, 0, 20000000000ull, false) == 1);  // current guest owner is sticky
    assert(npc_owner_choice(6, nd, 60, 1, 0, 100, false) == 1);             // sticky inside hold
    nd[1] = 30, nd[2] = 5;
    assert(npc_owner_choice(6, nd, 60, 1, 0, 10000000001ull, false) == 2);  // clearly nearer guest wins after hold
    assert(npc_owner_choice(6, nd, 60, 1, 0, 100, false) == 1);             // not before hold
    assert(npc_owner_choice(6, nd, 1, 0, 0, 100, true) == 2);               // paused host hands it over at once
    assert(npc_owner_choice(0, nd, 60, 1, 0, 100, false) == 0);             // no guest has it: host
    nd[1] = 2, nd[2] = 30;
    assert(npc_owner_choice(6, nd, 5, 0, 0, 100, false) == 1);              // guest about to talk
    assert(npc_owner_choice(6, nd, 2, 0, 0, 100, false) == 0);              // host about to talk, no less near
    assert(npc_owner_choice(4, nd, 60, 1, 0, 100, false) == 2);             // current owner lost it: another guest at once
    // (NPCTTL, NPCSTEP, NPCKEEP, 2026-12-19: see sync_policy.h)
    assert(npc_host_runs(true, 0.0, COOP_ENEMY_LOADED, NPC_MAX_AGE));
    assert(npc_host_runs(true, 2.99, COOP_ENEMY_LOADED, NPC_MAX_AGE));
    assert(!npc_host_runs(true, 3.0, COOP_ENEMY_LOADED, NPC_MAX_AGE));      // 1 s used to release here
    assert(!npc_host_runs(true, 1.0, COOP_ENEMY_LOADED, 1.0));              // the old 1 s window
    assert(!npc_host_runs(false, 0.1, COOP_ENEMY_LOADED, NPC_MAX_AGE));     // never heard
    assert(!npc_host_runs(true, 0.1, 0, NPC_MAX_AGE));                      // not loaded
    assert(!npc_host_runs(true, 0.1, COOP_ENEMY_LOADED | COOP_ENEMY_GUEST_RUNS, NPC_MAX_AGE));  // guest owns it
    {
        float a = npc_follow_step(1.0f / 60.0f), b = npc_follow_step(1.0f / 120.0f), c = npc_follow_step(1.0f / 30.0f);
        float r60 = 1.0f - a;
        assert(fabsf(a - 0.3f) < 1e-4f);                                   // 30% per frame at 60 fps as before
        assert(fabsf(r60 - (1.0f - b) * (1.0f - b)) < 1e-4f);              // 1/60 s: one 60 fps step == two 120 fps steps
        assert(fabsf(r60 * r60 - (1.0f - c)) < 1e-4f);                     // 1/30 s: two 60 fps steps == one 30 fps step
        assert(npc_follow_step(0.0f) > 0.0f && npc_follow_step(1.0f) <= 1.0f);
    }
    {
        float dist[4] = {10, 11, 12, 40};
        bool known[4] = {true, false, false, false};
        int out[4] = {0};
        assert(npc_keep_pick(dist, known, 4, 2, out) == 2 && out[0] == 0 && out[1] == 1);
        float dist2[3] = {9, 10, 12};                                      // a newcomer 1 m nearer does not evict a known entry
        bool known2[3] = {false, true, false};
        assert(npc_keep_pick(dist2, known2, 3, 2, out) == 2 && out[0] == 0 && out[1] == 1);
        float dist3[3] = {9, 12, 20};                                      // 6 m nearer: newcomer at 12 (score 12) not < known 9-5=4
        bool known3[3] = {false, true, false};
        assert(npc_keep_pick(dist3, known3, 3, 2, out) == 2 && out[0] == 0 && out[1] == 1);
        float dist4[4] = {8, 9, 10, 11};                                   // known at 10 (score 5) survives a new 8 (score 8)
        bool known4[4] = {false, false, true, false};
        assert(npc_keep_pick(dist4, known4, 4, 1, out) == 1 && out[0] == 2);
        float dist6[4] = {4, 9, 10, 11};                                   // ... but a new at 4 (score 4 < 5) replaces it
        assert(npc_keep_pick(dist6, known4, 4, 1, out) == 1 && out[0] == 0);
        float dist7[4] = {5, 6, 7, 8};                                     // all new: nearest first, table size 3
        bool known7[4] = {false, false, false, false};
        assert(npc_keep_pick(dist7, known7, 4, 3, out) == 3 && out[0] == 0 && out[1] == 1 && out[2] == 2);
    }
    puts("PASS npc: TTL window, frame-rate independent follow step, keep hysteresis");
    // (OBJARB, 2026-12-19: shared physics ownership helpers used by objects.inc)
    assert(obj_active_keep(false, false, 0, 0));           // not ours: claim it
    assert(!obj_active_keep(true, false, 0, 0));           // ours, no remote claim: nothing to bump
    assert(!obj_active_keep(true, true, 4, 5));            // remote claim is older: keep as is
    assert(obj_active_keep(true, true, 5, 5));             // equal generation: re-assert above it
    assert(obj_active_keep(true, true, 6, 5));             // newer remote claim: re-assert above it
    assert(obj_active_keep(true, true, 0, 65535));         // 16-bit wrap: 0 follows 65535 (+1)
    assert(!obj_active_keep(true, true, 65535, 0));        // ... and 65535 is older than 0 (-1)
    assert(obj_moving_claim_ok(false, true, false, 5, 10, 0));       // calm rules off: old behaviour
    assert(obj_moving_claim_ok(true, false, false, 5, 10, 0));       // body not moving: normal claim path
    assert(!obj_moving_claim_ok(true, true, false, 5, 10, 0));       // remote moving + far: no passive steal
    assert(obj_moving_claim_ok(true, true, true, 5, 10, 0));         // our own active interaction may claim a moving body
    // (MAGPROX-REVERT) a player right at the moving body and closer than the remote owner can still take it (Magnesis)
    assert(obj_moving_claim_ok(true, true, false, 1.2f, 4.0f, 0.0f));
    assert(!obj_moving_claim_ok(true, true, false, 2.2f, 4.0f, 0.0f));
    assert(obj_moving_claim_ok(true, true, false, 1.5f, 2.6f, 1.0f));
    assert(!obj_moving_claim_ok(true, true, false, 1.2f, 2.0f, 1.0f));
    puts("PASS object ownership: active re-assert and no passive claim of a moving remote body");
    // (NETSAVE, 2026-12-19: send pacing helpers used by coop_net.c send_local; see coop/net_budget.h)
    assert(net_enemy_due(0, 12.0f, -1, -2.0f, 1000, 0));                     // first packet always
    assert(!net_enemy_due(0, 12.0f, 0, 12.0f, 1000000, 1000));               // empty, same hour: skip (was 20 Hz)
    assert(net_enemy_due(0, 12.0f, 0, 12.0f, 1000 + NET_ENEMY_HEARTBEAT_NS, 1000));  // 1 s heartbeat
    assert(net_enemy_due(0, 13.0f, 0, 12.0f, 1000000, 1000));                // hour changed: send at once
    assert(net_enemy_due(3, 12.0f, 0, 12.0f, 1000000, 1000));                // live entries: every tick
    assert(net_enemy_due(0, 12.0f, 3, 12.0f, 1000000, 1000));                // just emptied: send at once
    assert(net_event_due(1, false, 0, 0));                                   // pending events
    assert(net_event_due(0, true, 500, 500));                                // ack window, due
    assert(!net_event_due(0, true, 499, 500));                               // ack window, too early (was every 50 ms)
    assert(!net_event_due(0, false, 500, 0));                                // no window: nothing to send
    assert(net_tree_due(true, 0, 0));                                        // changed: send now
    assert(!net_tree_due(false, 1000000, 1000));                             // unchanged: skip (ASFLUSH sends changes)
    assert(net_tree_due(false, 1000 + NET_TREE_HEARTBEAT_NS, 1000));         // 500 ms heartbeat
    puts("PASS net budget: enemy packet / event ack / AS tree send pacing");
    // (MENUDROP2, 2026-12-21: live weapon-wheel false drops vs real menu drops)
    assert(!drop_menu_shape_ok(0.7f, 0.0f, 0.61f, true));    // weapon wheel: held Weapon_Spear_050 off its bone
    assert(!drop_menu_shape_ok(0.0f, 0.0f, 0.7f, true));     // still at Link (the wheel's opening pose)
    assert(drop_menu_shape_ok(1.6f, 0.0f, 1.49f, true));     // logged real menu drops
    assert(drop_menu_shape_ok(1.6f, 0.0f, 1.57f, false));
    assert(drop_menu_shape_ok(3.5f, 0.0f, 3.40f, false));
    assert(drop_menu_shape_ok(1.9f, 0.0f, 2.05f, true));
    assert(drop_menu_shape_ok(1.2f, 0.0f, 1.0f, true));      // the accepted boundary
    assert(!drop_menu_shape_ok(1.19f, 0.0f, 1.5f, true));
    assert(!drop_menu_shape_ok(1.5f, 0.0f, 0.99f, true));
    assert(drop_menu_shape_ok(1.5f, 0.0f, 0.85f, false) && !drop_menu_shape_ok(1.5f, 0.0f, 0.79f, false));
    puts("PASS drops: weapon-wheel pose and real menu-drop shapes separated");
    // (WOODFIX, 2026-12-21: firewood bundle fires - distinct bundles, match rank, missing campfire fallback)
    assert(fire_event_dup(true, 100.0f, false));                            // same map hash: the same object
    assert(!fire_event_dup(false, 0.9f * 0.9f, true));                     // two bundles 0.9 m apart
    assert(fire_event_dup(false, 0.1f * 0.1f, true));                       // retransmission at the same spot/state
    assert(!fire_event_dup(false, 0.1f * 0.1f, false));                     // lit vs out at the same spot differ
    assert(fire_match_rank(true, true, false) < fire_match_rank(true, true, true));   // prefer the unlit bundle
    assert(fire_match_rank(true, true, true) == fire_match_rank(true, false, true));
    assert(fire_match_rank(false, true, true) == fire_match_rank(false, true, false));  // extinguish: no preference
    assert(!fire_spawn_missing(123u, true, 1000000000ull));                 // a map fire waits for its object
    assert(!fire_spawn_missing(0u, false, 1000000000ull));                  // an out event creates nothing
    assert(!fire_spawn_missing(0u, true, 499999999ull));
    assert(fire_spawn_missing(0u, true, 500000000ull));
    puts("PASS firewood: bundle event merge, match rank and missing campfire");
    // (HELD2, 2026-12-21: far same-area peers stay syncable; only missing/stale/other-area players are left out)
    assert(obj_peer_syncable(true, 2.9, true, true));
    assert(!obj_peer_syncable(true, 3.0, true, true));
    assert(!obj_peer_syncable(true, 0.5, true, false));
    assert(!obj_peer_syncable(true, 0.5, false, true));
    assert(!obj_peer_syncable(false, 0.5, true, true));
    puts("PASS objects: same-area peer list keeps far world players");
    // (WILDORIGIN, 2026-12-21: a guest's poll token only matches the roster offered to that guest and stays fresh 4 s)
    assert(wild_prev_ok(7, 7, 1000, 1000 + 3999999999ull));
    assert(!wild_prev_ok(7, 7, 1000, 1000 + 4000000000ull));
    assert(!wild_prev_ok(0, 0, 1000, 2000));            // a first poll has no previous roster
    assert(!wild_prev_ok(7, 8, 1000, 2000));            // another guest's token does not match
    assert(!wild_prev_ok(7, 7, 0, 2000));               // never offered
    assert(!wild_prev_ok(7, 7, 2000, 1000));            // sender clock/ordering guard
    puts("PASS wildlife: per-guest previous token and freshness");
    // (STORYOLDEST, 2026-12-21: fixed story queues evict the oldest pending entry, not always slot 0)
    {
        const uint64_t a1[4] = {50, 10, 40, 20};
        assert(slot_oldest(a1, 4) == 1);
        const uint64_t a2[4] = {1, 2, 3, 4};
        assert(slot_oldest(a2, 4) == 0);
        const uint64_t a3[4] = {9, 8, 7, 6};
        assert(slot_oldest(a3, 4) == 3);
    }
    puts("PASS story: full queue evicts the oldest pending entry");
    // (FARARROW-HEAD, 2026-12-21: no-actor far teammate on screen still gets the overhead arrow within LOOKS_TAG_FAR)
    assert(arrow_head_frustum(10.0f, 60.0f, 5.0f, 0.5f, 0.5f));
    assert(arrow_head_frustum(60.0f, 60.0f, 5.0f, -1.2f, 1.2f));
    assert(!arrow_head_frustum(60.1f, 60.0f, 5.0f, 0.0f, 0.0f));
    assert(!arrow_head_frustum(10.0f, 60.0f, 0.2f, 0.0f, 0.0f));   // behind the near plane
    assert(!arrow_head_frustum(10.0f, 60.0f, 5.0f, 1.21f, 0.0f));  // outside the frustum margin
    assert(!arrow_head_frustum(10.0f, 60.0f, 5.0f, 0.0f, -1.3f));
    puts("PASS arrows: overhead arrow frustum accepts far entries without an actor");
    assert(!horse_pre_mount_enabled(NULL) && !horse_pre_mount_enabled("0"));
    assert(!horse_pre_mount_enabled("") && horse_pre_mount_enabled("1"));
    puts("PASS rider: unmounted saddled horse ignored by default, explicit opt-in");
    assert(horse_tack_matches(0) && horse_tack_matches(.3f));
    assert(!horse_tack_matches(1.51f) && !horse_tack_matches(2.88f));
    float seat[12] = {0};
    assert(!horse_seat_mismatch(seat));
    seat[3] = 1.6f;
    assert(horse_seat_mismatch(seat));
    seat[3] = NAN;
    assert(horse_seat_mismatch(seat));
    puts("PASS horse: adjacent saddle, rider mismatch and invalid pose");
    struct RiderMark mark = {123, 500, 7};
    assert(rider_recent(&mark, 123, 7, 499));
    assert(!rider_recent(&mark, 123, 8, 499) && !rider_recent(&mark, 123, 7, 500));
    puts("PASS cooking and rider: scene, ingredient delay, identity and expiry");
    test_travel_guard();
    test_skull_motion();
    test_beam_motion();
    test_contacts();
    assert(orb_due(1,1,4,5) == 1 && orb_due(1,0,4,5) == 0);
    assert(orb_due(3,0,4,5) == 2 && orb_due(1,0,4,-1) == -1);
    test_reward_routes();
    test_damage_sources();
    test_crates();
    test_kill_routes();
    test_scene_delivery();
    return 0;
}
