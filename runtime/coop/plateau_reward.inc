// An exact allowlist. Never infer a reward from proximity or the avatar's gear.
#define COOP_EV_PLATEAU 60
static const char *const plateau_steps[] = {
    "IsGet_PlayerStole2", "FindDungeon_Finish", "Find_Impa_Activated", "GanonQuest_Activated"
};
static int plateau_index(const char *flag) {
    for (int i = 0; i < 4; i++) if (!strcmp(plateau_steps[i], flag)) return i;
    return -1;
}
static bool plateau_proof(int origin, int len, uint8_t flags) {
    return origin == 0 && len == 1 && (flags & 3) == 3 && !(flags & 0xf0);
}
static bool plateau_ready(bool shared, bool guest, bool calm, bool cleared, bool same_host, uint8_t flags) {
    return shared && guest && calm && cleared && same_host && plateau_proof(0, 1, flags);
}
static bool plateau_busy(const char *flag, bool prohibited, bool by_host) {
    return prohibited && !(by_host && plateau_index(flag) >= 0);
}
