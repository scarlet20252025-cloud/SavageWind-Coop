#pragma once
#include <stdint.h>
#include <stdbool.h>

// A healthy runner keeps authority until the same challenger is better across
// multiple network samples. A missing runner bypasses the vote at the call site.
typedef struct { int pid; uint64_t first, last; } OwnerVote;
static bool owner_confirm(OwnerVote *v, int candidate, uint64_t sample) {
    if (candidate <= 0 || !sample) {
        *v = (OwnerVote){0};
        return false;
    }
    if (candidate != v->pid || sample < v->last || sample - v->last > 400000000ull)
        *v = (OwnerVote){candidate, sample, sample};
    v->last = sample;
    if (sample - v->first < 180000000ull) return false;
    *v = (OwnerVote){0};
    return true;
}
