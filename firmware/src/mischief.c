#include "mischief.h"

const cue_t cues[SCENE_COUNT] = {
    [QUIET] = {"Toss plane", 0, 0},       [PLANE] = {"Air mail", 43, 26},     [COFFEE] = {"Coffee thief", 52, 16},
    [FISHING] = {"Gone fishing", 55, 17}, [LASER] = {"Red dot", 52, 24},      [BUBBLE] = {"Bubble trap", 54, 17},
    [NOTE] = {"Sticky note", 50, 18},     [SNACK] = {"Cookie thief", 52, 18}, [UNPLUG] = {"Unplugged", 55, 18},
    [TICKLE] = {"Achoo!", 55, 20},        [WAR] = {"Paper war", 76, 20},      [BOSS] = {"On break", 52, 25},
    [RAVE] = {"Night shift", 69, 16},     [COPIER] = {"Photocopy", 62, 28},   [PLOT] = {"In cahoots", 58, 39},
    [QUIT] = {"I quit!", 72, 18},         [LAUNCHER] = {"Payback!", 80, 39},
    [INKOGNITO] = {"Inkognito", 64, 21},    [STATIC_CLING] = {"Static cling", 60, 17},
    [FROG_PRINCE] = {"Frog prince", 70, 23}, [MAESTRO] = {"Maestro", 68, 20},
    [POPCORN] = {"Popcorn!", 66, 24},       [ZERO_G] = {"Zero gravity", 68, 21},
    [FLOWER_POWER] = {"Flower power", 74, 24}, [COPYCAT] = {"Copycat", 69, 20},
    [ROCKET_FUEL] = {"Rocket fuel", 63, 23}, [AUTO_PAT] = {"Auto-pat", 62, 24},
    [DUCK_DROP] = {"Duck drop", 70, 28},
    [KEYBOARD_CAT] = {"Keyboard cat", 78, -1},
    [COFFEE_TRUCE] = {"Coffee truce", 82, -1},
    [SIGNAL_HOME] = {"Signal from home", 82, -1},
};
const cue_t greetings[VISIT_COUNT] = {
    [BRING_GIFT] = {"Gift drop", 46, 26},
    [OLIVE_BRANCH] = {"Truce?", 50, 31},
    [SKY_FIVE] = {"Sky high five", 46, 22},
    [CUP_TUSSLE] = {"Trophy tug", 46, 27},
};
int prank_impact(prank_t p) {
    if (social_visit(p)) return ARRIVE + greetings[p.visit].impact;
    if (p.rider) return ARRIVE + cues[p.kind].impact;
    return p.kind == PLANE && p.outcome == DUCK ? 35 : cues[p.kind].impact;
}
int prank_duration(prank_t p) {
    if (p.rider) return flight_end(p) + (p.outcome & RETURN_MAIL ? CHASE : 0) + LEAVE;
    return p.kind == PLANE && p.outcome == DUCK ? 52 : cues[p.kind].duration;
}

// Seeded from hardware once, reproducible in the simulator.
static unsigned roll(mischief_t *m, unsigned limit) {
    uint32_t x = m->random ? m->random : 0x1a2b3c4d;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    m->random = x;
    return x % limit;
}
uint32_t next_delay(mischief_t *m) {
    return 45000 + roll(m, 75001);
}

static int pick(mischief_t *m, int mask) {
    int n = roll(m, __builtin_popcount((unsigned)mask));
    while (n-- > 0) mask &= mask - 1;
    return __builtin_ctz((unsigned)mask);
}
static prank_t pair(gag_t kind, int from, int to) {
    return (prank_t){.kind = kind, .from = from, .to = to, .cast = SEAT(from) | SEAT(to)};
}
static const int fox = AI_CLAUDE, bot = AI_CODEX, alien = AI_GEMINI;

