// A death pose is cosmetic. Only combat can confirm a kill.
static bool enemy_pose_ready(int life, bool down, bool immediate, bool lethal_pending) {
    return life <= 0 || down || (!immediate && lethal_pending);
}

static bool enemy_anim_retry(uint64_t now, uint64_t sent, bool same_request, bool soft_exit) {
    if (!sent || now < sent) return true;
    uint64_t age = now - sent;
    if (same_request) return age >= 100000000ull;
    return !soft_exit || age >= 85000000ull;
}

static bool chuchu_can_wake(const char *as) {
    return as && *as && strncmp(as, "Die", 3) && strncmp(as, "Dead", 4) &&
           strncmp(as, "Death", 5) && strncmp(as, "Killed", 6) && strncmp(as, "Disappear", 9);
}

// A swarm controller is not a replacement for the individual bats it emits.
static bool keese_replacement(const char *expected, const char *actual, bool following, int life,
                              uint64_t elapsed, double age) {
    return !strcmp(expected, actual) && following && life > 0 && elapsed >= 150000000ull && age < 0.35;
}
