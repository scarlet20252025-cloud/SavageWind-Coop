static bool obj_is_crate(const char *n) {
    return !strncmp(n, "Kibako", 6) || !strncmp(n, "DgnObj_KibakoDungeon", 20) || !strncmp(n, "Obj_BreakBox", 12);
}
static bool wood_crate(const char *n) {
    return !strncmp(n, "Kibako", 6) || !strncmp(n, "DgnObj_KibakoDungeon", 20);
}
// Only the breaker rolls loot. Other breakables retain the ONEWORLD policy.
static bool crate_source(const char *name, bool share, bool fast, bool enabled) {
    return enabled && share && fast && wood_crate(name);
}
static bool crate_item(const char *name, bool arrow) {
    return arrow || !strncmp(name, "Item_", 5) || !strncmp(name, "Weapon_", 7) ||
           !strncmp(name, "Obj_Rupee", 9) || !strcmp(name, "BeeHome");
}
