// Matrices and starts use separate reliable messages. Consume each matrix
// once, on its sender's next start, before any later player can replace it.
typedef struct { CoopStoryReq q; uint64_t at; } StoryMatrix;
static StoryMatrix story_matrix[COOP_MAX_PLAYERS];
typedef struct {
    EvStory e;
    StoryMatrix matrix;
    bool pending, spot, ride;
    int origin;
    uint64_t at, idle_since, retry_at;
} PendingStory;
static PendingStory story_in, story_queue[8];  // (STORYBURST) 4 -> 8 slots for multi-player cutscene bursts
static unsigned story_count;
static void story_promote(void) {
    if (story_in.pending || !story_count) return;
    story_in = story_queue[0];
    story_in.at = plat_now_ns();  // (STORYPROMOTE) a queued request must not expire by its queue wait time
    --story_count;
    memmove(story_queue, story_queue + 1, story_count * sizeof *story_queue);
}
static bool story_same(const EvStory *a, const EvStory *b) {
    return a->area == b->area && !strcmp(a->flow,b->flow) && !strcmp(a->entry,b->entry);
}

static StoryMatrix story_take_matrix(int origin) {
    if ((unsigned)origin >= COOP_MAX_PLAYERS) return (StoryMatrix){0};
    StoryMatrix m = story_matrix[origin];
    story_matrix[origin].at = 0;
    return m;
}

static bool story_offer(int origin, const EvStory *e, StoryMatrix matrix, uint64_t now) {
    if ((unsigned)origin >= COOP_MAX_PLAYERS) return false;
    story_promote();
    if (story_in.pending && story_same(&story_in.e, e)) return true;
    for (unsigned i = 0; i < story_count; ++i)
        if (story_same(&story_queue[i].e, e)) return true;
    if (story_count == sizeof story_queue / sizeof *story_queue) {
        // (STORYBURST) queue full: drop the oldest queued request instead of refusing the new one (a lost new cutscene
        // is worse than a stale queued one); duplicates were already deduped above.
        memmove(story_queue, story_queue + 1, (story_count - 1) * sizeof *story_queue);
        story_count--;
    }
    PendingStory *slot = story_in.pending ? &story_queue[story_count++] : &story_in;
    *slot = (PendingStory){.e=*e, .matrix=matrix, .pending=true, .origin=origin, .at=now};
    return true;
}
