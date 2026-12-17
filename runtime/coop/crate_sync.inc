static bool obj_is_crate(const char *n) {
    return !strncmp(n, "Kibako", 6) || !strncmp(n, "DgnObj_KibakoDungeon", 20) || !strncmp(n, "Obj_BreakBox", 12);
}
static bool wood_crate(const char *n) {
    return !strncmp(n, "Kibako", 6) || !strncmp(n, "DgnObj_KibakoDungeon", 20);
}
// Only the breaker rolls loot. Other breakables retain the ONEWORLD policy.
// (TBOXDROP) TBox_* chests (broken by Magnesis / weapons): their destroyed actor drops rupee/item actors; treat them
// like crates for the loot watch (share=true on the breaker side; the receiver watches its own break loot to dedupe).
static bool tbox_crate(const char *n) { return !strncmp(n, "TBox_", 5); }
static bool crate_watched(const char *n) { return wood_crate(n) || tbox_crate(n); }
static bool crate_source(const char *name, bool share, bool fast, bool enabled) {
    if (!enabled) return false;
    if (wood_crate(name)) return fast && share;  // wood crates: unchanged behavior (fast = CRATEFIX)
    return tbox_crate(name);                     // TBox: independent of CRATEFIX; both sides watch
}
static bool crate_item(const char *name, bool arrow) {
    return arrow || !strncmp(name, "Item_", 5) || !strncmp(name, "Weapon_", 7) || !strncmp(name, "Armor_", 6) ||
           !strncmp(name, "Obj_Rupee", 9) || !strncmp(name, "Obj_Heart", 9) || !strcmp(name, "BeeHome");
}
