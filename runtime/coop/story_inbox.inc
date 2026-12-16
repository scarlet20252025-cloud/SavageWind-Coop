// Matrices and starts use separate reliable messages. Consume each matrix
// once, on its sender's next start, before any later player can replace it.
typedef struct { CoopStoryReq q; uint64_t at; } StoryMatrix;
static StoryMatrix story_matrix[COOP_MAX_PLAYERS];
static struct {
    EvStory e;
    StoryMatrix matrix;
    bool pending, spot, ride;
    uint64_t at, idle_since;
} story_in;

static StoryMatrix story_take_matrix(int origin) {
    if ((unsigned)origin >= COOP_MAX_PLAYERS) return (StoryMatrix){0};
    StoryMatrix m = story_matrix[origin];
    story_matrix[origin].at = 0;
    return m;
}

static bool story_offer(const EvStory *e, StoryMatrix matrix, uint64_t now) {
    if (story_in.pending) {
        // A duplicate is covered by the original broadcast ACK. A conflicting
        // request needs a negative answer instead of erasing the first wait.
        return story_in.e.area == e->area && !strcmp(story_in.e.flow, e->flow) &&
               !strcmp(story_in.e.entry, e->entry);
    }
    story_in.e = *e;
    story_in.matrix = matrix;
    story_in.pending = true;
    story_in.spot = story_in.ride = false;
    story_in.at = now;
    story_in.idle_since = 0;
    return true;
}
