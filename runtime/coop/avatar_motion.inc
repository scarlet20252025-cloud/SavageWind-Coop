// Per remote avatar. Network samples advance velocity, render frames only advance the filter.
typedef struct {
    uint64_t frame_ns, sample_ns;
    float pos[3], velocity[3], previous[3];
} AvatarMotion;

static float avatar_target(AvatarMotion *m, uint64_t now, uint64_t sample, double age,
                           const float drawn[3], float target[3], bool vertical, bool horizontal, bool *jump) {
    float d2 = 0;
    for (int i = 0; i < 3; i++) {
        float d = target[i] - drawn[i];
        d2 += d * d;
    }
    *jump = d2 > 400;
    double dt = m->frame_ns && now > m->frame_ns ? (now - m->frame_ns) / 1e9 : 1.0 / 60;
    if (*jump || dt > 0.25) *m = (AvatarMotion){0};
    m->frame_ns = now;
    if (sample != m->sample_ns) {
        double span = m->sample_ns && sample > m->sample_ns ? (sample - m->sample_ns) / 1e9 : 0;
        for (int i = 0; i < 3; i++) {
            float v = span >= 0.018 && span <= 0.18 ? (float)((target[i] - m->pos[i]) / span) : 0;
            if (fabsf(v) > (i == 1 ? 8 : 24)) v = 0;
            // Require two agreeing deltas. A stop, reversal or packet burst cancels lead immediately.
            float prev = m->previous[i];
            m->velocity[i] = prev * v > 0 ? copysignf(fminf(fabsf(v), fabsf(prev)), v) : 0;
            m->previous[i] = v;
            m->pos[i] = target[i];
        }
        m->sample_ns = sample;
    }
    if (*jump || dt > 0.25) return 1;
    float k = -expm1f(-16 * (float)dt);
    if (age >= 0 && age < 0.18) {
        float lead = fminf(0.10f, (float)(age + dt * (1 - k) / k));
        if (age > 0.08) lead *= (float)((0.18 - age) / 0.10);
        float speed = hypotf(m->velocity[0], m->velocity[2]);
        float xz = fminf(lead, 0.75f / fmaxf(1, speed));
        if (horizontal) {
            target[0] += m->velocity[0] * xz;
            target[2] += m->velocity[2] * xz;
        }
        if (vertical) target[1] += m->velocity[1] * lead;
    }
    return k;
}
