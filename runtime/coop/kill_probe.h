#pragma once
// Directed events only. Older peers ignore the optional query.
#define COOP_EV_KILL_QUERY 58
#define COOP_EV_KILL_CONFIRM 59
typedef struct {
    uint32_t hash, ticket;
    char name[48];
} KillProbe;
static bool kill_probe_valid(const KillProbe *q) {
    if (!q->hash || !q->ticket || q->name[47] || strncmp(q->name, "Enemy_", 6) ||
        !q->name[6] || strstr(q->name, "Stal") || strstr(q->name, "_Bone")) return false;
    for (int i = 6; q->name[i]; i++) {
        char c = q->name[i];
        if (!(c == '_' || (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'))) return false;
    }
    return true;
}
static bool kill_probe_route(bool host, int tag, int type, int len) {
    return !tag && len == sizeof(KillProbe) && type == (host ? COOP_EV_KILL_QUERY : COOP_EV_KILL_CONFIRM);
}
static bool kill_probe_current(const KillProbe *q, const KillProbe *sent, uint64_t age,
                               uint64_t host, uint64_t expected, uint32_t unit, uint32_t original) {
    return host && host == expected && unit && unit == original && age < 5000000000ull &&
           q->ticket == sent->ticket && q->hash == sent->hash && !strcmp(q->name, sent->name);
}
