// No map boundary guesses. Before unlocking travel off the Plateau only
// allow short same-field moves with locally verified ground.
static bool travel_blocked(bool field, int glider, float distance, bool ground) {
    return field && glider != 1 && (!ground || distance >= 300.0f);
}
static bool travel_failed(const char *event) {
    return event && (!strcmp(event, "Demo048_0") || !strncmp(event, "Demo006_", 8));
}
static bool travel_absent(bool in_world, int anim, bool down) {
    return !down && (!in_world || anim == COOP_ANIM_WARP) && anim != COOP_ANIM_DIE &&
           anim != COOP_ANIM_SWIM_DIE && anim != COOP_ANIM_MASTER_DEAD && anim != COOP_ANIM_HORSE_DEAD;
}
static bool revive_linked(int mode) {
    return mode == COOP_REVIVE_WINDOW || mode == COOP_REVIVE_SHARED;
}
