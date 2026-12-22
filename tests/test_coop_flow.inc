// No network thread: exercise the real link queues and arbitration with controlled ACKs and clocks.
#include "coop/object_motion.inc"

static void grant_ack(int L, int n) {
    assert(n > 0 && n <= wl[L].out_count);
    CoopEventPacket ack = {.ack = wl[L].out[n - 1].id};
    take_events(L, &ack);
    take_events(L, &ack);  // duplicate ACK cannot advance the ring twice
}
#include "coop/strike.inc"
static void flow_combat(void) {
    assert(COOP_VERSION >= 127);
    StrikeTrack t = {0}, second = {0};
    CoopStrike begin = {.hash=42,.area=7,.serial=99,.phase=STRIKE_BEGIN,.target=2,.action="Attack_Swing"};
    assert(strike_apply(&t,&begin,1,100) && strike_live(&t,101));
    assert(!strike_apply(&t,&begin,1,102));
    assert(strike_contact(&t,105) && strike_contact(&second,105));
    CoopStrike end = begin;
    end.phase = STRIKE_END;
    assert(!strike_apply(&t,&end,2,110));
    assert(strike_apply(&t,&end,1,120) && !strike_live(&t,121));
    assert(!strike_apply(&t,&begin,1,130));
    begin.serial=7;
    assert(strike_apply(&t,&begin,2,140));
    assert(!strike_apply(&t,&end,1,150) && !strike_contact(&t,151));
    assert(strike_contact(&t,600000151));
    assert(!strike_contact(&t,900000151));
    CoopStrike death = begin;
    death.phase=STRIKE_DEAD;
    assert(strike_apply(&t,&death,2,600000160) && !strike_apply(&t,&death,2,600000170));
    CoopFlight f = {.strike=begin,.projectile=123,.victim=2,.fx={.kind=COOP_AREAFX_FOE_SHOT,.damage=4}};
    FlightInbox in = {.pending=f,.at=10};
    assert(flight_take(&in,&f.fx,2,7,20));
    in.at=22; assert(!flight_take(&in,&f.fx,2,7,23));
    in.pending.projectile++;
    in.at=24; assert(!flight_take(&in,&f.fx,1,7,25));
    in.at=26; assert(!flight_take(&in,&f.fx,2,8,27));
    in.at=28; assert(flight_take(&in,&f.fx,2,7,29));
    assert(flight_take(&in,&f.fx,2,7,30)); // unannotated 127
    assert(coop_net_send_flight(2,&f) && !wl[1].out_count && wl[2].out_count==2);
    assert(wl[2].out[0].type==COOP_EV_FLIGHT && wl[2].out[1].type==COOP_EV_AREAFX);
    while (wl[2].out_count < EVENT_QUEUE-1) assert(link_push(2,7,"a",1,0));
    assert(coop_net_send_flight(2,&f) && wl[2].out[EVENT_QUEUE-1].type==COOP_EV_AREAFX);
    assert(!coop_net_send_flight(2,&f));
    link_reset(2);
    puts("PASS attack ownership, simultaneous attackers, death, flight dedup, legacy hit and full queue");
}

