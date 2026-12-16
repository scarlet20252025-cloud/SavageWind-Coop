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

// A second, length-tagged snapshot on the existing host-only reward channel.
// The bit order is fixed; no peer-supplied flag or item strings are executed.
static const struct { const char *clear, *item, *upgraded; } champion_keys[] = {
    {"Clear_RemainsWind", "Obj_HeroSoul_Rito", "Obj_DLC_HeroSoul_Rito"},
    {"Clear_RemainsWater", "Obj_HeroSoul_Zora", "Obj_DLC_HeroSoul_Zora"},
    {"Clear_RemainsFire", "Obj_HeroSoul_Goron", "Obj_DLC_HeroSoul_Goron"},
    {"Clear_RemainsElectric", "Obj_HeroSoul_Gerudo", "Obj_DLC_HeroSoul_Gerudo"}
};
static int champion_index(const char *name) {
    for (int i = 0; i < 4; ++i)
        if (!strcmp(name, champion_keys[i].item)) return i;
    return -1;
}
static bool champion_packet(int origin, const uint8_t *data, int len) {
    return origin == 0 && len == 2 && data[0] == 0xc1 && !(data[1] & 0xf0);
}
typedef struct {
    uint64_t host, calm, next, proof_at, champion_at, retry[4];
    uint8_t flags, champions;
    int attempts;
} ProgressState;
static ProgressState plateau;
