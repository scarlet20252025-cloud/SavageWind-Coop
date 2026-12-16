static bool oct_view(int kind) {
    return kind == COOP_SHOTV_OCT_ROCK || kind == COOP_SHOTV_OCT_SNOW;
}
// A duplicate physics sample is not an impact. Keep the last movement
// timestamp so next velocity covers the entire time between distinct samples.
static bool oct_repeat(float speed, double elapsed) {
    return speed < 0.5f && elapsed < 0.045;
}
static float oct_contact_time(float speed) {
    return fminf(0.033f, 1.0f / fmaxf(speed, 1.0f));
}
// Advance between samples, absorb small timing errors. Never blend a
// recycled stone back to its launcher, or smooth across a reflection.
static void oct_step(float at[3], const float last[3], const float vel[3], float dt) {
    if (dt <= 0 || dt > 0.08f) return;
    float err[3], d2 = 0;
    for (int k = 0; k < 3; k++) {
        err[k] = at[k] - last[k] - vel[k] * dt;
        d2 += err[k] * err[k];
    }
    if (d2 > 2.25f) return;
    float keep = expf(-dt * 38.0f);
    for (int k = 0; k < 3; k++) at[k] -= err[k] * keep;
}
