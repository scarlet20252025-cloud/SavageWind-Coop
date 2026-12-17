static FlightInbox flight_in[COOP_MAX_PLAYERS];

static CoopStrike strike_launch(const struct Enemy *e, uint64_t now) {
    int me = coop_net_my_id();
    if (strike_live(&e->strike,now) && e->strike.source == me) return e->strike.active;
    return (CoopStrike){.hash=e->hash,.area=enemy_area,.serial=now,.phase=STRIKE_BEGIN,
                        .target=e->tgt_partner ? e->tgt_pid : -1};
}

static void strike_end(struct Enemy *e, uint64_t now, bool dead) {
    StrikeTrack *t = &e->strike;
    if (t->active.phase != STRIKE_BEGIN) return;
    CoopStrike end = t->active;
    end.phase = dead ? STRIKE_DEAD : STRIKE_END;
    if (strike_apply(t,&end,t->source,now) && t->source == coop_net_my_id())
        coop_net_send_event(COOP_EV_STRIKE,&end,sizeof end);
}

static void strike_sample(struct Enemy *e, CoopEnemyDamage *o, uint64_t now) {
    if (e->animal || !e->mine || e->following || e->dead || e->last <= 0) return;
    StrikeTrack *t = &e->strike;
    if (!strike_action(o->as)) {
        if (t->active.phase == STRIKE_BEGIN && now-t->since > 90000000ull) strike_end(e,now,false);
        return;
    }
    int me = coop_net_my_id();
    if (strike_live(t,now) && t->source == me && t->active.target >= 0 && t->active.target != me &&
        !(coop_net_world_players(1.0) & (1u << t->active.target))) strike_end(e,now,false);
    if (t->active.phase != STRIKE_BEGIN || t->source != me || strncmp(t->active.action,o->as,sizeof t->active.action-1)) {
        CoopStrike begin = {.serial=now,.hash=e->hash,.area=enemy_area,.phase=STRIKE_BEGIN,.target=-1};
        if (o->flags & COOP_ENEMY_LOOK_PID)
            begin.target = (o->flags & COOP_ENEMY_LOOK_PID_MASK) >> COOP_ENEMY_LOOK_PID_SHIFT;
        else if (e->tgt_partner) begin.target = e->tgt_pid;
        if (begin.target >= 0 && begin.target != me && !(coop_net_world_players(1.0) & (1u << begin.target)))
            begin.target = -1;
        snprintf(begin.action,sizeof begin.action,"%.29s",o->as);
        if (strike_apply(t,&begin,me,now)) coop_net_send_event(COOP_EV_STRIKE,&begin,sizeof begin);
    }
    if (strike_live(t,now) && t->source == me && t->active.target >= 0 && (o->flags & COOP_ENEMY_LOOK)) {
        o->flags = (o->flags & ~COOP_ENEMY_LOOK_PID_MASK) | COOP_ENEMY_LOOK_PID |
                   ((uint32_t)t->active.target << COOP_ENEMY_LOOK_PID_SHIFT);
    }
}

static void strike_receive(int origin, const uint8_t *data, int len) {
    if (len != sizeof(CoopStrike)) return;
    CoopStrike s;
    memcpy(&s,data,sizeof s);
    if (s.area != enemy_area) return;
    for (int i=0; i<enemy_count; ++i) {
        struct Enemy *e=&enemies[i];
        if (e->hash != s.hash || !e->actor || e->animal || e->mine || e->dead || e->last <= 0) continue;
        if (coop_net_is_host() && !e->spawned && (!e->guest_runs || e->owner_pid != origin)) return;
        // Death closes the contact window. Only cumulative damage and the
        // existing save/kill checks may actually set life to zero.
        strike_apply(&e->strike,&s,origin,plat_now_ns());
        return;
    }
}
