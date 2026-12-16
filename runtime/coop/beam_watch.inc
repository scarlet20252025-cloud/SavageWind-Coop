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
