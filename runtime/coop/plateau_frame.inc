static void plateau_frame(Cpu *c, uint64_t now) {
    if (!shared_prog_on() || !local_in_world() || reload_guard() || local_paused() || event_running() || spawn_hold()) {
        if (!shared_prog_on() || !local_in_world() || reload_guard()) {
            plateau.flags = 0;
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
        if (!plateau_proof(0, 1, flags)) return;
        uint32_t peers = coop_net_world_players(5.0);
        for (int i = 1; i < COOP_MAX_PLAYERS; i++)
            if (peers & (1u << i)) coop_net_send_event_to(i, COOP_EV_PLATEAU, &flags, 1);
        plateau.next = now + 12000000000ull;
        return;
    }
    if (!plateau.flags || !plateau_ready(shared_prog_on(), !coop_net_is_host(), !event_running(),
                       gdt_get_bool("FindDungeon_AllClear") == 1 || gdt_get_bool("FindDungeon_Finish") == 1,
                       plateau.host && plateau.host == coop_net_player_session(0) && (coop_net_world_players(5.0) & 1),
                       plateau.flags)) return;
    // The game may award the glider during the scene. Re-read before and
    // after adding, and never mark a failed inventory write as a success.
    int have = plateau_has_glider();
    if (have < 0) return;
    if (!have) {
        if (plateau.attempts >= 3) return;
        plateau.attempts++;
        give_shared_item(c, "PlayerStole2", 1);
        have = plateau_has_glider();
        LOG("[coop] plateau: host confirmed glider, pouch after attempt %d: %d\n", plateau.attempts, have);
        if (have <= 0) return;
        if (getdemo_mode() >= 0) getdemo_push("PlayerStole2");
    }
    for (int i = 0; i < 4; i++) {
        const char *flag = plateau_steps[i];
        if (!(plateau.flags & (1u << i)) || gdt_get_bool(flag) != 0) continue;
        if (!gdt_set_bool(c, flag, true)) return;
        session_flag_record(flag, 0, 0);
        applied[applied_next].crc = crc_of(flag), applied[applied_next].at_ns = now;
        applied_next = (applied_next + 1) % 64;
        LOG("[coop] plateau: restored %s from host progress\n", flag);
    }
    plateau.flags = 0;
    plateau.attempts = 0;
}
