// A kinematic correction can cross the local player in one update even
// when neither endpoint overlaps. Test the horizontal sweep at contact height.
// Ordinary running stays solid. Only discontinuities park the body.
static bool contact_sweep(const float from[3], const float to[3], const float me[3],
                          float radius, float height, float max_speed, double dt) {
    float dx = to[0] - from[0], dy = to[1] - from[1], dz = to[2] - from[2];
    float d2 = dx*dx + dz*dz;
    float limit = 0.18f + max_speed * (float)dt;
    if (dt > 0 && dt < 0.12 && d2 + dy*dy <= limit*limit) return false;
    float x = me[0] - from[0], z = me[2] - from[2];
    // Restrict the closest point to the part of the step at our height.
    float lo = 0, hi = 1;
    if (fabsf(dy) > 1e-6f) {
        float a = (me[1] - height - from[1]) / dy, b = (me[1] + height - from[1]) / dy;
        lo = fmaxf(0, fminf(a, b));
        hi = fminf(1, fmaxf(a, b));
        if (lo >= hi) return false;
    } else if (fabsf(me[1] - from[1]) >= height) return false;
    float t = d2 > 1e-6f ? fminf(hi, fmaxf(lo, (x*dx + z*dz) / d2)) : lo;
    x -= t*dx;
    z -= t*dz;
    return x*x + z*z < radius*radius;
}

// Never turn a parked -> solid transition or a stalled frame into a launch.
// Reduce drive on stale data while waiting for the next state sample.
static void contact_velocity(bool active, const float from[3], const float to[3], double dt,
                             double age, float limit, float v[3]) {
    v[0] = v[1] = v[2] = 0;
    if (!active || dt <= 0.001 || dt >= 0.12 || age >= 0.25) return;
    float speed2 = 0;
    for (int i = 0; i < 3; i++) {
        v[i] = (float)((to[i] - from[i]) / dt);
        speed2 += v[i] * v[i];
    }
    float scale = speed2 > limit*limit ? limit / sqrtf(speed2) : 1;
    if (age > 0.10) scale *= (float)((0.25 - age) / 0.15);
    for (int i = 0; i < 3; i++) v[i] *= scale;
}

// A kinematic proxy can pin a player against scenery even at low speed.
// Park only after sustained deep penetration. Existing re-entry clearance
// keeps the body off until the two players have actually separated.
static bool contact_pinned(uint64_t *since, uint64_t now, bool active, bool deep) {
    if (!active || !deep) { *since = 0; return false; }
    if (!*since || now < *since) *since = now;
    return now - *since >= 140000000ull;
}