bool can_play(prank_t p, int eligible, bool night) {
    if (!p.cast || (eligible & p.cast) != p.cast) return false;
    if (p.rider)
        return (unsigned)p.rider < ROLE_COUNT && p.from == PILOT && (unsigned)p.to < AI_COUNT &&
               (unsigned)p.visit < VISIT_COUNT && !(social_visit(p) && (p.outcome & RETURN_MAIL)) &&
               p.cast == SEAT(p.to) && !p.payback && p.kind == signature_of(p.rider, 0);
    if (p.kind == KEYBOARD_CAT) return p.cast & SEAT(bot);
    if (p.kind == COFFEE_TRUCE) return (p.cast & SEAT(bot)) && (p.cast & SEAT(fox));
    if (p.kind == SIGNAL_HOME) return p.cast & SEAT(alien);
    return p.kind > QUIET && p.kind < GAG_COUNT && (p.kind != RAVE || night);
}
prank_t next_story(int regulars, bool night, gag_t after) {
    // Supporting actors are optional. The pilot normally visits at night.
    for (int i = 0; i < SCENE_COUNT - GAG_COUNT; i++) {
        if (after < KEYBOARD_CAT || ++after == SCENE_COUNT) after = KEYBOARD_CAT;
        if (after == SIGNAL_HOME && !night) continue;
        prank_t p = {.kind = after, .cast = after == SIGNAL_HOME ? regulars & ~SEAT(fox) : regulars};
        if (can_play(p, regulars, night)) return p;
    }
    return (prank_t){0};
}
static prank_t toss(mischief_t *m, int eligible) {
    // Draw a directed pair, excluding the last throw even with just two desks.
    int options[6], n = 0;
    for (int i = 0; i < AI_COUNT; i++)
        for (int j = 0; j < AI_COUNT; j++) {
            int id = 3 * i + j;
            if (i != j && (eligible & SEAT(i)) && (eligible & SEAT(j)) && id != m->last_plane) options[n++] = id;
        }
    int id = options[roll(m, n)];
    prank_t p = pair(PLANE, id / 3, id % 3);
    int chance = roll(m, 100);
    if (chance < 30 && eligible == 7 && p.to == bot) {
        p.outcome = DUCK;
        p.cast = eligible;
    } else if (chance >= 76)
        p.outcome = CATCH;
    return p;
}
// Each character brings their own props. A visiting fox at desk 2 is
// still a poet, never an alien. Regulars use these moves only with guests.
gag_t signature_of(role_t role, int desk) {
    static const gag_t moves[ROLE_COUNT] = {
        [SONNET] = INKOGNITO, [NEON] = STATIC_CLING,  [FABLE] = FROG_PRINCE, [OPUS] = MAESTRO,
        [CARBON] = POPCORN,   [ASTRA] = ZERO_G,        [SOL] = FLOWER_POWER,  [VISITOR] = COPYCAT};
    static const gag_t replies[] = {[AI_CLAUDE] = ROCKET_FUEL, [AI_CODEX] = AUTO_PAT, [AI_GEMINI] = DUCK_DROP};
    return role ? moves[role] : replies[desk];
}
bool fits_pair(prank_t p, const avatar_t actors[AI_COUNT]) {
    int a = p.from, b = p.to;
    if (p.rider) {
        if (!can_play(p, (1 << AI_COUNT) - 1, false) || actors[b].role) return false;
        for (int i = 0; i < AI_COUNT; i++)
            if (actors[i].role == p.rider) return false;
        return true;
    }
    return (unsigned)a < AI_COUNT && (unsigned)b < AI_COUNT && a != b && p.cast == (SEAT(a) | SEAT(b)) &&
           (actors[a].role || actors[b].role) && p.kind == signature_of(actors[a].role, a);
}
// Share the existing prank timer. The first visitor can arrive on either
// of the first two opportunities, then one to three other pranks intervene.
bool visit_due(mischief_t *rng, const dropins_t *v) {
    if (!v->last) return v->other_pranks || !roll(rng, 2);
    return v->other_pranks >= 3 || (v->other_pranks && !roll(rng, 4 - v->other_pranks));
}
prank_t choose_dropin(mischief_t *rng, const dropins_t *v, int regulars, const avatar_t actors[AI_COUNT]) {
    unsigned available = ((1u << ROLE_COUNT) - 1) & ~1u;
    for (int i = 0; i < AI_COUNT; i++) {
        if (actors[i].role) regulars &= ~SEAT(i);
        available &= ~(1u << actors[i].role);
    }
    if (!regulars || !available) return (prank_t){0};
    // Draw without replacement. A seated model cannot also fly in.
    unsigned remaining = available & ~v->seen;
    if (!remaining) remaining = available & ~(1u << v->last);
    if (!remaining) remaining = available;
    role_t rider = (role_t)pick(rng, remaining);
    int recall = 0;
    for (int i = 0; i < AI_COUNT; i++)
        if (v->score[rider][i]) recall |= SEAT(i);
    int choices = regulars;
    if ((recall & regulars) && roll(rng, 3)) choices &= recall;
    if (v->last && (choices & ~SEAT(v->last_target))) choices &= ~SEAT(v->last_target);
    int target = pick(rng, choices);
    bool right = target == fox || (target == bot && roll(rng, 2));
    return (prank_t){.kind = signature_of(rider, 0), .from = PILOT, .to = target, .cast = SEAT(target),
                     .outcome = (right ? RIGHT_WINDOW : 0) | (v->score[rider][target] ? RETURN_MAIL : 0),
                     .rider = rider};
}
void record_dropin(dropins_t *v, prank_t p, int beat) {
    if (!p.rider) {
        if (p.kind && p.kind < GAG_COUNT && beat == prank_impact(p) && v->other_pranks < 3) v->other_pranks++;
        return;
    }
    if (!beat) {
        if (v->seen & (1u << p.rider)) v->seen = 0;
        v->seen |= 1u << p.rider;
        v->last = p.rider;
        v->last_target = p.to;
        v->other_pranks = 0;
    }
    if (social_visit(p)) return; // Social calls consume a visit but never earn a revenge plane.
    if (beat == prank_impact(p)) {
        for (int role = SONNET; role < ROLE_COUNT; role++)
            for (int i = 0; i < AI_COUNT; i++)
                if (v->score[role][i]) v->score[role][i]--;
        v->score[p.rider][p.to] = 12;
    }
    // A canceled flight doesn't settle a score. The plane has to land.
    if ((p.outcome & RETURN_MAIL) && beat == flight_end(p) + MAIL_HIT) v->score[p.rider][p.to] = 0;
}
static bool recent(const mischief_t *m, gag_t k) {
    return m->last[0] == k || m->last[1] == k;
}
prank_t visiting_prank(mischief_t *m, int eligible, bool night, bool plane_only,
                       const avatar_t actors[AI_COUNT], int requested) {
    if (__builtin_popcount((unsigned)eligible) < 2) return (prank_t){0};
    if (plane_only) return toss(m, eligible);

    // A long press explicitly calls that character. Otherwise rotate the
    // leads, favor mixed duos, and occasionally settle an old score.
    prank_t lead = {0}, reply = {0};
    int total = 0, best = -1;
    for (int i = 0; i < AI_COUNT; i++) {
        if (!(eligible & SEAT(i)) || (requested >= 0 && requested != i)) continue;
        gag_t k = signature_of(actors[i].role, i);
        if (requested < 0 && recent(m, k)) continue;
        for (int j = 0; j < AI_COUNT; j++) {
            if (i == j || !(eligible & SEAT(j)) || (!actors[i].role && !actors[j].role)) continue;
            grudge_t g = m->owes[i][j];
            if (g.cause && g.age >= g.delay) {
                int score = 8 * g.age + roll(m, 8);
                if (score > best) {
                    reply = pair(k, i, j);
                    reply.payback = true;
                    best = score;
                }
            }
            if (g.cause && requested < 0) continue;
            int weight = !actors[j].role ? 7 : !actors[i].role ? 4 : 2;
            total += weight;
            if ((int)roll(m, total) < weight) lead = pair(k, i, j);
        }
    }
    if (reply.kind && (requested >= 0 || !lead.kind || (int)roll(m, 100) < 35 + best / 2)) return reply;
    if (requested >= 0 || (lead.kind && (!m->last[0] || roll(m, 100) < 78))) return lead;

    // Keep shared mischief in the rotation even with only two desks.
    gag_t options[] = {PLANE, BOSS, RAVE, WAR, PLOT};
    unsigned count = 0;
    for (size_t i = 0; i < sizeof options / sizeof *options; i++) {
        gag_t k = options[i];
        if (recent(m, k) || (k == RAVE && !night) || ((k == WAR || k == PLOT) && eligible != 7)) continue;
        options[count++] = k;
    }
    if (!count && lead.kind) return lead;
    prank_t p = toss(m, eligible);
    p.kind = count ? options[roll(m, count)] : m->last[0] == PLANE ? BOSS : PLANE;
    if (p.kind != PLANE) {
        p.cast = eligible;
        p.outcome = BONK;
    }
    return p;
}
static prank_t retaliation(mischief_t *m, int eligible) {
    // The oldest eligible score gets first dibs. An unrelated gag or two
    // must land first, and a missed opportunity doesn't spend the grudge.
    int best = -1, a = 0, b = 0;
    for (int i = 0; i < AI_COUNT; i++)
        for (int j = 0; j < AI_COUNT; j++) {
            grudge_t g = m->owes[i][j];
            if (!g.cause || g.age < g.delay || !(eligible & SEAT(i)) || !(eligible & SEAT(j))) continue;
            int score = 8 * g.age + roll(m, 8);
            if (score > best) {
                best = score;
                a = i;
                b = j;
            }
        }
    if (best < 0 || (m->last[0] == LAUNCHER) || (int)roll(m, 100) >= 29 + best / 2) return (prank_t){0};

    gag_t kind;
    if (a == bot) {
        // Codex saves the heavy machinery for incoming air mail. For a
        // lesser offense, he often confiscates the coffee or returns a snack raid.
        bool air_mail = m->owes[a][b].cause == PLANE || m->owes[a][b].cause == PLOT;
        if (m->last[1] != LAUNCHER && m->last[2] != LAUNCHER && (air_mail || !roll(m, 4)))
            kind = LAUNCHER;
        else if (b == fox)
            kind = roll(m, 2) ? COFFEE : LASER;
        else
            kind = roll(m, 2) ? PLANE : SNACK;
    } else if (a == alien)
        kind = roll(m, 2) ? BUBBLE : (b == bot ? FISHING : TICKLE);
    else
        kind = b == bot ? (roll(m, 2) ? NOTE : UNPLUG) : PLANE;
    if (kind == m->last[0] || kind == m->last[1]) {
        if (m->last[0] != PLANE && m->last[1] != PLANE)
            kind = PLANE;
        else if (m->last[0] != SNACK && m->last[1] != SNACK)
            kind = SNACK;
        else
            return (prank_t){0};
    }
    prank_t p = pair(kind, a, b);
    if (kind == LAUNCHER && b == fox && (eligible & SEAT(alien))) p.cast = eligible;
    p.payback = true;
    return p;
}

