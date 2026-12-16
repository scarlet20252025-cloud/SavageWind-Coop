// A pre-throw packet must not pull a skull back onto its old neck.
static bool skull_follow_ready(double elapsed, bool fresh, double age, const char *as) {
    if (!fresh || !as[0] || age < 0 || age >= elapsed) return false;
    if (elapsed >= 2.0) return true;
    return elapsed >= 0.28 && age <= 0.20 && strcmp(as, "Carried") && strncmp(as, "Die", 3);
}
static bool skull_rejoin(bool took, double elapsed, const char *local, bool fresh, double age,
                         const char *remote) {
    if (!took || elapsed < 1.5 || !fresh || age > 0.30) return false;
    bool moving = !strcmp(local, "Search") || !strcmp(local, "Walk") || !strcmp(local, "Run") ||
                  !strcmp(local, "BattleWait") || !strcmp(local, "Wait");
    return moving && (!strncmp(remote, "CatchArm", 8) || !strncmp(remote, "PreUnite", 8) ||
                      !strncmp(remote, "Unite", 5) || !strncmp(remote, "BlownOff", 8));
}
static float skull_step(float d, float k, float dt) {
    float limit = fminf(12.0f, 4.0f + 2.0f * d);
    return fminf(d * k, limit * fminf(dt, 0.05f));
}
