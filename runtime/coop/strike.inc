// One attack window per enemy. Only the simulation owner originates a
// window. Source changes invalidate melee sweeps, never a released missile.
enum { STRIKE_BEGIN = 1, STRIKE_END, STRIKE_DEAD };
typedef struct {
    CoopStrike active;
    int source;
    uint64_t since, contact, closed, ended;
    int closed_by, contact_source;
    uint64_t contact_serial;
} StrikeTrack;
static bool strike_action(const char *s) {
    return strstr(s,"Attack") || strstr(s,"Shoot") || strstr(s,"Throw") ||
           strstr(s,"Breath") || strstr(s,"Tackle") || !strncmp(s,"Beam",4);
}
static bool strike_live(const StrikeTrack *t, uint64_t now) {
    return t->active.phase == STRIKE_BEGIN && now >= t->since && now-t->since < 1800000000ull;
}
static bool strike_apply(StrikeTrack *t, const CoopStrike *s, int source, uint64_t now) {
    if (!s->serial || !s->hash || !s->area || (unsigned)source >= COOP_MAX_PLAYERS ||
        s->target < -1 || s->target >= COOP_MAX_PLAYERS ||
        s->phase < STRIKE_BEGIN || s->phase > STRIKE_DEAD ||
        !memchr(s->action,0,sizeof s->action)) return false;
    if (s->phase == STRIKE_BEGIN) {
        if (!strike_action(s->action) || (source == t->closed_by && s->serial <= t->closed) ||
            (source == t->source && s->serial <= t->active.serial)) return false;
        t->since = now;
    } else {
        if (source != t->source || s->serial != t->active.serial || t->active.phase != STRIKE_BEGIN) return false;
        t->ended = now;
        t->closed_by = source;
        t->closed = s->serial;
    }
    t->source = source;
    t->active = *s;
    return true;
}
static bool strike_contact(StrikeTrack *t, uint64_t now) {
    // Carry the last contact across AS flicker and handoff. Distinct
    // enemies keep independent cooldowns. Long combo animations can hit again.
    if (t->contact && now >= t->contact && now-t->contact < 220000000ull) return false;
    if (strike_live(t,now)) {
        if (t->contact_serial == t->active.serial && t->contact_source == t->source &&
            now >= t->contact && now-t->contact < 600000000ull) return false;
        t->contact_serial = t->active.serial;
        t->contact_source = t->source;
    }
    t->contact = now;
    return true;
}
typedef struct {
    CoopFlight pending;
    uint64_t at;
    struct { uint64_t serial; uint32_t hash, projectile; } seen[32];
    unsigned cursor;
} FlightInbox;
static bool flight_take(FlightInbox *in, const CoopAreaFx *fx, int victim, uint32_t area, uint64_t now) {
    const CoopFlight *f = &in->pending;
    uint64_t at = in->at;
    in->at = 0;
    if (!at || memcmp(fx,&f->fx,sizeof *fx)) return true; // ordinary protocol 127
    if (now < at || now-at > 2000000000ull || victim != f->victim || area != f->strike.area ||
        !f->strike.serial || !f->projectile || !f->strike.hash) return false;
    for (int i=0; i<32; ++i)
        if (in->seen[i].serial == f->strike.serial && in->seen[i].hash == f->strike.hash &&
            in->seen[i].projectile == f->projectile) return false;
    unsigned i = in->cursor++ % 32;
    in->seen[i].serial = f->strike.serial;
    in->seen[i].hash = f->strike.hash;
    in->seen[i].projectile = f->projectile;
    return true;
}
