// An album over the stage. Labels and hit areas are reused across chapters.
// The status plates, meters and original desk routes remain live below it.
#include "life.h"
#include "sketch.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

LV_FONT_DECLARE(font_16)
LV_FONT_DECLARE(font_20)
LV_FONT_DECLARE(font_28)
static const struct {
    const char *name;
    scene_id_t first, last;
    unsigned color;
} section[] = {{"Friends & rivals", SHARE, SHIELD, 0xff95bc}, {"Rare events", HEIST, BLACKOUT, GOLD},
               {"Claude", ORIGAMI, TAIL_STASH, 0xffae75},     {"Codex", ROBOT, MEASURE, MINT},
               {"Gemini", SHINY, GRAVITY, 0xc3abff},          {"Kitten", CAT_WALK, CAT_GIFT, 0xffb2cb},
               {"Day & night", ARRIVAL, GHOST, 0xffb874},     {"Weather", RAIN, LEAVES, CYAN},
               {"Work cues", MANY_HANDS, PEEK, 0x93edb7},     {"Window play", KNOCK, BUSTED, 0xff9974}};
enum { CHAPTERS = sizeof section / sizeof *section, LABELS = 24 };
static const char *const names[] = {"Claude", "Codex", "Gemini"};
static const unsigned ink[] = {0xffae75, MINT, 0xc3abff};
static const char *const tabs[] = {"Bonds", "Scenes", "Play guide", "Done"};
static const char *const hints[][2] = {{"Tap a window", "Knock again to get on their nerves."},
                                       {"Hold, then drag", "Move a red dot for Claude to chase."},
                                       {"Drag down", "Drop a snack over an awake desk."},
                                       {"Swipe across", "Send a plane to another desk."},
                                       {"Tap the kitten", "Give it a scratch when it visits."},
                                       {"Tap / hold the clock", "Play a story or meet the guests."}};
