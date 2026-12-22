// Synthetic clock and real reliable queues, without starting the network thread.
#include <math.h>
#include "coop/avatar_motion.inc"
static uint32_t crc_of(const char *s) { return (uint32_t)strlen(s); }
static bool local_in_world(void) { return true; }
#include "coop/recon_journal.inc"
#include "coop/pending_routes.inc"
#define Cpu void
#define COOP_SYNC_TEST 1
#include "coop/recon_transfer.inc"
#undef COOP_SYNC_TEST
#undef Cpu

static void test_motion(int fps) {
    AvatarMotion m = {0};
    float drawn[3] = {0}, old = 0;
    double err = 0, baseline = 0;
    bool jump;
    for (int f = 0; f <= 3 * fps; f++) {
        int packet = f * 20 / fps;
        uint64_t now = 1000000000ull + f * 1000000000ull / fps;
        uint64_t sample = 1000000000ull + packet * 50000000ull;
        float target[3] = {packet * 0.3f, 0, 0};
        old += (target[0] - old) * (12.0f / fps);
        float k = avatar_target(&m, now, sample, (now - sample) / 1e9, drawn, target, true, true, &jump);
        assert(!jump && k > 0 && k <= 1);
        drawn[0] += (target[0] - drawn[0]) * k;
        if (f > fps) {
            err += fabs(6.0 * f / fps - drawn[0]);
            baseline += fabs(6.0 * f / fps - old);
        }
    }
    printf("%d FPS mean absolute error (m): %.4f -> %.4f\n", fps, baseline / (2 * fps), err / (2 * fps));
    assert(err < baseline * 0.25);
    AvatarMotion copy = m;
    float stale[3] = {18, 0, 0};
    avatar_target(&copy, 4200000000ull, 4000000000ull, 0.2, drawn, stale, true, true, &jump);
    assert(stale[0] == 18);
    float reversed[3] = {17.7f, 0, 0};
    copy = m;
    avatar_target(&copy, 4050000000ull, 4050000000ull, 0, drawn, reversed, true, true, &jump);
    assert(reversed[0] == 17.7f);
    float burst[3] = {18.1f, 0, 0};
    copy = m;
    avatar_target(&copy, 4005000000ull, 4005000000ull, 0, drawn, burst, true, true, &jump);
    assert(burst[0] == 18.1f);
    float stopped[3] = {18, 0, 0};
    avatar_target(&m, 4050000000ull, 4050000000ull, 0, drawn, stopped, true, true, &jump);
    assert(stopped[0] == 18 && !jump);
    float teleport[3] = {100, 0, 0};
    assert(avatar_target(&m, 4100000000ull, 4100000000ull, 0, drawn, teleport, true, true, &jump) == 1 && jump);
}

static int sync_main(void) {
    for (int fps = 30; fps <= 120; fps += 30) test_motion(fps);
    world_ev_origin = 1;
    world_pend_cur = 0;
    world_ev_origin = 2;
    assert(world_pend_cur == -1);
    world_pend_cur = 1;
    pending_remove(0, 1);
    assert(world_pend_cur == 0 && pending_by_origin[1] == -1);
    pending_remove(0, 0);
    assert(world_pend_cur == -1);

    running = host_mode = have_peer = true;
    my_id = 0;
    local_session = 10;
    partner_pid = 1;
    peer_session = 11;
    conn[1].used = conn[2].used = true;
    conn[1].session = 11;
    conn[2].session = 12;
    conn[1].last_ns = conn[2].last_ns = plat_now_ns();  // (v0.7.1 link_world uses conn_recent)
    CoopEventPacket p = {.count = 2};
    p.e[0] = (CoopEvent){.id = 1, .type = COOP_EV_WORLD_REPLAY, .len = sizeof(EvWorld)};
    p.e[1] = (CoopEvent){.id = 2, .type = COOP_EV_WORLD_REQ};
    take_events(1, &p);
    assert(wl[1].in_last == 2 && in_count == 1 && wl[2].out_count == 0);
    recon_n = 2;
    recon_entries[0].n_items = 8;
    recon_req_ev(1);
    recon_req_ev(2);
    wl[1].out_count = EVENT_QUEUE / 4 - 1;
    recon_frame(NULL, 1);
    assert(wl[1].out_count == EVENT_QUEUE / 4 - 1 && recon_tx[1].cursor == 0);
    assert(wl[2].out_count == 9 && wl[2].out[0].type == COOP_EV_WORLD_REPLAY);
    for (int i = 1; i <= 8; i++) assert(wl[2].out[i].type == COOP_EV_ITEM);
    wl[1].out_count = 0;
    conn[2].session++;
    recon_frame(NULL, 50000001);
    assert(wl[1].out_count == 9 && wl[2].out_count == 9 && !recon_tx[2].session);
    recon_frame(NULL, 100000001);
    assert(wl[1].out_count == 10 && !recon_tx[1].session);
    host_mode = false;
    my_id = 1;
    guest_partner = guest_world_all = true;
    views[0].at_ns = plat_now_ns();
    recon_frame(NULL, 200000001);
    assert(wl[0].out_count == 1 && wl[0].out[0].type == COOP_EV_WORLD_REQ);
    views[2].at_ns = plat_now_ns();
    recon_frame(NULL, 250000001);
    assert(wl[0].out_count == 1);
    local_session++;
    recon_frame(NULL, 300000001);
    assert(wl[0].out_count == 2);
    puts("PASS sync");
    return 0;
}
