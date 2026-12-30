// The small-scene director runs on the LVGL thread. A moment has one
// impact beat. Interrupted scenes, demos and manual controls never score.
#include "life.h"
#include <stdlib.h>
#include <string.h>

life_t life;
const cue_t moments[LIFE_COUNT] = {[STILL] = {"", 0, -1},
                                   [SHARE] = {"Half for you", 44, 26},
                                   [HANDSHAKE] = {"Secret handshake", 46, 30},
                                   [CHEER] = {"Biggest fan", 46, 27},
                                   [CUP_DUEL] = {"My trophy!", 46, 27},
                                   [SABOTAGE] = {"Clipped wings", 48, 29},
                                   [RACE] = {"Type-off", 50, 34},
                                   [SCHEME] = {"Double trouble", 50, 31},
                                   [PEACE] = {"Peace offering", 50, 31},
                                   [JOIN_IN] = {"Room for three", 48, 31},
                                   [SHIELD] = {"Air defense", 50, 30},
                                   [ORIGAMI] = {"Paper crane", 40, 26},
                                   [BIRD] = {"Birdwatch", 36, 20},
                                   [MUGS] = {"Just one more", 40, 25},
                                   [DOODLE] = {"Portrait artist", 42, 29},
                                   [PAPER_NAP] = {"Power nap", 43, 29},
                                   [TAIL_STASH] = {"Secret stash", 38, 26},
                                   [ROBOT] = {"Little helper", 42, 25},
                                   [ALIGN] = {"Perfect order", 36, 23},
                                   [OIL] = {"Squeaky joint", 37, 24},
                                   [KEYBOARD] = {"Keyboard mod", 38, 23},
                                   [PADDLE] = {"Visor arcade", 44, 28},
                                   [MEASURE] = {"Quality check", 36, 23},
                                   [SHINY] = {"Treasure", 38, 25},
                                   [INVERT] = {"Deep thought", 40, 24},
                                   [MOON] = {"Moon call", 43, 27},
                                   [TWIN] = {"Seeing double", 44, 27},
                                   [ADOPT] = {"Little star", 43, 27},
                                   [GRAVITY] = {"Gravity glitch", 44, 29},
                                   [CAT_WALK] = {"Making rounds", 57, 37},
                                   [CAT_NAP] = {"Warm keys", 58, 36},
                                   [CAT_CUP] = {"Gravity test", 51, 30},
                                   [CAT_STAR] = {"Star chase", 56, 32},
                                   [CAT_COG] = {"Gear jam", 53, 32},
                                   [CAT_CHAIR] = {"Seat taken", 54, 33},
                                   [CAT_GIFT] = {"A fine sock", 53, 32},
                                   [ARRIVAL] = {"First light", 50, 33},
                                   [STACKS] = {"Morning rush", 40, 27},
                                   [LUNCH] = {"Lunch swap", 46, 30},
                                   [FRIES] = {"Fry thief", 44, 25},
                                   [TOYS] = {"Coffee break", 44, 28},
                                   [SUNSET] = {"Closing time", 44, 28},
                                   [BLANKETS] = {"Night shift", 46, 29},
                                   [GHOST] = {"The 3 AM shift", 60, 38},
                                   [RAIN] = {"Indoor umbrella", 40, 22},
                                   [THUNDER] = {"Thunder!", 37, 16},
                                   [SNOW] = {"First snow", 43, 28},
                                   [LEAVES] = {"Leaf pile", 41, 26},
                                   [HEIST] = {"Cookie heist", 67, 43},
                                   [GAMES] = {"Office Olympics", 69, 51},
                                   [CLONE] = {"Productivity x2", 57, 36},
                                   [UFO] = {"Return to sender", 62, 42},
                                   [INSPECTOR] = {"Inspection day", 64, 43},
                                   [LAVA] = {"Floor is lava", 57, 40},
                                   [TOWN] = {"Tiny city", 62, 44},
                                   [STARE] = {"We see you", 52, 35},
                                   [KIDS] = {"Bring the kids", 63, 43},
                                   [BLACKOUT] = {"Power cut", 61, 40},
                                   [MANY_HANDS] = {"Extra hands", 37, 26},
                                   [BIG_JOB] = {"Long haul", 40, 26},
                                   [WIN_STREAK] = {"Encore!", 47, 29},
                                   [RESERVES] = {"Last drops", 41, 27},
                                   [SYNC] = {"In sync", 46, 30},
                                   [PEEK] = {"Just curious", 37, 21},
                                   [KNOCK] = {"Knock knock", 25, 15},
                                   [DOT] = {"Red dot", 23, 14},
                                   [TREAT] = {"Snack time", 35, 22},
                                   [BUSTED] = {"Who, us?", 32, 21}};
