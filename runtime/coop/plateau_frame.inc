static bool progress_mark(Cpu *c, const char *flag, uint64_t now) {
    int before = gdt_get_bool(flag);
    if (before != 0) return before == 1;
    if (!gdt_set_bool(c, flag, true) || gdt_get_bool(flag) != 1) return false;
    session_flag_record(flag, 0, 0);
    applied[applied_next].crc = crc_of(flag), applied[applied_next].at_ns = now;
    applied_next = (applied_next + 1) % 64;
    LOG("[coop] progress: verified %s after inventory check\n", flag);
    return true;
}

static uint8_t champion_snapshot(void) {
    uint8_t mask = 0;
    for (int i = 0; i < 4; ++i) {
        if (gdt_get_bool(champion_keys[i].clear) != 1) continue;
        char flag[64];
        snprintf(flag, sizeof flag, "IsGet_%s", champion_keys[i].item);
        if (gdt_get_bool(flag) == 1 && (key_present(champion_keys[i].item) == 1 ||
            key_present(champion_keys[i].upgraded) == 1)) mask |= 1u << i;
    }
    return mask;
}

static void champion_reconcile(Cpu *c, uint64_t now) {
    if (!plateau.champion_at || now - plateau.champion_at > 25000000000ull) return;
    for (int i = 0; i < 4; ++i) {
        unsigned bit = 1u << i;
        if (!(plateau.champions & bit) || now < plateau.retry[i] ||
            gdt_get_bool(champion_keys[i].clear) != 1) continue;
        const char *item = champion_keys[i].item;
        char flag[64];
        snprintf(flag, sizeof flag, "IsGet_%s", item);
        int have = key_present(item), plus = key_present(champion_keys[i].upgraded);
        if (have < 0 || plus < 0 || gdt_get_bool(flag) < 0) continue;
        if (!have && !plus) {
            char upgrade[64];
            snprintf(upgrade, sizeof upgrade, "IsGet_%s", champion_keys[i].upgraded);
            if (gdt_get_bool(upgrade) != 0) continue;
            plateau.retry[i] = now + 12000000000ull;
            give_shared_item(c, item, 1);
            if (key_present(item) != 1) return;
            LOG("[coop] progress: repaired missing %s\n", item);
        }
        if (progress_mark(c, flag, now)) plateau.champions &= ~bit;
        if (!have && !plus) return;
    }
}

static void plateau_frame(Cpu *c, uint64_t now) {
    // (SAVEGUARD-2, 2026-12-21) the glider/champion repairs write GDT and give items: wait while BOTW saves.
    if (!shared_prog_on() || !local_in_world() || reload_guard() || local_paused() || event_running() || spawn_hold() ||
        coop_save_busy()) {
        if (!shared_prog_on() || !local_in_world() || reload_guard()) {
            plateau.flags = plateau.champions = 0;
            plateau.attempts = 0;
            plateau.next = 0;
        }
        plateau.calm = 0;
        return;
    }
    if (!plateau.calm) plateau.calm = now;
    if (now - plateau.calm < 2000000000ull || now < plateau.next) return;
    plateau.next = now + 2000000000ull;
    if (coop_net_is_host()) {
        // Repeat after a reload even when the session journal is empty.
        uint8_t flags = 0;
        for (int i = 0; i < 4; i++) if (gdt_get_bool(plateau_steps[i]) == 1) flags |= 1u << i;
        bool glider = plateau_proof(0, 1, flags) && plateau_has_glider() == 1;
        uint8_t proof[2] = {0xc1, champion_snapshot()};
        uint32_t peers = coop_net_world_players(5.0);
        for (int i = 1; i < COOP_MAX_PLAYERS; i++)
            if (peers & (1u << i)) {
                if (glider) coop_net_send_event_to(i, COOP_EV_PLATEAU, &flags, 1);
                if (proof[1]) coop_net_send_event_to(i, COOP_EV_PLATEAU, proof, 2);
            }
        if (!glider && !proof[1]) return;
        plateau.next = now + 12000000000ull;
        return;
    }
    if (!plateau.host || plateau.host != coop_net_player_session(0) || !(coop_net_world_players(5.0) & 1)) return;
    champion_reconcile(c, now);
    if (!plateau.proof_at || now - plateau.proof_at > 25000000000ull) return;
    if (!plateau.flags || !plateau_ready(shared_prog_on(), !coop_net_is_host(), !event_running(),
                       gdt_get_bool("FindDungeon_AllClear") == 1 || gdt_get_bool("FindDungeon_Finish") == 1,
                       plateau.host && plateau.host == coop_net_player_session(0) && (coop_net_world_players(5.0) & 1),
                       plateau.flags)) return;
    // The game may award the glider during the scene. Re-read before and
    // after adding, and never mark a failed inventory write as a success.
    int have = plateau_has_glider();
    if (have < 0) return;
    if (!have) {
        if (plateau.attempts >= 3) {
            plateau.attempts = 0;
            plateau.flags = 0; // require a new host snapshot after repeated write failures
            return;
        }
        plateau.attempts++;
        give_shared_item(c, "PlayerStole2", 1);
        have = plateau_has_glider();
        LOG("[coop] plateau: host confirmed glider, pouch after attempt %d: %d\n", plateau.attempts, have);
        if (have <= 0) return;
        if (getdemo_mode() >= 0) getdemo_push("PlayerStole2");
    }
    for (int i = 0; i < 4; i++) {
        const char *flag = plateau_steps[i];
        if ((plateau.flags & (1u << i)) && !progress_mark(c, flag, now)) return;
    }
    plateau.flags = 0;
    plateau.attempts = 0;
}
