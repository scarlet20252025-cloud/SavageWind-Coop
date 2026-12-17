// Real-time gaps and pauses never count as stationary simulation frames.
typedef struct {
    float anchor[3];
    uint64_t last, still;
} BeamMotion;
static bool beam_stalled(BeamMotion *m, const float p[3], uint64_t now, bool paused) {
    float x = p[0] - m->anchor[0], y = p[1] - m->anchor[1], z = p[2] - m->anchor[2];
    if (paused || !m->last || now <= m->last || now - m->last > 200000000ull ||
        !(x*x + y*y + z*z < 0.0025f)) {
        memcpy(m->anchor, p, sizeof m->anchor);
        m->still = 0;
    } else m->still += now - m->last;
    m->last = paused ? 0 : now;
    return m->still >= 800000000ull;
}
static bool beam_firing(const char *as) {
    return !strcmp(as, "BeamSmall") || !strcmp(as, "BeamLarge") || !strcmp(as, "BeamMiddle");
}

// Freeze the measured ray at launch. Player IDs and avatar positions can
// change while the reliable event is in flight.
static void beam_freeze_ray(CoopBeam *e, const float dir[3], float distance) {
    e->target = -1;
    for (int j=0; j<3; j++) e->aim[j] = e->pos[j] + dir[j]*distance;
}
static bool beam_recovery(uint64_t shot, uint64_t now) {
    return shot && now >= shot && now-shot < 550000000ull;
}
static bool wildlife_follow_range(float d, bool following, bool recent_unload) {
    return d < (following ? 85.0f : recent_unload ? 42.0f : 65.0f);
}

// Aim only. Never bend the actual shot or select a damage recipient.
static bool beam_keep_lock(float locked, float nearest, float radius) {
    return locked >= 0 && locked < radius && locked <= nearest + 0.35f;
}