static uint32_t roll(uint32_t n) {
    uint32_t x = life.random;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    life.random = x;
    return n ? x % n : 0;
}
static int pick(int mask) {
    if (!mask) return 0;
    int n = roll(__builtin_popcount((unsigned)mask));
    while (n-- > 0) mask &= mask - 1;
    return __builtin_ctz((unsigned)mask);
}
static bool nearby(scene_id_t id) {
    for (int i = 0; i < 4; i++)
        if (id == life.recent[i]) return true;
    return false;
}
void life_init(uint32_t seed) {
    life = (life_t){.random = seed ? seed : 0x7087126a, .culprit = -1, .cat_x = -100};
    life.signals.winner = -1;
    life_offline();
    life.due = lv_tick_get() + 6500 + roll(6500);
    life_load();
}
static int task_papers(const task_t *task) {
    if (task->key <= 0) return 0;
    char *suffix;
    long n = strtol(task->elapsed, &suffix, 10);
    if (n <= 0 || !*suffix || suffix[1]) return 0;
    if (*suffix == 'd' || *suffix == 'h') return 7;
    if (*suffix != 'm' || n < 5) return 0;
    return LV_MIN(7, 1 + n / 5);
}
static int jobs(const char *status) {
    char *suffix;
    long n = strtol(status, &suffix, 10);
    return n >= 2 && !strcmp(suffix, " working") ? LV_MIN(99, n) : 1;
}
// Count actual new completion records. The first sample after a gap or a
// provider split establishes a baseline and can never become a celebration.
static struct {
    int totals[AI_COUNT], mask;
    uint32_t at, latest[AI_COUNT];
} tally;
void life_offline(void) {
    memset(&tally, 0, sizeof tally);
    memset(life.signals.streak, 0, sizeof life.signals.streak);
    life.signals.winner = -1;
    life.culprit = -1;
}
void life_observe(const state_t *s) {
    uint32_t now = lv_tick_get();
    work_signals_t *w = &life.signals;
    int mask = 0;
    for (int i = 0; i < 3; i++) {
        bool ok = s->work && !s->ai[i].off && !s->seats[i].route && s->wins[i] >= 0;
        if (ok) mask |= SEAT(i);
        if (!ok || !(tally.mask & SEAT(i)) || now - tally.at > 15000u || s->wins[i] < tally.totals[i] ||
            s->wins[i] - tally.totals[i] > 1 || now - tally.latest[i] > 720000u) {
            w->streak[i] = 0;
            if (w->winner == i) w->winner = -1;
        }
        if (ok && (tally.mask & SEAT(i)) && now - tally.at <= 15000u && s->wins[i] - tally.totals[i] == 1) {
            w->streak[i] = LV_MIN(99, w->streak[i] + 1);
            tally.latest[i] = now;
            if (w->streak[i] >= 2) {
                w->winner = i;
                w->win_at = now;
            }
        }
        tally.totals[i] = ok ? s->wins[i] : 0;
    }
    tally.at = now;
    tally.mask = mask;
    if (now - w->win_at > 45000u) w->winner = -1;
    life_calendar(s->date);
    life_checkpoint(now);
}
static int weather(int slot) {
    // A local diorama, not a forecast. Stable between visits, with plenty
    // of clear sky. Neighbouring blocks of the same weather run together.
    static const int pattern[] = {0, RAIN, THUNDER, 0, 0, LEAVES, 0, SNOW, SNOW, 0, 0, RAIN, 0, 0, LEAVES, 0, 0};
    return pattern[(slot + life.memory.date * 7) % 17];
}
void life_signals(const state_t *s, int regulars, int finished, int awards, bool blocked) {
    work_signals_t *w = &life.signals;
    life.blocked = blocked;
    w->working = w->idle = w->low = w->jobs = w->papers = 0;
    w->regulars = regulars;
    w->finished = blocked ? 0 : finished;
    w->awards = awards & regulars;
    for (int i = 0; i < 3; i++) {
        if (!(regulars & SEAT(i))) continue;
        const office_seat_t *seat = &s->seats[i];
        int mood = seat->route ? seat->mood : s->ai[i].mood;
        if (mood == MOOD_WORKING) {
            w->working |= SEAT(i);
            if (i == AI_CLAUDE && s->work) w->papers = task_papers(&s->tasks[i]);
            if (i == AI_CODEX) w->jobs = jobs(seat->route ? seat->status : s->ai[i].status);
        }
        if (mood == MOOD_IDLE) w->idle |= SEAT(i);
        if (s->ai[i].h5 >= 85 || s->ai[i].wk >= 85) w->low |= SEAT(i);
    }
    int h = atoi(s->time), m = strchr(s->time, ':') ? atoi(strchr(s->time, ':') + 1) : -1;
    life.clock_ok = h >= 0 && h < 24 && m >= 0 && m < 60;
    life.hour = life.clock_ok ? h : 12;
    life.minute = life.clock_ok ? m : 0;
    life.period = life.hour < 6    ? BLANKETS
                  : life.hour < 9  ? ARRIVAL
                  : life.hour < 12 ? STACKS
                  : life.hour < 14 ? LUNCH
                  : life.hour < 17 ? TOYS
                  : life.hour < 20 ? SUNSET
                                   : BLANKETS;
    life.weather = life.clock_ok ? weather(life.hour * 2 + life.minute / 30) : STILL;
    if (s->plus) {
        // The scene director and the sky share the same season. A rainy day
        // can still bring the original half-hour thunderstorm.
        static const scene_id_t scene[] = {STILL, RAIN, SNOW, STILL, LEAVES};
        if (s->weather != 1 || life.weather != THUNDER) life.weather = scene[LV_CLAMP(0, s->weather, 4)];
    }
    if (blocked) {
        life.culprit = -1;
        life.knocks = 0;
        life.holding = false;
    }
}
static int solo(scene_id_t id) {
    if ((id >= ORIGAMI && id <= TAIL_STASH) || id == CAT_CHAIR || id == THUNDER || id == BIG_JOB || id == DOT)
        return AI_CLAUDE;
    if ((id >= ROBOT && id <= MEASURE) || id == CAT_COG || id == RAIN || id == CLONE || id == MANY_HANDS ||
        id == SHIELD)
        return AI_CODEX;
    if ((id >= SHINY && id <= GRAVITY) || id == CAT_STAR || id == SNOW || id == UFO) return AI_GEMINI;
    return -1;
}
static bool group(scene_id_t id) {
    return (id >= HEIST && id <= BLACKOUT && id != CLONE && id != UFO) || id == SCHEME || id == JOIN_IN || id == SYNC;
}
static bool pair_scene(scene_id_t id) {
    return id <= SHIELD || id == FRIES || id == LUNCH || id == PEEK || id == CAT_WALK;
}
static bool valid(moment_t m) {
    work_signals_t *w = &life.signals;
    if (life.blocked || !m.id || !m.mask) return false;
    if (m.preview) return !m.guest || *guest_name(m.guest);
    int active = w->regulars;
    if (m.guest) {
        int who = partner_of(m);
        return m.guest < GUEST_LIMIT && (unsigned)who < AI_COUNT && m.guest_seat < AI_COUNT &&
               life.seated[m.guest_seat] == m.guest && (active & SEAT(who)) && m.mask == duo(who, m.guest_seat);
    }
    if (m.id == WIN_STREAK) active |= w->finished & SEAT(m.a);
    if (m.mask & ~active) return false;
    if (m.id >= RAIN && m.id <= LEAVES && m.id != life.weather) return false;
    if (m.id >= ARRIVAL && m.id <= BLANKETS && (m.id == FRIES ? LUNCH : m.id) != life.period) return false;
    switch (m.id) {
    case GHOST:
        return life.clock_ok && life.hour == 3;
    case MANY_HANDS:
        return w->jobs >= 2;
    case BIG_JOB:
        return w->papers > 0;
    case WIN_STREAK:
        return w->streak[m.a] >= 2 && (w->regulars & ~SEAT(m.a));
    case RESERVES:
        return (w->low & m.mask) == m.mask;
    case SYNC:
        return w->working == 7;
    case PEEK:
        return (w->idle & SEAT(m.a)) && (w->working & SEAT(m.b));
    case PAPER_NAP:
    case PADDLE:
    case BIRD:
        return (w->idle & SEAT(m.a)) != 0;
    case CAT_NAP:
        return (w->working & SEAT(m.a)) != 0;
    case CAT_CUP:
        return (w->awards & SEAT(m.a)) != 0;
    case MOON:
        return life.hour < 6 || life.hour >= 20;
    case INVERT:
        return (w->working & SEAT(m.a)) != 0;
    default:
        return true;
    }
}
bool life_valid(void) { return valid(life.now); }
static moment_t make(scene_id_t id, int a, int b, bool natural, bool preview) {
    moment_t m = {.id = id, .natural = natural, .preview = preview};
    if (!id || (unsigned)id >= LIFE_COUNT) return (moment_t){0};
    int active = preview ? 7 : life.signals.regulars;
    if (solo(id) >= 0) a = solo(id);
    if ((unsigned)a >= 3) a = pick(active);
    if ((unsigned)b >= 3 || b == a) b = preview ? (a + 1) % 3 : pick(active & ~SEAT(a));
    if (b == a) b = (a + 1) % 3;
    if (id == SHIELD && preview) b = AI_CLAUDE;
    m.a = a;
    m.b = b;
    m.mask = group(id) ? 7 : pair_scene(id) ? duo(a, b) : SEAT(a);
    if (id == ARRIVAL || id == BLANKETS || id == SUNSET || id == STACKS || id == KNOCK || id == GHOST ||
        id == BUSTED || id == WIN_STREAK)
        m.mask = active | SEAT(a);
    if (id == RESERVES) m.mask = preview ? 7 : life.signals.low;
    if (id == WIN_STREAK) m.detail = preview ? 3 : life.signals.streak[a];
    if (id == KNOCK) m.detail = life.knocks;
    if (id == BIG_JOB) m.detail = preview ? 6 : life.signals.papers;
    if (id == SHARE || id == PEACE || id == CHEER || id == HANDSHAKE || id == ORIGAMI)
        m.detail = preview ? (id == PEACE ? -5 : 9) : bond(a, b)->bond;
    if (id == ORIGAMI && (active & SEAT(AI_CODEX)) && (preview || bond(0, 1)->hits || bond(0, 1)->bond < 0))
        m.mask |= SEAT(AI_CODEX);
    return m;
}
static moment_t guest_pair(scene_id_t id, int guest, int seat, int crew, bool guest_first, bool preview) {
    const friendship_t *f = guest_bond(guest, crew);
    if (id == PEACE) guest_first = preview || f->offender == PILOT + 1;
    if (id == SHIELD) guest_first = false;
    return (moment_t){.id = id,
                      .guest = guest,
                      .guest_seat = seat,
                      .a = guest_first ? seat : crew,
                      .b = guest_first ? crew : seat,
                      .mask = duo(crew, seat),
                      .natural = !preview,
                      .preview = preview,
                      .detail = preview ? (id == PEACE ? -5 : 9) : f->bond};
}
static void start(moment_t m) {
    life.now = m;
    life.cat_x = -100;
    life.purr = 0;
    if (m.natural) {
        for (int i = 3; i > 0; i--) life.recent[i] = life.recent[i - 1];
        life.recent[0] = m.id;
    }
}
bool guest_demo(int guest, int crew, scene_id_t id) {
    if (guest <= 0 || guest >= GUEST_LIMIT || (unsigned)crew >= AI_COUNT || (id == SHIELD && crew != AI_CODEX))
        return false;
    // A separate preview cast keeps the real desk assignments intact.
    moment_t m = guest_pair(id, guest, crew == AI_GEMINI ? 1 : crew + 1, crew, true, true);
    if (!valid(m) || !guest_caption(m)) return false;
    if (guest < ROLE_COUNT) {
        if (id == HANDSHAKE) m.airborne = SKY_FIVE;
        if (id == CUP_DUEL) m.airborne = CUP_TUSSLE;
    }
    start(m);
    return true;
}
const char *guest_caption(moment_t m) {
    if (m.airborne) return greetings[m.airborne].caption;
    switch (m.id) {
    case SHARE:
        return "Special delivery";
    case HANDSHAKE:
    case CHEER:
    case RACE:
    case CUP_DUEL:
    case PEACE:
    case SABOTAGE:
    case SHIELD:
        return moments[m.id].caption;
    default:
        return NULL;
    }
}
scene_id_t guest_next(scene_id_t id, int crew) {
    static const scene_id_t order[] = {SHARE, HANDSHAKE, CHEER, RACE, CUP_DUEL, SABOTAGE, SHIELD, PEACE};
    for (size_t i = 0; i + 1 < sizeof order / sizeof *order; i++)
        if (order[i] == id) return order[i + 1] == SHIELD && crew != AI_CODEX ? PEACE : order[i + 1];
    return SHARE;
}
bool life_start(scene_id_t id, int a, int b, bool natural, bool preview) {
    moment_t m = make(id, a, b, natural, preview);
    if (!valid(m)) return false;
    start(m);
    return true;
}
bool life_demo(scene_id_t id, int a, int b) {
    if (id <= STILL || id >= LIFE_COUNT) return false;
    if (a < 0) {
        a = 0;
        b = 1;
    }
    if (id == PEEK || id == CAT_GIFT) {
        a = 2;
        b = 1;
    }
    if (id == CAT_CUP || id == CAT_NAP || id == WIN_STREAK) {
        a = 1;
        b = 0;
    }
    return life_start(id, a, b, false, true);
}
void life_cancel(void) {
    if (playing() && !rehearsing()) life.due = lv_tick_get() + 13500 + roll(17600);
    life.now = (moment_t){0};
    life.cat_x = -100;
    life.purr = 0;
    life.holding = false;
}
void life_depart(void) {
    life.left_at = lv_tick_get();
    if (!rehearsing() && (life.now.id == TAIL_STASH || life.now.id == FRIES || life.now.id == HEIST ||
                          life.now.id == SCHEME || life.now.id == PADDLE))
        life.culprit = life.now.a;
    life_cancel();
    life_checkpoint(lv_tick_get());
}
void life_cat_hit(int x, int y) {
    life.cat_x = x;
    life.cat_y = y;
}
bool life_pet(int x, int y) {
    if (life.blocked || life.panel || rehearsing() || abs(x - life.cat_x) > 31 || abs(y - life.cat_y) > 24)
        return false;
    life.purr = 15;
    return true;
}