prank_t choose_prank(mischief_t *m, int eligible, bool night, bool plane_only) {
    if (__builtin_popcount((unsigned)eligible) < 2) return (prank_t){0};
    if (plane_only) return toss(m, eligible);
    prank_t reply = retaliation(m, eligible);
    if (reply.kind) return reply;
    int a = pick(m, eligible), b = pick(m, eligible ^ SEAT(a));
    int partner = pick(m, eligible & ~SEAT(alien));
    // Weight kinds, not permutations, so a flexible scene doesn't drown
    // out a character's particular habit. Only the eligible cast is drawn.
    prank_t pool[LAUNCHER + 1] = {
        [PLANE] = toss(m, eligible),
        [COFFEE] = pair(COFFEE, bot, fox),
        [FISHING] = pair(FISHING, alien, bot),
        [LASER] = pair(LASER, bot, fox),
        [BUBBLE] = pair(BUBBLE, alien, partner),
        [NOTE] = pair(NOTE, fox, bot),
        [SNACK] = pair(SNACK, a, b),
        [UNPLUG] = pair(UNPLUG, fox, bot),
        [TICKLE] = pair(TICKLE, alien, fox),
        [WAR] = pair(WAR, a, b),
        [BOSS] = pair(BOSS, a, b),
        [RAVE] = pair(RAVE, a, b),
        [COPIER] = pair(COPIER, fox, eligible & SEAT(bot) ? bot : alien),
        [PLOT] = pair(PLOT, a, b),
        [QUIT] = pair(QUIT, fox, fox),
    };
    pool[PLOT].cast = pool[WAR].cast = 7;
    pool[BOSS].cast = pool[RAVE].cast = eligible;
    pool[COPIER].cast |= eligible;
    prank_t choice = {0};
    int total = 0;
    for (gag_t k = PLANE; k < LAUNCHER; k++) {
        if (k == m->last[0] || k == m->last[1] || !can_play(pool[k], eligible, night)) continue;
        int w = k == PLANE ? 22 : k < WAR ? 12 : 3;
        if (k == m->last[2]) w = 1;
        total += w;
        if ((int)roll(m, total) < w) choice = pool[k];
    }
    return choice;
}

