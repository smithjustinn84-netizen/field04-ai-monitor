// The only persistent state owned by Office Life. One small, versioned NVS
// value. Never erase an existing namespace, even after a read/write failure.
#include "life.h"
#include <string.h>
#include <stdlib.h>
#ifdef ESP_PLATFORM
#include <nvs.h>
#endif

typedef struct {
    uint32_t version;
    scrapbook_t data;
    uint32_t check;
} save_t;

static uint32_t checksum(const save_t *s) {
    // Accidental-corruption check, over the schema and counters only.
    uint32_t h = 2166136261u;
    const unsigned char *p = (const unsigned char *)s;
    for (size_t i = 0; i < offsetof(save_t, check); ++i) h = (h ^ p[i]) * 16777619u;
    return h;
}
#ifdef ESP_PLATFORM
static bool store(save_t *s, bool write) {
    nvs_handle_t handle;
    if (nvs_open("office_life", write ? NVS_READWRITE : NVS_READONLY, &handle) != ESP_OK) return false;
    size_t count = sizeof *s;
    bool ok = write ? nvs_set_blob(handle, "album", s, count) == ESP_OK && nvs_commit(handle) == ESP_OK
                    : nvs_get_blob(handle, "album", s, &count) == ESP_OK && count == sizeof *s;
    nvs_close(handle);
    return ok;
}
#else
static save_t slot;
static int writes;
static bool store(save_t *s, bool write) {
    if (write) {
        slot = *s;
        writes++;
    } else
        *s = slot;
    return true;
}
void life_test_storage(bool corrupt) {
    if (corrupt)
        slot.check ^= 1;
    else {
        slot = (save_t){0};
        writes = 0;
    }
}
int life_writes(void) { return writes; }
#endif