static void consider(moment_t *choice, int *total, scene_id_t id, int a, int b, int weight) {
    if (!weight || nearby(id)) return;
    moment_t m = make(id, a, b, true, false);
    if (!valid(m)) return;
    *total += weight;
    if ((int)roll(*total) < weight) *choice = m;
}
prank_t guest_flight(prank_t p, const dropins_t *v, int regulars) {
    // Keep the shuffled arrivals and every earned return plane. Within
    // that rotation, familiar pilots seek out a friend or an old rival.
    if (!p.rider || life.blocked || !can_play(p, regulars, false) || social_visit(p) || (p.outcome & RETURN_MAIL))
        return p;
    int total = 0;
    for (int i = 0; i < AI_COUNT; i++) {
        if (!(regulars & SEAT(i)) || v->score[p.rider][i] || (v->last && v->last_target == i && i != p.to)) continue;
        const friendship_t *f = guest_bond(p.rider, i);
        int weight = 5 + LV_MIN(6, abs(f->bond)) + (f->offender ? 2 : 0);
        total += weight;
        if ((int)roll(total) < weight) p.to = i;
    }
    p.cast = SEAT(p.to);
    p.outcome = p.to == AI_CLAUDE || (p.to == AI_CODEX && roll(2)) ? RIGHT_WINDOW : 0;
    const friendship_t *f = guest_bond(p.rider, p.to);
    int draw = roll(100);
    if (f->bond >= 4 && draw < 29)
        p.visit = SKY_FIVE;
    else if (f->bond <= -4 && draw < 29)
        p.visit = CUP_TUSSLE;
    else if (draw < (f->bond >= 4 ? 76 : f->bond <= -4 ? 62 : 59))
        p.visit = f->offender == PILOT + 1 ? OLIVE_BRANCH : BRING_GIFT;
    return p;
}
static void consider_guests(moment_t *choice, int *total, int active) {
    for (int seat = 0; seat < AI_COUNT; seat++) {
        int g = life.seated[seat];
        if (!g) continue;
        for (int i = 0; i < AI_COUNT; i++) {
            if (!(active & SEAT(i))) continue;
            const friendship_t *f = guest_bond(g, i);
            bool close = f->bond >= 4, rivals = f->bond <= -4;
            const struct {
                scene_id_t id;
                int weight;
            } choices[] = {{SHARE, close    ? 13
                                   : rivals ? 5
                                            : 10},
                           {HANDSHAKE, close ? 10 : 0},
                           {CHEER, close ? 9 : 4},
                           {RACE, rivals ? 12 : 3},
                           {CUP_DUEL, rivals ? 8 : 2},
                           {SABOTAGE, rivals ? 7 : 2},
                           {PEACE, f->offender ? (rivals ? 15 : 10) : 0},
                           {SHIELD, i == AI_CODEX && f->hits >= 2 ? 36 : 0}};
            for (size_t n = 0; n < sizeof choices / sizeof *choices; n++) {
                scene_id_t id = choices[n].id;
                int weight = choices[n].weight;
                if (!weight || nearby(id)) continue;
                moment_t m = guest_pair(id, g, seat, i, id == SHARE || roll(2), false);
                if (!valid(m)) continue;
                *total += weight;
                if ((int)roll(*total) < weight) *choice = m;
            }
        }
    }
}
#ifdef ESP_PLATFORM
static
#endif
    moment_t life_choose(void) {
    work_signals_t *w = &life.signals;
    int active = w->regulars;
    int total = 0;
    moment_t choice = {0};
    if (life.blocked || !active) return choice;
    // Pick the pair first. A strong history attracts attention, including
    // the *specific* culprit who owes a gift or inspired a safety device.
    for (int i = 0; i < 3; i++) {
        int j = (i + 1) % 3;
        if ((active & duo(i, j)) != duo(i, j)) continue;
        friendship_t *f = bond(i, j);
        int a = roll(2) ? i : j, b = i + j - a;
        bool friends = f->bond >= 4, rivals = f->bond <= -4;
        if (f->offender) {
            int who = f->offender - 1;
            consider(&choice, &total, PEACE, who, i + j - who, rivals ? 22 : 12);
        }
        if (f->hits >= 2 && (i == AI_CODEX || j == AI_CODEX))
            consider(&choice, &total, SHIELD, AI_CODEX, i + j - AI_CODEX, 46);
        consider(&choice, &total, SHARE, a, b, friends ? 10 : rivals ? 5 : 9);
        consider(&choice, &total, HANDSHAKE, a, b, friends ? 7 : 0);
        consider(&choice, &total, CHEER, a, b, friends ? 7 : 5);
        consider(&choice, &total, CUP_DUEL, a, b, rivals ? 10 : 2);
        consider(&choice, &total, SABOTAGE, a, b, rivals ? 6 : 2);
        consider(&choice, &total, RACE, a, b, rivals ? 12 : 3);
        consider(&choice, &total, JOIN_IN, a, b, friends ? 4 : 0);
        consider(&choice, &total, SCHEME, a, b, friends ? 5 : 1);
    }
    consider_guests(&choice, &total, active);
    for (scene_id_t id = ORIGAMI; id <= GRAVITY; id++) consider(&choice, &total, id, -1, -1, 4);
    int fav = favorite();
    int friend = fav >= 0 && (active & SEAT(fav)) && !roll(4) ? fav : pick(active);
    for (scene_id_t id = CAT_WALK; id <= CAT_GIFT; id++) {
        int a = id == CAT_NAP ? pick(w->working) : id == CAT_CUP ? pick(w->awards) : friend;
        consider(&choice, &total, id, a, -1, id == CAT_WALK ? 7 : 5);
    }
    consider(&choice, &total, life.period, -1, -1, 13);
    if (life.period == LUNCH) consider(&choice, &total, FRIES, -1, -1, 10);
    if (life.weather) consider(&choice, &total, life.weather, -1, -1, 12);
    if (life.hour == 3) consider(&choice, &total, GHOST, -1, -1, 7);
    // A rare scene about every 20 interludes in a full house.
    for (scene_id_t id = HEIST; id <= BLACKOUT; id++) consider(&choice, &total, id, -1, -1, 1);
    for (scene_id_t id = MANY_HANDS; id <= PEEK; id++) {
        if (id == WIN_STREAK) continue;
        consider(&choice, &total, id,
                 id == PEEK       ? pick(w->idle)
                 : id == RESERVES ? pick(w->low)
                                  : -1,
                 id == PEEK ? pick(w->working) : -1, id == SYNC || id == PEEK ? 13 : 6);
    }
    return choice;
}
bool life_tick(bool available) {
    if (life.purr > 0) life.purr--;
    if (life.blocked || life.panel) return false;
    uint32_t now = lv_tick_get();
    if (playing()) {
        moment_t *m = &life.now;
        if (m->id == DOT && life.holding && m->t >= 7) return false;
        ++m->t;
        if (m->t == moments[m->id].impact) life_commit(*m);
        int duration = m->airborne ? ARRIVE + greetings[m->airborne].duration + LEAVE : moments[m->id].duration;
        if (m->t < duration) return false;
        if (m->preview) {
            // Hold the last beat briefly, then loop without leaving the theatre.
            if (m->t >= duration + 7) m->t = 0;
            return false;
        }
        life_cancel();
        return true;
    }
    if (!available || !life.signals.regulars) return false;
    if (life.culprit >= 0) {
        int a = life.culprit;
        life.culprit = -1;
        if (now - life.left_at < 60000u && life_start(BUSTED, a, -1, false, false)) return true;
    }
    if (life.signals.winner >= 0) {
        int a = life.signals.winner;
        if (now - life.signals.win_at > 45000u)
            life.signals.winner = -1;
        else if (life_start(WIN_STREAK, a, -1, true, false)) {
            life.signals.winner = -1;
            return true;
        }
    }
    if ((int32_t)(now - life.due) < 0) return false;
    moment_t m = life_choose();
    if (!m.id) {
        life.due = now + 6500;
        return false;
    }
    start(m);
    return true;
}
int life_light(int light) {
    if (!rehearsing()) return light;
    scene_id_t id = life.now.id;
    if (id == MOON || id == GHOST || id == BLANKETS || id == BLACKOUT || id == UFO || id == SNOW) return 2;
    if (id == ARRIVAL || id == SUNSET || id == LEAVES || id == RAIN || id == THUNDER) return 1;
    return 0;
}
bool life_dim(void) {
    int t = life.now.t;
    return (life.now.id == BLACKOUT && t >= 9 && t < 52) || (life.now.id == GHOST && t > 9 && t < 49);
}
bool life_smooth(void) {
    if (life.now.airborne) return true;
    int t = life.now.t;
    if (!playing() || t < 4 || t > moments[life.now.id].duration - 5) return false;
    switch (life.now.id) {
    case SHARE:
    case SABOTAGE:
    case SCHEME:
    case SHIELD:
    case PEACE:
    case TREAT:
    case GAMES:
    case UFO:
    case GRAVITY:
    case BIRD:
    case FRIES:
    case CAT_STAR:
    case CAT_WALK:
        return true;
    default:
        return false;
    }
}