static void flow_wallet(void) {
    EvWorld w = {.flag="Test_Wallet"};
    EvItem items[COOP_GRANT_MAX] = {0};
    for (int i=0; i<8; ++i) {
        items[i].count=1;
        snprintf(items[i].name,sizeof items[i].name,"Pouch%d",i);
    }
    assert(coop_grant_wallet(items,8,-1)==8);
    assert(coop_grant_wallet(items,8,999)==9 && items[8].count==999);
    int n=coop_grant_wallet(items,8,100000);
    assert(n==COOP_GRANT_MAX);
    recon_note_local(&w,items,n);
    recon_note_local(&w,items,n);
    int index=recon_find(w.flag,crc_of(w.flag));
    assert(index>=0 && recon_entries[index].n_items==n);
    assert(coop_net_send_grant(&w,items,n,NULL));
    for (int g=1;g<=2;g++) {
        assert(wl[g].out_count==n+1 && wl[g].out[0].type==COOP_EV_WORLD);
        int total=0;
        for(int k=9;k<=n;k++) {
            EvItem part;
            memcpy(&part,wl[g].out[k].data,sizeof part);
            assert(part.count<=999 && !strcmp(part.name,"CurrentRupee"));
            total+=part.count;
        }
        assert(total==99999);
        link_reset(g);
    }
    assert(coop_net_queue_replay(1,11,&w,items,n));
    link_reset(1);
    recon_n=0;
    puts("PASS wallet: two guests, duplicate record, replay and 99999 rupees in 101 chunks");
}
static void flow_grants(void) {
    EvWorld w = {.flag = "MainField_Test"};
    EvItem items[8] = {0};
    for (int k = 0; k < 8; k++) {
        items[k].count = k + 1;
        snprintf(items[k].name, sizeof items[k].name, "Item_%d", k);
    }
    for (int i = 0; i < EVENT_QUEUE - 1; i++) assert(link_push(1, 7, "a", 1, 0));
    for (int i = 0; i < 56; i++) {
        w.hashid = i + 1;
        assert(coop_net_send_grant(&w, items, 8, NULL));
        assert(wl[2].out_count == 9 && !wl[2].queued);
        grant_ack(2, 8);
        grant_ack(2, 1);
    }
    assert(wl[1].out_count == EVENT_QUEUE - 1 && wl[1].queued == 504);
    assert(!coop_net_queue_replay(1, 11, &w, NULL, 0));
    grant_ack(1, EVENT_QUEUE - 1);
    for (int i = 0; i < 56; i++) {
        EvWorld check;
        memcpy(&check, wl[1].out[0].data, sizeof check);
        assert(wl[1].out[0].type == COOP_EV_WORLD && check.hashid == (uint32_t)i + 1);
        for (int k = 0; k < 8; k++) {
            CoopEvent *e = &wl[1].out[1+k];
            assert(e->type == COOP_EV_ITEM && e->id == wl[1].out[0].id + k + 1);
            assert(!memcmp(e->data, &items[k], sizeof(EvItem)));
        }
        grant_ack(1, 8);
        grant_ack(1, 1);
    }
    assert(!wl[1].out_count && !wl[1].queued);
    // Wrap the ring, fill the last slot and apply backpressure upstream.
    for (int i = 0; i < GRANT_WINDOW; i++) assert(link_push(1, 7, "a", 1, 0));
    for (int i = 0; i < GRANT_BACKLOG; i++) assert(relay_enqueue(1, COOP_EV_WORLD, &w, sizeof w, 2));
    uint64_t missed[COOP_MAX_PLAYERS];
    recon_note_local(&w, items, 8);
    assert(!coop_net_send_grant(&w, items, 8, missed));
    assert(missed[1] == 11 && !missed[2] && wl[2].out_count == 9);
    recon_repair(&w, missed);
    recon_frame(NULL, 10);
    assert(recon_tx[1].session == 11 && !recon_tx[2].session);
    assert(wl[1].queued == GRANT_BACKLOG && wl[1].out_count == GRANT_WINDOW);
    CoopEventPacket p = {.count = 1};
    p.e[0] = (CoopEvent){.id = 1, .type = COOP_EV_ITEM, .len = sizeof(EvItem)};
    memcpy(p.e[0].data, items, sizeof(EvItem));
    take_events(2, &p);
    assert(!wl[2].in_last && !in_count && wl[1].queued == GRANT_BACKLOG);
    grant_ack(1, 8);
    take_events(2, &p);
    take_events(2, &p);
    // (v0.7.1 upstream relay goes straight through link_push: the 8 ACKed grant events free 8 queued slots and the
    // relayed item lands in the out queue, not the grant backlog.)
    assert(wl[2].in_last == 1 && in_count == 1 && wl[1].queued == GRANT_BACKLOG - 8 && wl[1].out_count == GRANT_WINDOW + 1);
    while (wl[1].out_count) grant_ack(1, wl[1].out_count);
    recon_frame(NULL, 50000010ull);
    assert(wl[1].out_count == 9 && wl[1].out[0].type == COOP_EV_WORLD_REPLAY && !recon_tx[1].session);
    assert(wl[2].out_count == 9 && wl[2].out[0].type == COOP_EV_WORLD);
    for (int i = 0; i < 8; i++) assert(relay_enqueue(1, COOP_EV_WORLD, &w, sizeof w, 2));
    link_reset(1);
    assert(!wl[1].queued && !wl[1].out_count && wl[1].out_next_id == 1);
    world_reset();
    puts("PASS grants: 56 nine-event records, delayed/duplicate ACK, wrap, backpressure, session reset");
}