void life_load(void) {
    save_t s = {0};
    if (store(&s, false) && s.version == 1 && s.check == checksum(&s)) {
        life.memory = s.data;
        life.saved = true;
        life.saved_at = lv_tick_get();
    }
}
void life_checkpoint(uint32_t now) {
    // Save the first memory, then coalesce even hours of animation into
    // at most two small writes per hour. Bound the retry rate on failure too.
    if (!life.dirty || (life.saved && now - life.saved_at < 1800000u)) return;
    save_t s = {.version = 1, .data = life.memory};
    s.check = checksum(&s);
    life.saved_at = now;
    life.saved = true;
    if (store(&s, true)) life.dirty = false;
}
static uint8_t minus(int n, int d) { return n > d ? n - d : 0; }
static int day_number(const char *date) {
    // Existing bridge format "Wednesday 30 December". No extra wire fields,
    // no Internet clock, and no advancing days from frame count or re-entry.
    static const char *const months[] = {"January", "February", "March",     "April",   "May",      "June",
                                         "July",    "August",   "September", "October", "November", "December"};
    static const int length[] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const char *p = strchr(date, ' ');
    if (!p) return 0;
    char *end;
    long d = strtol(p + 1, &end, 10);
    if (d < 1 || d > 31 || *end != ' ') return 0;
    int total = 0;
    for (int i = 0; i < 12; i++) {
        if (!strcmp(end + 1, months[i])) return d <= length[i] ? total + (int)d : 0;
        total += length[i];
    }
    return 0;
}
void life_calendar(const char *date) {
    scrapbook_t *m = &life.memory;
    int today = day_number(date);
    if (!today || today == m->date) return;
    if (m->date) {
        int delta = (today - m->date + 366) % 366;
        // A timezone correction or a stale sample mustn't grant another day.
        if (delta >= 364) return;
        for (int i = 0; i < 3; i++) {
            friendship_t *f = &m->pair[i];
            int decay = LV_MIN(12, delta - (f->quiet == 0));
            f->bond = f->bond < 0 ? -minus(-f->bond, decay) : minus(f->bond, decay);
            f->morning = f->bond;
            f->balance = 0;
            f->cheers = 0;
            f->quiet = LV_MIN(255, f->quiet + delta);
            f->hits = minus(f->hits, delta - 1);
            if (f->quiet >= 3) f->offender = 0;
            m->affection[i] = minus(m->affection[i], delta);
        }
        m->stories = 0;
        for (int k = 0; k < EVIDENCE_COUNT; k++) m->evidence[k] = minus(m->evidence[k], delta);
        life.dirty = true;
    }
    m->date = today;
}
const char *life_rank(const friendship_t *f) {
    if (!f->meetings) return "New colleagues";
    if (f->meetings >= 3 && abs(f->bond) >= 9) return f->bond > 0 ? "Best friends" : "Archrivals";
    if (f->meetings >= 2 && abs(f->bond) >= 4) return f->bond > 0 ? "Friends" : "Rivals";
    return f->bond >= 2 ? "Warming up" : f->bond <= -2 ? "Sparring" : "Colleagues";
}
int favorite(void) {
    int best = 0, who = -1;
    for (int i = 0; i < 3; i++) {
        int n = life.memory.affection[i];
        if (n > best) {
            best = n;
            who = i;
        } else if (n == best)
            who = -1;
    }
    return who;
}
static void trace(trace_t k, int days) {
    life.dirty |= life.memory.evidence[k] != days;
    life.memory.evidence[k] = days;
}
static void photo(int mask, int days) {
    life.dirty |= life.memory.photo != mask;
    life.memory.photo = mask;
    trace(SNAPSHOT, days);
}
static void affection(int i, int n) {
    if (life.memory.affection[i] >= 18) {
        // Leave headroom for another attentive friend to take the lead.
        for (int j = 0; j < 3; j++) life.memory.affection[j] /= 2;
    }
    life.memory.affection[i] += n;
    life.dirty = true;
}
void life_meet(int a, int b, scene_id_t id, int effect, bool plane) {
    if (a == b || (unsigned)a >= 3 || (unsigned)b >= 3) return;
    friendship_t *f = bond(a, b);
    if ((!f->meetings || f->quiet) && f->meetings < 255) f->meetings++;
    f->quiet = 0;
    // A pair can cool off or reconcile immediately, but close friendships
    // and bitter rivalries need repeated encounters on different dates.
    int cap = f->meetings == 1 ? 3 : f->meetings == 2 ? 8 : 12;
    // A single busy afternoon can't undo a week of friendship. Even
    // after today's score hits its cap, there's room to make amends.
    // Racing can build mutual respect once the actual grievance has
    // been settled. Familiar behaviour carries less weight at the extremes.
    if ((id == RACE || id == CUP_DUEL) && f->bond < 0 && !f->offender) effect = 1;
    if (f->bond >= 4 && effect > 1 && id != PEACE) effect = 1;
    if (f->bond <= -4 && effect < -1) effect = -1;
    f->balance = LV_CLAMP(-16, f->balance + effect, 16);
    int shift = LV_MIN(5, (abs(f->balance) + 1) / 2);
    f->bond = LV_CLAMP(-cap, f->morning + (f->balance < 0 ? -shift : shift), cap);
    if (effect < 0) {
        if (f->trouble < UINT16_MAX) f->trouble++;
        if (id != RACE && id != CUP_DUEL) f->offender = a + 1;
        if (plane && b == AI_CODEX) f->hits = LV_MIN(5, f->hits + 1);
    } else {
        if (f->kind < UINT16_MAX) f->kind++;
        if (id == PEACE || id == HANDSHAKE) {
            f->offender = 0;
            f->hits = 0;
        }
    }
    life.dirty = true;
}
int life_impact(prank_t p) {
    // The last plane makes its mark long after the first hit. Clock
    // stories have no prank impact, but the kitten and coffee do arrive.
    if (p.kind == WAR) return PLANE_STICKS;
    if (p.kind == COFFEE_TRUCE || p.kind == KEYBOARD_CAT) return 47;
    return prank_impact(p);
}
void life_landed(prank_t p, bool natural) {
    if (!natural || p.rider || p.kind == QUIET || (p.cast & ~life.signals.regulars)) return;
    int a = p.from, b = p.to;
    if (p.kind == WAR) {
        life.dirty |= life.memory.last_pilot != b;
        life.memory.last_pilot = b;
        trace(CEILING, 3);
    } else if (p.kind == RAVE)
        photo(p.cast, 5);
    else if (p.kind == COPIER)
        trace(SKETCH, 3);
    else if (p.kind == QUIT)
        trace(MESS, 2);
    else if (p.kind == KEYBOARD_CAT) {
        // Fixed casts get one credit per date so the automatically
        // repeated clock stories can't decide every relationship.
        if (!(life.memory.stories & 1) && !life.memory.affection[AI_CODEX]) affection(AI_CODEX, 1);
        life.memory.stories |= 1;
        trace(PAWS, 2);
    } else if (p.kind == COFFEE_TRUCE) {
        if (!(life.memory.stories & 2)) life_meet(AI_CODEX, AI_CLAUDE, SHARE, 2, false);
        life.memory.stories |= 2;
    } else if (p.kind == PLOT) {
        int partner = 3 - a - b;
        life_meet(a, partner, SCHEME, 2, false);
        life_meet(a, b, SABOTAGE, -2, true);
        life_meet(partner, b, SABOTAGE, -2, true);
    } else if (p.kind == PLANE && p.outcome == CATCH) {
        life_meet(a, b, SHARE, 1, false);
    } else if ((p.kind >= PLANE && p.kind <= TICKLE) || p.kind == LAUNCHER) {
        int victim = p.outcome == DUCK ? 3 - a - b : b;
        life_meet(a, victim, SABOTAGE, p.payback ? -1 : -3, p.kind == PLANE || p.kind == LAUNCHER);
        if (p.payback) bond(a, victim)->offender = 0;
        if (p.kind == LAUNCHER) trace(MESS, 2);
    }
}
void life_commit(moment_t m) {
    if (m.preview || !m.natural) return;
    int a = m.a, b = m.b;
    switch (m.id) {
    case SHARE:
    case HANDSHAKE:
    case CHEER:
    case LUNCH:
    case PEACE:
        life_meet(a, b, m.id, m.id == PEACE ? 4 : 2, false);
        if (m.id == CHEER) photo(m.mask, 4);
        break;
    case SABOTAGE:
        // The thrower is a. It is b who sneaks out the scissors.
        life_meet(b, a, m.id, -2, false);
        break;
    case CUP_DUEL:
    case RACE:
    case FRIES:
        life_meet(a, b, m.id, -1, false);
        break;
    case SCHEME:
        life_meet(a, b, m.id, 2, false);
        life_meet(a, 3 - a - b, m.id, -1, true);
        life_meet(b, 3 - a - b, m.id, -1, true);
        break;
    case JOIN_IN:
        life_meet(a, b, m.id, 1, false);
        life_meet(3 - a - b, b, m.id, 2, false);
        break;
    case SHIELD:
        bond(a, b)->hits = 0;
        life.dirty = true;
        break;
    case WIN_STREAK:
        for (int i = 0; i < 3; i++)
            if (i != a && (m.mask & SEAT(i))) {
                friendship_t *f = bond(i, a);
                if (f->cheers < 2) {
                    f->cheers++;
                    life_meet(i, a, m.id, 1, false);
                }
            }
        photo(m.mask, 4);
        break;
    case CAT_WALK:
    case CAT_NAP:
    case CAT_CUP:
    case CAT_STAR:
    case CAT_COG:
    case CAT_CHAIR:
    case CAT_GIFT:
        if (m.id != CAT_CUP) affection(a, m.id == CAT_NAP ? 3 : m.id == CAT_WALK || m.id == CAT_GIFT ? 2 : 1);
        trace(PAWS, 2);
        break;
    case ORIGAMI:
        trace(MESS, 2);
        break;
    case DOODLE:
        trace(SKETCH, 5);
        break;
    case ROBOT:
    case KEYBOARD:
        trace(WORKBENCH, 3);
        break;
    case HEIST:
    case KIDS:
    case MUGS:
    case PAPER_NAP:
        trace(MESS, 2);
        break;
    case GAMES:
    case STARE:
        photo(m.mask, 5);
        break;
    case SUNSET:
    case ALIGN:
        trace(PAWS, 0);
        trace(MESS, 0);
        trace(CEILING, 0);
        break;
    default:
        break;
    }
}