static lv_obj_t *layer, *text[LABELS];
static int used;
static void line(int x, int y, int w, const char *s, const lv_font_t *font, unsigned color, lv_text_align_t align) {
    if (used >= LABELS) return;
    lv_obj_t *obj = text[used++];
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_size(obj, w, lv_font_get_line_height(font));
    lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_text_color(obj, lv_color_hex(color), 0);
    lv_obj_set_style_text_align(obj, align, 0);
    lv_label_set_text(obj, s);
}
void album_init(lv_obj_t *parent) {
    layer = lv_obj_create(parent);
    lv_obj_remove_style_all(layer);
    lv_obj_remove_flag(layer, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(layer, 800, 360);
    for (int i = 0; i < LABELS; i++) {
        text[i] = lv_label_create(layer);
        lv_label_set_long_mode(text[i], LV_LABEL_LONG_MODE_DOTS);
        lv_obj_remove_flag(text[i], LV_OBJ_FLAG_CLICKABLE);
    }
    lv_obj_add_flag(layer, LV_OBJ_FLAG_HIDDEN);
}
static int count(void) {
    if (life.panel == COLLECTION) return CHAPTERS;
    return section[life.section].last - section[life.section].first + 1;
}
void album_update(void) {
    if (!life.panel) return;
    used = 0;
    char buf[96];
    for (int i = 0; i < 4; i++) {
        const char *title = i == 1 && life.panel == TITLES ? "< Scenes" : tabs[i];
        line(200 * i + 4, 14, 192, title, &font_20, i == 3 ? GOLD : CREAM, LV_TEXT_ALIGN_CENTER);
    }
    switch (life.panel) {
    case BONDS:
        for (int i = 0; i < 3; i++) {
            const friendship_t *f = &life.memory.pair[i];
            int y = 65 + i * 77;
            snprintf(buf, sizeof buf, "%s + %s", names[i], names[(i + 1) % 3]);
            line(164, y, 256, buf, &font_20, CREAM, LV_TEXT_ALIGN_LEFT);
            snprintf(buf, sizeof buf, "%u good turns   %u pranks", f->kind, f->trouble);
            line(164, y + 32, 275, buf, &font_16, 0xc6bcd7, LV_TEXT_ALIGN_LEFT);
            unsigned color = f->bond >= 2 ? 0xff97ba : f->bond <= -2 ? 0xffbb72 : CYAN;
            line(437, y, 206, life_rank(f), &font_20, color, LV_TEXT_ALIGN_LEFT);
            snprintf(buf, sizeof buf, "%u day%s together", f->meetings, f->meetings == 1 ? "" : "s");
            line(437, y + 32, 206, buf, &font_16, 0xc6bcd7, LV_TEXT_ALIGN_LEFT);
            line(645, y + 15, 129, "Preview >", &font_20, GOLD, LV_TEXT_ALIGN_CENTER);
        }
        {
            int cat = favorite();
            if (cat >= 0)
                snprintf(buf, sizeof buf, "Kitten's favorite  ·  %s", names[cat]);
            else
                strcpy(buf, "Kitten has no favorite yet");
            line(68, 310, 293, buf, &font_16, cat < 0 ? PINK : ink[cat], LV_TEXT_ALIGN_LEFT);
        }
        line(355, 310, 437, "Only unprompted scenes count toward bonds.", &font_16, 0xd8cfe7, LV_TEXT_ALIGN_RIGHT);
        break;
    case GUIDE:
        for (int i = 0; i < 6; i++) {
            line(33, 67 + 43 * i, 242, hints[i][0], &font_20, ink[i % 3], LV_TEXT_ALIGN_LEFT);
            line(280, 67 + 43 * i, 513, hints[i][1], &font_20, CREAM, LV_TEXT_ALIGN_LEFT);
        }
        line(5, 326, 790, "Start in the sky beside the clock. Taps on names, tasks and meters still work.", &font_16,
             GOLD, LV_TEXT_ALIGN_CENTER);
        break;
    default:
        for (int i = 0; i < count(); i++) {
            bool chapters = life.panel == COLLECTION;
            int col = i % 2, row = i / 2, k = chapters ? i : life.section;
            const char *title = chapters ? section[i].name : moments[section[k].first + i].caption;
            snprintf(buf, sizeof buf, "%02d", i + 1);
            line(col * 400 + 28, row * 59 + 74, 42, buf, &font_16, section[k].color, LV_TEXT_ALIGN_CENTER);
            line(col * 400 + 86, row * 59 + 69, 300, title, &font_20, CREAM, LV_TEXT_ALIGN_LEFT);
        }
        break;
    }
    for (int i = used; i < LABELS; i++) lv_obj_add_flag(text[i], LV_OBJ_FLAG_HIDDEN);
}
void album_open(panel_t page) {
    life.panel = page;
    if (!page)
        lv_obj_add_flag(layer, LV_OBJ_FLAG_HIDDEN);
    else {
        lv_obj_remove_flag(layer, LV_OBJ_FLAG_HIDDEN);
        album_update();
    }
}
int album_tap(int x, int y) {
    if (y < 54) {
        static const panel_t pages[] = {BONDS, COLLECTION, GUIDE, HIDDEN};
        album_open(pages[LV_CLAMP(0, x / 200, 3)]);
        return 0;
    }
    if (life.panel == BONDS) {
        int i = (y - 54) / 77;
        if (i >= 3) return 0;
        int b = life.memory.pair[i].bond;
        life.section = 0;
        return b <= -2 ? RACE : b >= 4 ? HANDSHAKE : SHARE;
    }
    if (life.panel == GUIDE) return 0;
    int index = ((y - 54) / 59) * 2 + (x >= 400);
    if (index >= count()) return 0;
    if (life.panel == COLLECTION) {
        life.section = index;
        album_open(TITLES);
        return 0;
    }
    return section[life.section].first + index;
}
int album_next(scene_id_t id) {
    for (int i = 0; i < CHAPTERS; i++)
        if (id >= section[i].first && id <= section[i].last) {
            life.section = i;
            return id == section[i].last ? section[i].first : id + 1;
        }
    return SHARE;
}
static void portrait(int i, int x, int y) {
    avatar_t av = {.who = i, .frame = show.frame + 11 * i, .mood = MOOD_IDLE, .bg = UINT32_MAX};
    const avatar_tile_t *tile = avatar_tile(&av);
    for (int v = 0; v < AV_H; v++)
        for (int u = 0; u < AV_W; u++) {
            unsigned c = tile->data[v][u];
            if (c != UINT32_MAX) paint(x + u, y + v, 1, 1, c);
        }
}
void album_draw(void) {
    if (!life.panel) return;
    paint(0, 0, 400, 180, 0x171429);
    for (int i = 0; i < 4; i++) {
        bool active = (i < 3 && life.panel == i + 1) || (i == 1 && life.panel == TITLES);
        paint(3 + i * 100, 2, 94, 22, active ? 0x644464 : 0x332943);
        if (active) paint(10 + i * 100, 23, 80, 2, GOLD);
    }
    if (life.panel == BONDS) {
        for (int i = 0; i < 3; i++) {
            int y = 28 + 77 * i / 2;
            const friendship_t *f = &life.memory.pair[i];
            paint(4, y, 392, 36, 0x2c2542);
            paint(322, y + 5, 65, 26, 0x493651);
            portrait(i, 9, y + 4);
            portrait((i + 1) % 3, 46, y + 4);
            int x = 42;
            if (f->bond > 0) {
                paint(x - 5, y + 10, 4, 3, PINK);
                paint(x + 1, y + 10, 4, 3, PINK);
                for (int k = 0; k < 5; k++) paint(x - 5 + k, y + 13 + k, 10 - 2 * k, 1, PINK);
            } else if (f->bond < 0) {
                stroke(x + 2, y + 8, x - 2, y + 14, 3, GOLD);
                stroke(x - 2, y + 14, x + 2, y + 14, 3, GOLD);
                stroke(x + 2, y + 14, x - 2, y + 20, 3, GOLD);
            } else
                for (int k = -1; k <= 1; k++) paint(x - 1 + k * 4, y + 15, 2, 2, 0xd2c8e4);
            for (int k = 0; k < 6; k++)
                paint(23 + k * 6, y + 32, 5, 2, k * 2 < abs(f->bond) ? (f->bond > 0 ? PINK : GOLD) : 0x524663);
        }
        // Tiny cream paw print at the bottom of the album.
        for (int i = -1; i <= 1; i++) disc(17 + 6 * i, 155 + 2 * abs(i), 2, PINK);
        disc(17, 164, 5, PINK);
    } else if (life.panel == GUIDE) {
        for (int i = 0; i < 6; i++) paint(8, 51 + 43 * i / 2, 384, 1, 0x443752);
    } else {
        for (int i = 0; i < count(); i++) {
            int x = (i % 2) * 200 + 4, y = 28 + (i / 2) * 59 / 2;
            int k = life.panel == COLLECTION ? i : life.section;
            paint(x, y, 192, 27, 0x302840);
            paint(x + 4, y + 3, 31, 21, 0x211e36);
            paint(x + 1, y, 2, 27, section[k].color);
            stroke(x + 180, y + 10, x + 184, y + 14, 2, section[k].color);
            stroke(x + 184, y + 14, x + 180, y + 18, 2, section[k].color);
        }
    }
    paint(0, 178, 400, 2, 0xde946b);
}
