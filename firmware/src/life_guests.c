// A guest's friendship belongs to the character and one regular. An office
// seat is useful only to locate them on stage, never to address a save.
#include "life.h"
#include <string.h>
#include <ctype.h>

static const friendship_t unmet;
static uint32_t label_key(int provider, const char *name) {
    // The bridge already removes effort suffixes. Match case-insensitively
    // within the provider. Keep only an opaque lookup value on the board.
    uint32_t k = (2166136261u ^ (unsigned)provider) * 16777619u;
    for (const unsigned char *p = (const unsigned char *)name; *p; p++) k = (k ^ (unsigned)tolower(*p)) * 16777619u;
    return k ? k : 1;
}
static int choose_slot(int used) {
    int best = -1, age = -1, fewest = 0;
    for (int k = 0; k < EXTRA_GUESTS; k++) {
        if (used & SEAT(k)) continue;
        if (!life.visitors.model[k]) return k;
        int quiet = 255, days = 0;
        for (int i = 0; i < AI_COUNT; i++) {
            const friendship_t *f = &life.visitors.pair[ROLE_COUNT + k - 1][i];
            if (f->meetings) quiet = LV_MIN(quiet, f->quiet);
            days += f->meetings;
        }
        if (quiet > age || (quiet == age && days < fewest)) {
            best = k;
            age = quiet;
            fewest = days;
        }
    }
    return best;
}
void guest_seats(const state_t *s, int eligible) {
    memset(life.seated, 0, sizeof life.seated);
    memset(life.fallback, 0, sizeof life.fallback);
    memset(life.aliases, 0, sizeof life.aliases);
    int taken = 0;
    uint32_t need[AI_COUNT] = {0};
    // Locate *all* returning characters before lending a slot to a new one.
    for (int i = 0; i < AI_COUNT; i++) {
        const office_seat_t *seat = &s->seats[i];
        if (!seat->route || !*seat->name || !(eligible & SEAT(i))) continue;
        role_t role = avatar_role(seat->name);
        if (role != VISITOR || !strcmp(seat->name, role_name(VISITOR))) {
            life.seated[i] = role;
            continue;
        }
        need[i] = label_key(seat->provider, seat->name);
        for (int k = 0; k < EXTRA_GUESTS; k++)
            if (life.visitors.model[k] == need[i]) {
                taken |= SEAT(k);
                life.seated[i] = ROLE_COUNT + k;
                break;
            }
    }
    for (int i = 0; i < AI_COUNT; i++)
        if (need[i]) {
            int k = life.seated[i] ? life.seated[i] - ROLE_COUNT : choose_slot(taken);
            if (k < 0) continue;
            taken |= SEAT(k);
            life.seated[i] = ROLE_COUNT + k;
            life.fallback[k] = need[i];
            memcpy(life.aliases[k], s->seats[i].name, sizeof life.aliases[k]);
            life.aliases[k][sizeof life.aliases[k] - 1] = 0;
        }
}
const char *guest_name(int g) {
    static const char *const names[EXTRA_GUESTS] = {"Visitor 1", "Visitor 2", "Visitor 3", "Visitor 4"};
    if (g <= 0 || g >= GUEST_LIMIT) return "";
    if (g < ROLE_COUNT) return role_name((role_t)g);
    int k = g - ROLE_COUNT;
    if (life.fallback[k]) return life.aliases[k];
    uint32_t id = life.visitors.model[k];
    if (!id) return "";
    // Recognize the other public family labels from model_name() when
    // the guest is away. No user-supplied text goes in the save.
    static const char *const known[] = {"Luna", "Terra", "Haiku", "Helium", "Hydrogen", "Argon", "Flash Lite"};
    for (size_t j = 0; j < sizeof known / sizeof *known; j++)
        for (int i = 0; i < AI_COUNT; i++)
            if (label_key(i, known[j]) == id) return known[j];
    return names[k];
}
const friendship_t *guest_bond(int g, int crew) {
    if (g <= 0 || g >= GUEST_LIMIT || (unsigned)crew >= AI_COUNT) return &unmet;
    int k = g - ROLE_COUNT;
    if (k >= 0 && life.fallback[k] && life.fallback[k] != life.visitors.model[k]) return &unmet;
    return &life.visitors.pair[g - 1][crew];
}
static friendship_t *encounter(int g, int crew) {
    if (g <= 0 || g >= GUEST_LIMIT || (unsigned)crew >= AI_COUNT) return NULL;
    int k = g - ROLE_COUNT;
    if (k >= 0) {
        if (!life.fallback[k]) return NULL;
        if (life.fallback[k] != life.visitors.model[k]) {
            // A preview or a momentary assignment must never evict anyone.
            life.visitors.model[k] = life.fallback[k];
            memset(life.visitors.pair[g - 1], 0, sizeof life.visitors.pair[0]);
        }
    }
    return &life.visitors.pair[g - 1][crew];
}
// Within a particular guest/crew pair, PILOT is always the guest, even
// when seated. An apology still comes from the right side after a move.
static void note(int g, int crew, bool from_guest, scene_id_t id, int effect, bool plane, bool paid) {
    friendship_t *f = encounter(g, crew);
    if (!f) return;
    friendship_change(f, from_guest ? PILOT : crew, from_guest ? crew : PILOT, id, effect, plane);
    if (paid) f->offender = 0;
}
static void exchange(int a, int b, scene_id_t id, int effect, bool plane, bool paid) {
    if ((unsigned)a >= AI_COUNT || (unsigned)b >= AI_COUNT || a == b) return;
    if (life.seated[a] && (life.signals.regulars & SEAT(b)))
        note(life.seated[a], b, true, id, effect, plane, paid);
    else if (life.seated[b] && (life.signals.regulars & SEAT(a)))
        note(life.seated[b], a, false, id, effect, plane, paid);
    else if ((life.signals.regulars & duo(a, b)) == duo(a, b))
        life_meet(a, b, id, effect, plane);
}
void guest_landed(prank_t p, bool reply) {
    if (life.blocked) return;
    int a = p.from, b = p.to;
    if (p.rider) {
        if (!can_play(p, life.signals.regulars, false)) return;
        for (int i = 0; i < AI_COUNT; i++)
            if (guest_role(life.seated[i]) == p.rider) return;
        if (reply) {
            if (p.outcome & RETURN_MAIL) note(p.rider, b, false, SABOTAGE, -1, true, true);
        } else if (p.visit == SKY_FIVE) {
            note(p.rider, b, true, HANDSHAKE, 2, false, false);
        } else if (p.visit == CUP_TUSSLE) {
            note(p.rider, b, true, CUP_DUEL, -1, false, false);
        } else if (social_visit(p)) {
            bool truce = p.visit == OLIVE_BRANCH;
            note(p.rider, b, true, truce ? PEACE : SHARE, truce ? 4 : 3, false, false);
        } else
            note(p.rider, b, true, SABOTAGE, p.outcome & RETURN_MAIL ? -1 : -3, false, false);
        return;
    }
    if (reply) return;
    if (p.kind == PLANE) {
        if (p.outcome == CATCH)
            exchange(a, b, SHARE, 1, false, false);
        else
            exchange(a, p.outcome == DUCK ? 3 - a - b : b, SABOTAGE, -3, true, p.payback);
    } else if (is_signature(p.kind)) {
        exchange(a, b, SABOTAGE, p.payback ? -1 : -3, false, p.payback);
    } else if (p.kind == PLOT) {
        int c = 3 - a - b;
        exchange(a, c, SCHEME, 2, false, false);
        exchange(a, b, SABOTAGE, -2, true, false);
        exchange(c, b, SABOTAGE, -2, true, false);
    }
}
void guest_commit(moment_t m) {
    int crew = partner_of(m), g = m.guest;
    if (life.blocked || (unsigned)crew >= AI_COUNT || (unsigned)m.guest_seat >= AI_COUNT ||
        !(life.signals.regulars & SEAT(crew)) || life.seated[m.guest_seat] != g)
        return;
    bool giver = m.a == m.guest_seat;
    switch (m.id) {
    case SHARE:
    case CHEER:
    case HANDSHAKE:
    case PEACE:
        note(g, crew, giver, m.id, m.id == PEACE ? 4 : 2, false, false);
        break;
    case RACE:
    case CUP_DUEL:
        note(g, crew, giver, m.id, -1, false, false);
        break;
    case SABOTAGE:
        note(g, crew, !giver, m.id, -2, false, false);
        break;
    case SHIELD: {
        friendship_t *f = encounter(g, crew);
        if (f) {
            f->hits = 0;
            life.dirty = true;
        }
        break;
    }
    default:
        break;
    }
}
