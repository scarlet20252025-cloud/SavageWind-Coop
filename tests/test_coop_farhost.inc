// (GitHub #145) `multi-farhost`: two guests fight the same enemies while the host is far away, with `busy` entries of its
// own (its enemies, animals, townspeople). Every enemy must be run by exactly one guest, the other must get its position.
static int farhost_case(const char *what, int busy, bool host_hurt, int foes) {
    uint64_t now = plat_now_ns();
    memset(wl, 0, sizeof wl); memset(relay_own, 0, sizeof relay_own); memset(local_enemies, 0, sizeof local_enemies);
    local_enemy_count = 0;
    for (int i = 0; i < busy; i++)
        local_enemies[local_enemy_count++] = (CoopEnemyDamage){.hash = 5000u + i, .flags = COOP_ENEMY_LOADED | COOP_ENEMY_POS};
    if (host_hurt)  // (the host hit them once, then left: damage only, not loaded)
        for (int i = 0; i < foes; i++) local_enemies[local_enemy_count++] = (CoopEnemyDamage){.hash = 100u + i, .damage = 3};
    for (int g = 1; g < 3; g++) {
        conn[g].used = true, conn[g].session = 10u + g, conn[g].last_ns = now;
        views[g].at_ns = now, views[g].st.flags = COOP_FLAG_IN_WORLD, views[g].st.pos[0] = g == 1 ? 1.0f : 12.0f;  // (fork relay_owner requires a ready view)
        for (int i = 0; i < foes; i++) {
            wl[g].en[i] = (CoopEnemyDamage){.hash = 100u + i, .flags = COOP_ENEMY_LOADED | COOP_ENEMY_POS, .pos = {0, 0, (float)i}};
            wl[g].heard[i] = wl[g].pos_at[i] = now;
        }
        wl[g].n = foes;
    }
    partner_pid = 1;
    CoopEnemyPacket q[3];
    for (int g = 1; g < 3; g++) memset(&q[g], 0, sizeof q[g]), q[g].seq = 2, build_enemies_for(g, &q[g], now);
    int good = 0, missing = 0, two = 0;
    for (int i = 0; i < foes; i++) {
        int runs = 0, follows = 0, absent = 0;
        for (int g = 1; g < 3; g++) {
            const CoopEnemyDamage *e = NULL;
            for (int k = 0; k < q[g].count; k++) if (q[g].e[k].hash == 100u + i) e = &q[g].e[k];
            if (!e) absent++, runs++;                                  // (the guest then runs it itself)
            else if (!(e->flags & COOP_ENEMY_LOADED) || (e->flags & COOP_ENEMY_GUEST_RUNS)) runs++;
            else if (e->flags & COOP_ENEMY_POS) follows++;
        }
        good += runs == 1 && follows == 1, two += runs == 2, missing += absent > 0;
    }
    printf("%s: %s: %d of %d enemies run by one guest and followed by the other (%d run twice, %d missing)\n",
           good == foes ? "PASS" : "FAIL", what, good, foes, two, missing);
    return good != foes;
}
// (AUDIT-695) host's local loaded entries that g already has must all arrive: missing entries make g run them too.
static int farhost_local_known(void) {
    uint64_t now = plat_now_ns();
    memset(wl, 0, sizeof wl); memset(relay_own, 0, sizeof relay_own); memset(local_enemies, 0, sizeof local_enemies);
    local_enemy_count = 0;
    for (int i = 0; i < 20; i++)
        local_enemies[local_enemy_count++] = (CoopEnemyDamage){.hash = 200u + i, .flags = COOP_ENEMY_LOADED | COOP_ENEMY_POS};
    for (int g = 1; g <= 2; g++) {
        conn[g].used = true, conn[g].session = 10u + g, conn[g].last_ns = now;
        views[g].at_ns = now, views[g].st.flags = COOP_FLAG_IN_WORLD, views[g].st.pos[0] = g * 10.0f;
        for (int i = 0; i < 16; i++) {
            wl[g].en[i] = (CoopEnemyDamage){.hash = 200u + i, .flags = COOP_ENEMY_LOADED | COOP_ENEMY_POS};
            wl[g].heard[i] = wl[g].pos_at[i] = now;
        }
        wl[g].n = 16;
    }
    partner_pid = 1;
    CoopEnemyPacket q = {0}; q.seq = 2; build_enemies_for(1, &q, now);
    int found = 0, bad = 0;
    for (int i = 0; i < 16; i++) {
        const CoopEnemyDamage *e = NULL;
        for (int k = 0; k < q.count; k++) if (q.e[k].hash == 200u + i) e = &q.e[k];
        if (!e) continue;
        found++;
        if (!(e->flags & COOP_ENEMY_LOADED) || (e->flags & COOP_ENEMY_GUEST_RUNS)) bad++;
    }
    printf("%s: host-loaded entries all reach the guest (%d/16, bad %d)\n", found == 16 && !bad ? "PASS" : "FAIL", found, bad);
    return !(found == 16 && !bad);
}
// (AUDIT-695) another guest's run-time spawn must be named before host-local entries g has not loaded.
static int farhost_spawn_prio(void) {
    uint64_t now = plat_now_ns();
    memset(wl, 0, sizeof wl); memset(relay_own, 0, sizeof relay_own); memset(local_enemies, 0, sizeof local_enemies);
    local_enemy_count = 0;
    for (int i = 0; i < 20; i++)
        local_enemies[local_enemy_count++] = (CoopEnemyDamage){.hash = 700u + i, .flags = COOP_ENEMY_LOADED | COOP_ENEMY_POS};
    for (int g = 1; g <= 2; g++) {
        conn[g].used = true, conn[g].session = 10u + g, conn[g].last_ns = now;
        views[g].at_ns = now, views[g].st.flags = COOP_FLAG_IN_WORLD, views[g].st.pos[0] = g * 10.0f;
    }
    wl[2].en[0] = (CoopEnemyDamage){.hash = 900, .flags = COOP_ENEMY_LOADED | COOP_ENEMY_SPAWNED | COOP_ENEMY_POS, .pos = {1, 2, 3}};
    wl[2].heard[0] = wl[2].pos_at[0] = now; wl[2].n = 1;
    partner_pid = 1;
    CoopEnemyPacket q = {0}; q.seq = 2; build_enemies_for(1, &q, now);
    const CoopEnemyDamage *e = NULL;
    for (int k = 0; k < q.count; k++) if (q.e[k].hash == 900) e = &q.e[k];
    int ok = e && (e->flags & (COOP_ENEMY_SPAWNED | COOP_ENEMY_LOADED)) == (COOP_ENEMY_SPAWNED | COOP_ENEMY_LOADED);
    printf("%s: guest run-time spawn reaches other guest before host fresh entries\n", ok ? "PASS" : "FAIL");
    return !ok;
}
// (AUDIT-695) both guests not ready (dead/cutscene/stale view): still one owner from the loaded guests, not none.
static int farhost_noready(void) {
    uint64_t now = plat_now_ns();
    memset(wl, 0, sizeof wl); memset(relay_own, 0, sizeof relay_own); memset(local_enemies, 0, sizeof local_enemies);
    local_enemy_count = 0;
    for (int g = 1; g <= 2; g++) {
        conn[g].used = true, conn[g].session = 10u + g, conn[g].last_ns = now;
        views[g].at_ns = now;  // no COOP_FLAG_IN_WORLD / anim; both not ready
        for (int i = 0; i < 3; i++) {
            wl[g].en[i] = (CoopEnemyDamage){.hash = 100u + i, .flags = COOP_ENEMY_LOADED | COOP_ENEMY_POS, .pos = {0, 0, (float)i}};
            wl[g].heard[i] = wl[g].pos_at[i] = now;
        }
        wl[g].n = 3;
    }
    partner_pid = 1;
    CoopEnemyPacket q[3]; int good = 0;
    for (int g = 1; g <= 2; g++) memset(&q[g], 0, sizeof q[g]), q[g].seq = 2, build_enemies_for(g, &q[g], now);
    for (int i = 0; i < 3; i++) {
        int runs = 0, follows = 0;
        for (int g = 1; g <= 2; g++) {
            const CoopEnemyDamage *e = NULL;
            for (int k = 0; k < q[g].count; k++) if (q[g].e[k].hash == 100u + i) e = &q[g].e[k];
            if (!e) runs++;
            else if (!(e->flags & COOP_ENEMY_LOADED) || (e->flags & COOP_ENEMY_GUEST_RUNS)) runs++;
            else if (e->flags & COOP_ENEMY_POS) follows++;
        }
        if (runs == 1 && follows == 1) good++;
    }
    printf("%s: not-ready guests still get one owner (%d/3)\n", good == 3 ? "PASS" : "FAIL", good);
    return good != 3;
}
static int farhost_main(void) {
    host_mode = true, my_id = 0;
    int f = farhost_case("host alone", 0, false, 3);
    f += farhost_case("host near 10 townspeople", 10, false, 3);
    f += farhost_case("host near 14", 14, false, 3);
    f += farhost_case("host near 16", 16, false, 3);
    f += farhost_case("host near 40", 40, false, 3);
    f += farhost_case("host hit them earlier and left", 0, true, 3);
    f += farhost_case("host hit them earlier, now near 40", 40, true, 3);
    f += farhost_case("a big camp, host near 40", 40, false, 12);
    f += farhost_case("a big camp, host near 40 (13 foes)", 40, false, 13);
    f += farhost_case("a big camp, host near 40 (16 foes)", 40, false, 16);
    f += farhost_case("host hit them earlier, now near 40 (13 foes)", 40, true, 13);
    f += farhost_local_known();
    f += farhost_spawn_prio();
    f += farhost_noready();
    puts(f ? "FAILED" : "PASS all far-host tests");
    return f != 0;
}