static void flow_owners(void) {
    uint64_t t = plat_now_ns();
    for (int g = 1; g <= 2; g++) {
        wl[g].n = 1;
        wl[g].en[0] = (CoopEnemyDamage){.hash = 321, .flags = COOP_ENEMY_LOADED};
        wl[g].heard[0] = views[g].at_ns = t;
        views[g].st.flags = COOP_FLAG_IN_WORLD;
        views[g].st.pos[0] = g * 20;
    }
    wl[1].pos_at[0] = t;
    assert(relay_owner(321, t) == 1);
    double age;
    assert(!coop_net_enemy_runner(2, 321, t, &age, NULL, 0));
    assert(!coop_net_enemy_runner(1, 321, t + 1, &age, NULL, 0));
    assert(coop_net_enemy_runner(1, 321, t, &age, NULL, 0));
    // A host with 21 unrelated entries must still tell both guests who runs 321.
    local_enemy_count = 21;
    for (int i = 0; i < 21; i++) local_enemies[i].hash = 1000 + i;
    for (int g = 1; g <= 2; g++) {
        CoopEnemyPacket q = {0};
        build_enemies_for(g, &q, t);
        assert(q.e[0].hash == 321 && !!(q.e[0].flags & COOP_ENEMY_GUEST_RUNS) == (g == 1));
    }
    local_enemy_count = 0;
    for (int i = 1; i <= 40; i++) {
        t += 100000000ull;
        wl[1].pos_at[0] = wl[1].heard[0] = wl[2].heard[0] = views[1].at_ns = views[2].at_ns = t;
        assert(relay_owner(321, t) == 1);
    }
    views[2].st.pos[0] = 2;
    assert(relay_owner(321, t) == 1 && relay_owner(321, t + 200000000ull) == 1);
    t += 200000000ull;
    views[2].at_ns = t;
    assert(relay_owner(321, t) == 2);
    wl[2].en[0].flags = 0;
    assert(relay_owner(321, t) == 1);
    world_reset();
    puts("PASS owners: exact runner, saturated host, repeated samples, sustained advantage, unload");
}

static void flow_motion(int fps) {
    ObjectMotion m = {0};
    CoopObject o = {.pid = 1, .gen = 7, .rot = {0,0,0,1}};
    float to[3], q[4], spin[3], v[3] = {0};
    double before = 0, after = 0;
    int jitter[] = {-18, 16, 0, 12, -11, 4, 0};
    int last = 0;
    for (int f = 1; f <= fps * 5; f++) {
        int ms = 1000 * f / fps;
        int n = ms / 50;
        if (50*n + jitter[n % 7] > ms) n--;
        if (n % 7 == 6) n--;  // lose every seventh sample
        if (n > last) last = n;
        int arrival = 50*last + jitter[last % 7];
        float age = (ms - arrival) * 0.001f;
        o.pos[0] = 0.3f * last;
        v[0] = 6;
        object_follow(&m, &o, 1000000000ull + arrival*1000000ll, 1000000000ull + ms*1000000ull,
                      age, 0.09f, v, to, q, spin);
        float actual = (ms + 90) * 0.006f;
        before += fabsf(actual - o.pos[0] - 6 * fminf(age, 0.1f));
        after += fabsf(actual - to[0]);
    }
    printf("%d FPS, 180 ms RTT, jitter and loss, MAE %.4f -> %.4f m\n", fps, before/(5*fps), after/(5*fps));
    assert(after < before * 0.45);
    v[0] = 6;
    object_follow(&m, &o, m.sample, m.frame + 300000000ull, 0.35f, 0.09f, v, to, q, spin);
    assert(!v[0] && !spin[0] && fabsf(to[0] - o.pos[0]) <= 1.25f);
    o.pid = 2; o.pos[0] = -20;
    v[0] = 0;
    object_follow(&m, &o, m.frame + 1, m.frame + 2, 0, 0.09f, v, to, q, spin);
    assert(to[0] == -20 && !spin[0]);
}