static void wronged(mischief_t *m, int victim, int culprit, gag_t cause) {
    // A second offense doesn't reset the wait or stack up extra reprisals.
    grudge_t *g = &m->owes[victim][culprit];
    if (!g->cause) *g = (grudge_t){.cause = cause, .delay = 1 + roll(m, 3)};
}

void remember_prank(mischief_t *m, prank_t p) {
    if (p.rider || p.kind >= GAG_COUNT) return;  // Flying guests and friendly stories have separate casts.
    m->last[2] = m->last[1];
    m->last[1] = m->last[0];
    m->last[0] = p.kind;
    for (int i = 0; i < AI_COUNT; i++)
        for (int j = 0; j < AI_COUNT; j++) {
            grudge_t *g = &m->owes[i][j];
            if (g->cause && ++g->age > 12) *g = (grudge_t){0};
        }
    if (p.kind == PLANE) m->last_plane = 3 * p.from + p.to;
    if (p.payback) {
        m->owes[p.from][p.to] = (grudge_t){0};
        return; // Settled. Revenge cannot create a new debt.
    }
    if (p.kind == PLANE && p.outcome == CATCH) return;
    if ((p.kind >= PLANE && p.kind <= TICKLE) || is_signature(p.kind)) {
        int victim = p.outcome == DUCK ? 3 - p.from - p.to : p.to;
        wronged(m, victim, p.from, p.kind);
    } else if (p.kind == PLOT) {
        wronged(m, p.to, p.from, PLOT);
        wronged(m, p.to, 3 - p.from - p.to, PLOT);
    }
    // The paper war settles its own score on screen. The other group
    // routines, party, walkout and photocopier have no victim.
}