static void flow_objects(void) {
    CoopObjPacket p = {.count = 1, .seq = 20};
    p.o[0] = (CoopObject){.hash = 99, .gen = 65535, .flags = COOP_OBJ_OWNED | 0xf0,
                          .pid = 3, .rot = {0,0,0,1}, .pos = {15,0,0}};
    take_remote_objects(1, &p);
    assert(ol[1].o[0].pid == 1 && ol[1].o[0].flags == COOP_OBJ_OWNED);
    uint64_t at = ol[1].at[0];
    CoopObject newer = ol[1].o[0];
    newer.gen = 0;
    assert(obj_claim_beats(&newer, &ol[1].o[0]));
    CoopObject relay[2];
    assert(build_objects_for(2, relay, 2, at + 125000000ull) == 1);
    assert((relay[0].flags >> 4) == 5);
    p.seq = 19;
    p.o[0].pos[0] = 9;
    take_remote_objects(1, &p);
    assert(ol[1].o[0].pos[0] == 15 && ol[1].at[0] == at);
    // A later guest must get a turn even if one guest alone fills the budget.
    conn[3].used = true;
    conn[3].session = 13;
    conn[3].last_ns = plat_now_ns();  // (v0.7.1 link_world uses conn_recent)
    p.o[0].hash = 101;
    take_remote_objects(3, &p);
    bool first = false, third = false;
    for (int i = 0; i < 7; i++) {
        CoopObject entry;
        assert(build_objects_for(2, &entry, 1, plat_now_ns()) == 1);
        first |= entry.pid == 1;
        third |= entry.pid == 3;
    }
    assert(first && third);
    host_mode = false;
    guest_partner = true;
    my_id = 2;
    pings[0] = 100;
    pings[1] = 80;
    p.o[0] = relay[0];
    take_remote_objects(0, &p);
    double age;
    float delay;
    uint64_t sample;
    CoopObject received;
    assert(coop_net_object_sample(99, &received, &age, &sample, &delay));
    assert(age >= 0.125 && fabsf(delay - 0.09f) < 0.0001f && received.flags == COOP_OBJ_OWNED);
    p.seq++;
    p.o[0].flags = COOP_OBJ_OWNED | 0xa0;
    take_remote_objects(0, &p);
    assert(ol[0].at[0] == sample);
    p.seq++;
    p.o[0].pid = 3;
    p.o[0].gen = 0;
    take_remote_objects(0, &p);
    assert(ol[0].o[0].pid == 3 && ol[0].o[0].gen == 0);
    puts("PASS objects: old packet, generation wrap, two-hop age, duplicate, handover and fair relay");
}

static void test_raft_drive(void) {
    const char *hull = "Obj_RaftWood_A_S_02";
    float q[4] = {0,0,0,1}, p[3] = {0}, me[3] = {1,0.6f,1}, target[3] = {1,0,0};
    float v[3] = {0}, w[3] = {0};
    assert(!raft_drive("Obj_RaftWoodSail_A_S_01",me,p,q,target,q,0,v,w));
    assert(!raft_drive("TBox_Field_Iron",me,p,q,target,q,0,v,w));
    assert(raft_drive(hull,me,p,q,target,q,0.25f,v,w) && v[0] == 0);
    assert(raft_drive(hull,me,p,q,target,q,0,v,w) && v[0] == 2);
    target[0] = 9;
    assert(raft_drive(hull,me,p,q,target,q,.3f,v,w));
    assert(!raft_drive(hull,me,p,q,target,q,0,v,w));
    me[1] = 5;
    assert(!raft_drive(hull,me,p,q,p,q,0,v,w));
    me[1] = 0.6f;
    for (int hz=30; hz<=120; hz*=2) {
        p[0] = 0;
        for (int n=0; n<2*hz; n++) {
            me[0] = p[0]+1;
            target[0] = 0.5f + 4.0f*n/hz;
            v[0] = 4;
            assert(raft_drive(hull,me,p,q,target,q,0.05f,v,w));
            p[0] += v[0]/hz;
        }
        assert(fabsf(p[0]-8.5f)<0.01f);
    }
    puts("PASS raft: velocity convergence 30/60/120 Hz, stale sample, separation, sail exclusion");
}
static int flow_main(void) {
    SocketLanding socket_state = {.at=1};
    float ball[3] = {0};
    for (int i=0; i<12; i++) {
        ball[1] = i%2 ? .21f : .4f;
        assert(socket_guard(&socket_state, ball, false));
    }
    ball[0] = 1;
    assert(!socket_guard(&socket_state, ball, false));
    ball[0] = 0;
    assert(!socket_guard(&socket_state, ball, false));
    socket_state.at = 2;
    assert(!socket_guard(&socket_state, ball, true));
    assert(lag_can_raise(true,false,false,true,50000000));
    assert(!lag_can_raise(true,false,true,true,50000000));
    assert(!lag_can_raise(true,false,false,true,900000000));
    assert(!lag_can_raise(false,false,false,true,50000000));
    puts("PASS shrine: 12 socket offsets, pickup, relocation, duplicate and stale timer");
    test_raft_drive();
    running = host_mode = have_peer = true;
    my_id = 0;
    local_session = 10;
    partner_pid = 1;
    peer_session = 11;
    conn[1].used = conn[2].used = true;
    conn[1].session = 11;
    conn[2].session = 12;
    conn[1].last_ns = conn[2].last_ns = plat_now_ns();  // (v0.7.1 link_world uses conn_recent)
    flow_combat();
    flow_wallet();
    flow_grants();
    flow_owners();
    flow_objects();
    for (int fps = 30; fps <= 120; fps += 30) flow_motion(fps);
    puts("PASS flow");
    return 0;
}
