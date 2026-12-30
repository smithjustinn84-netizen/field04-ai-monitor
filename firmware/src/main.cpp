// FIELD-04 AI center for the Waveshare ESP32-S3-Touch-LCD-4.3B.
// Data comes from the Mac bridge as one JSON object per line, over USB or Bluetooth; every line is acknowledged.
#include <Arduino.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <esp_heap_caps.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_rgb.h>
#include "ota.h"
#include "radio.h"
#include "ui.h"
#include "office.h"
#include "bulletin.h"
#include "wireless.h"

#define FW "field04-ai 1.18"
static const int W = 800, HGT = 480;
static esp_lcd_panel_handle_t panel;
static uint16_t *fb[2];
static SemaphoreHandle_t vsync, txLock, stLock;
static state_t shared;
static volatile bool fresh, wantShot;
static volatile int wantPage = -1, wantPlay, wantDesk = -2;
static volatile uint32_t lastRx;
static char toastMsg[64]; static bool toastOk; static volatile bool toastNew;
static bool lit = true, manualSleep = false;
static volatile int dim = 100; static uint32_t touched;   // night brightness; a touch gives full brightness for a while
static volatile bool dark;   // the display is off for an update

// ---- CH422G control lines: bit1 touch reset, bit2 backlight, bit3 LCD reset, bit4 SD select.
// Bit5 stays 0: the previous firmware did the same, and it keeps the USB link routed.
static void lines(uint8_t v) { Wire.beginTransmission(0x38); Wire.write(v); Wire.endTransmission(); }
static void backlight(bool on) { if (on != lit) { lit = on; lines(on ? 0x1E : 0x1A); } }

static volatile bool viaRadio;   // where the Mac's last message came from
static void say(const char *s) {
    if (viaRadio) { radio_send(s); return; }
    xSemaphoreTake(txLock, portMAX_DELAY);
    Serial.println(s);
    xSemaphoreGive(txLock);
}

// ---- touch (GT911) ----
static uint8_t gt = 0;
static bool gtRead(uint16_t reg, uint8_t *b, int n) {
    Wire.beginTransmission(gt); Wire.write(reg >> 8); Wire.write(reg & 255);
    if (Wire.endTransmission(false)) return false;
    if (Wire.requestFrom((int)gt, n) != n) return false;
    for (int i = 0; i < n; i++) b[i] = Wire.read();
    return true;
}
static void touchInit() {
    pinMode(4, OUTPUT); digitalWrite(4, LOW);   // low during reset selects address 0x5D
    lines(0x18); delay(20); lines(0x1A); delay(60);
    pinMode(4, INPUT); delay(60);
    for (uint8_t a : {0x5D, 0x14}) { Wire.beginTransmission(a); if (!Wire.endTransmission()) { gt = a; break; } }
}
static void touchRead(lv_indev_t *, lv_indev_data_t *d) {
    static int x, y; static bool down, swallow; static uint32_t seen;
    uint8_t st, p[4];
    if (gt && gtRead(0x814E, &st, 1) && (st & 0x80)) {
        if ((st & 15) && gtRead(0x8150, p, 4)) { x = p[0] | p[1] << 8; y = p[2] | p[3] << 8; down = true; seen = millis(); }
        else down = false;
        Wire.beginTransmission(gt); Wire.write(0x81); Wire.write(0x4E); Wire.write(0); Wire.endTransmission();
    } else if (down && millis() - seen > 200) down = false;
    if (down && !lit) { manualSleep = false; backlight(true); swallow = true; lastRx = millis(); }  // first touch only wakes the screen
    if (down) touched = millis() | 1;
    if (!down) swallow = false;
    d->point.x = constrain(x, 0, W - 1); d->point.y = constrain(y, 0, HGT - 1);
    d->state = down && !swallow ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

// ---- display ----
static bool IRAM_ATTR onVsync(esp_lcd_panel_handle_t, const esp_lcd_rgb_panel_event_data_t *, void *) {
    BaseType_t hp = pdFALSE; xSemaphoreGiveFromISR(vsync, &hp); return hp == pdTRUE;
}
static void flush(lv_display_t *d, const lv_area_t *, uint8_t *px) {
    if (lv_display_flush_is_last(d)) {
        esp_lcd_panel_draw_bitmap(panel, 0, 0, W, HGT, px);   // swaps to this full frame at the next refresh
        xSemaphoreTake(vsync, 0); xSemaphoreTake(vsync, pdMS_TO_TICKS(60));
    }
    lv_display_flush_ready(d);
}
static bool displayInit() {
    esp_lcd_rgb_panel_config_t c = {};
    c.clk_src = LCD_CLK_SRC_DEFAULT;
    c.timings.pclk_hz = 16000000; c.timings.h_res = W; c.timings.v_res = HGT;
    c.timings.hsync_pulse_width = 4; c.timings.hsync_back_porch = 8; c.timings.hsync_front_porch = 8;
    c.timings.vsync_pulse_width = 4; c.timings.vsync_back_porch = 8; c.timings.vsync_front_porch = 8;
    c.timings.flags.pclk_active_neg = 1;
    c.data_width = 16;
    c.in_color_format = LCD_COLOR_FMT_RGB565; c.out_color_format = LCD_COLOR_FMT_RGB565;
    c.num_fbs = 2; c.bounce_buffer_size_px = W * 10; c.dma_burst_size = 64;
    c.hsync_gpio_num = GPIO_NUM_46; c.vsync_gpio_num = GPIO_NUM_3; c.de_gpio_num = GPIO_NUM_5; c.pclk_gpio_num = GPIO_NUM_7;
    c.disp_gpio_num = GPIO_NUM_NC;
    static const int pins[16] = {14, 38, 18, 17, 10, 39, 0, 45, 48, 47, 21, 1, 2, 42, 41, 40};
    for (auto &g : c.data_gpio_nums) g = GPIO_NUM_NC;
    for (int i = 0; i < 16; i++) c.data_gpio_nums[i] = (gpio_num_t)pins[i];
    c.flags.fb_in_psram = 1;
    if (esp_lcd_new_rgb_panel(&c, &panel) != ESP_OK) return false;
    esp_lcd_rgb_panel_event_callbacks_t cb = {}; cb.on_vsync = onVsync;
    esp_lcd_rgb_panel_register_event_callbacks(panel, &cb, nullptr);
    return esp_lcd_panel_reset(panel) == ESP_OK && esp_lcd_panel_init(panel) == ESP_OK &&
           esp_lcd_rgb_panel_get_frame_buffer(panel, 2, (void **)&fb[0], (void **)&fb[1]) == ESP_OK;
}

// ---- incoming data ----
template <size_t N> static void str(char (&dst)[N], JsonVariantConst v) { strlcpy(dst, v | "", N); }
static bool seating(state_t &s, JsonArrayConst seats) {
    if (!s.browse || seats.size() < 2 || seats.size() > AI_COUNT) return false;
    int owner = -1;
    for (JsonVariantConst row : seats) {
        int i = row["i"] | -1, a = row["a"] | -1;
        // In a three-seat office there can be only one lending provider.
        if (i < 0 || i >= AI_COUNT || a < 0 || a >= AI_COUNT || (owner >= 0 && a != owner)) return false;
        if (s.seats[i].route || s.ai[a].off ||
            (s.ai[a].mood != MOOD_WORKING && s.ai[a].mood != MOOD_WAITING)) return false;
        if (i != a && !s.ai[i].off && s.ai[i].mood != MOOD_ASLEEP) return false;
        owner = a;
        office_seat_t &d = s.seats[i];
        d.route = row["r"] | 0; d.provider = a; d.mood = row["m"] | -1;
        d.ctx_k = row["c"] | -1; d.win_k = row["w"] | -1;
        str(d.name, row["n"]); str(d.status, row["s"]);
        if (d.route <= 0 || (!d.name[0] && a != i) || !d.status[0] ||
            (d.mood != MOOD_WORKING && d.mood != MOOD_WAITING)) return false;
        for (int j = 0; j < AI_COUNT; j++)
            if (j != i && s.seats[j].route == d.route) return false;
    }
    return owner >= 0 && s.seats[owner].route;
}
static void apply(JsonDocument &j) {
    static state_t s;
    str(s.time, j["time"]); str(s.date, j["date"]);
    for (int i = 0; i < AI_COUNT; i++) {
        JsonVariantConst a = j["ai"][i]; ai_t &o = s.ai[i];
        o.mood = a["m"] | 0; o.ctx_k = a["c"] | -1; o.win_k = a["w"] | -1; o.h5 = a["h5"] | -1; o.wk = a["wk"] | -1;
        o.h5f = a["h5f"] | 0; o.wkf = a["wkf"] | 0;
        str(o.status, a["s"]); str(o.model, a["md"]); str(o.h5r, a["h5r"]); str(o.wkr, a["wkr"]); str(o.note, a["n"]); o.off = a["off"] | 0;
    }
    s.n_ses = 0;
    for (JsonVariantConst r : j["ses"].as<JsonArrayConst>()) {
        if (s.n_ses >= MAX_SES) break;
        ses_t &o = s.ses[s.n_ses++];
        o.key = r["key"] | 0;
        o.ai = constrain((int)(r["a"] | 0), 0, AI_COUNT - 1); o.mood = r["m"] | 0; o.pct = r["p"] | -1; o.ctx_k = r["c"] | -1;
        str(o.title, r["t"]); str(o.sub, r["u"]); str(o.age, r["g"]);
    }
    JsonVariantConst m = j["mac"];
    s.cpu = m["cpu"] | 0; s.ram = m["ram"] | 0; s.dsk = m["dsk"] | 0; s.bat = m["bat"] | 0; s.ac = m["ac"] | 0; s.up = m["up"] | 0; s.dn = m["dn"] | 0;
    str(s.ramtxt, m["rt"]);
    s.n_top = 0;
    for (JsonVariantConst t : m["top"].as<JsonArrayConst>()) { if (s.n_top >= MAX_TOP) break; str(s.top[s.n_top].name, t[0]); s.top[s.n_top++].cpu = t[1] | 0; }
    JsonVariantConst c = j["ctl"];
    s.vol = c["vol"] | 0; s.mut = c["mut"] | 0; s.mic = c["mic"] | 0; s.mm = c["mm"] | 0; s.bri = c["bri"] | -1; s.caf = c["caf"] | 0; s.mp = c["mp"] | 0;
    str(s.mt, c["mt"]); str(s.ma, c["ma"]);
    s.pc = j["pc"] | 0;
    dim = constrain((int)(j["dim"] | 100), 0, 100);
    JsonVariantConst l = j["al"];
    s.al_id = l["id"] | 0; s.al_ai = constrain((int)(l["a"] | 0), 0, AI_COUNT - 1); s.al_ask = l["k"] | 0; str(s.al_title, l["t"]);
    s.browse = (j["browse"] | 0) == 1;
    memset(s.seats, 0, sizeof s.seats);
    if (j["seats"].is<JsonArray>() && !seating(s, j["seats"].as<JsonArrayConst>()))
        memset(s.seats, 0, sizeof s.seats);  // Ignore an incomplete or stale split as a unit.
    s.work = s.browse && j["wins"].as<JsonArrayConst>().size() == AI_COUNT;
    s.plus = s.work && j["styles"].as<JsonArrayConst>().size() == AI_COUNT;
    s.due = constrain((int)(j["due"] | 0), 0, 262144);
    s.season = constrain((int)(j["season"] | 0), 0, 3);
    s.weather = constrain((int)(j["weather"] | 0), 0, 4);
    for (int i = 0; i < AI_COUNT; i++) s.styles[i] = constrain((int)(j["styles"][i] | 0), 0, 6);
    JsonVariantConst gh = j["gh"];
    build_t &build = s.build;
    build.status = constrain((int)(gh["s"] | 0), 0, (int)GH_EMPTY);
    build.key = gh["key"] | 0;
    build.number = gh["n"] | 0;
    build.done = gh["done"] | 0;
    build.total = gh["total"] | 0;
    str(build.repo, gh["repo"]);
    str(build.branch, gh["branch"]);
    str(build.sha, gh["sha"]);
    str(build.flow, gh["flow"]);
    str(build.job, gh["job"]);
    // An open list reserves the bytes normally used for the paper.
    if (j["paper"].is<JsonArray>() || !s.plus)
        for (int day = 0; day < 2; day++) {
            JsonVariantConst row = j["paper"][day];
            paper_t &paper = s.paper[day];
            str(paper.date, row["date"]);
            paper.pranks = row["jokes"] | 0;
            for (int i = 0; i < AI_COUNT; i++) {
                paper.wins[i] = row["wins"][i] | 0;
                paper.awards[i] = row["aw"][i] | 0;
            }
            for (int i = 0; i < 2; i++) {
                str(paper.project[i], row["top"][i][0]);
                paper.turns[i] = row["top"][i][1] | 0;
            }
        }
    s.unread = constrain((int)(j["unread"] | 0), 0, 64);
    for (int i = 0; i < AI_COUNT; i++) s.wins[i] = j["wins"][i] | 0;
    memset(s.tasks, 0, sizeof s.tasks);
    if (s.work) for (JsonVariantConst item : j["tasks"].as<JsonArrayConst>()) {
        int i = item["i"] | -1;
        if (i < 0 || i >= AI_COUNT) continue;
        int provider = s.seats[i].route ? s.seats[i].provider : i;
        if (provider != (item["a"] | -1) || s.ai[provider].off) continue;
        task_t &task = s.tasks[i];
        task.key = item["key"] | 0;
        task.op = constrain((int)(item["op"] | 0), 0, (int)OP_FAILED);
        str(task.project, item["p"]); str(task.title, item["t"]); str(task.elapsed, item["g"]);
    }
    JsonVariantConst view = j["view"];
    thread_page_t &v = s.view;
    v.token = view["id"] | 0; v.agent = view["a"] | -1; v.tab = view["tab"] | -1;
    v.page = constrain((int)(view["p"] | 0), 0, 65535);
    v.active = constrain((int)(view["active"] | 0), 0, 262144);
    v.recent = constrain((int)(view["recent"] | 0), 0, 262144);
    v.projects = constrain((int)(view["projects"] | 0), 0, 262144);
    v.through = view["through"] | 0;
    v.count = 0;
    for (JsonVariantConst r : view["rows"].as<JsonArrayConst>()) {
        if (v.count >= THREAD_ROWS) break;
        thread_row_t &row = v.rows[v.count++];
        row.key = r["key"] | 0;
        row.reason = constrain((int)(r["reason"] | 0), 0, (int)DUE_LIMIT);
        row.agent = constrain((int)(r["a"] | 0), 0, AI_COUNT - 1);
        row.unread = (r["new"] | 0) == 1;
        row.exact = (r["exact"] | 0) == 1;
        row.mood = constrain((int)(r["m"] | 0), 0, (int)MOOD_FINISHED);
        str(row.project, r["p"]); str(row.title, r["t"]); str(row.source, r["src"]); str(row.age, r["g"]);
    }
    xSemaphoreTake(stLock, portMAX_DELAY);
    shared = s; fresh = true;
    if (j["toast"].is<const char *>()) { str(toastMsg, j["toast"]); toastOk = j["ok"] | true; toastNew = true; }
    xSemaphoreGive(stLock);
}
void ota_prepare() {   // loop() shows the notice and turns the display off
    for (int i = 0; i < 100 && !dark; i++) vTaskDelay(pdMS_TO_TICKS(50));
}
static void restart() { delay(300); ESP.restart(); }   // the pause lets the last reply reach the Mac
static void handle(char *line, size_t n, bool over, bool radio) {   // one message from the Mac
    char b[200];
    JsonDocument j;
    DeserializationError e = over ? DeserializationError(DeserializationError::NoMemory) : deserializeJson(j, line, n);
    viaRadio = radio;
    if (e) { snprintf(b, sizeof b, "{\"evt\":\"bad\",\"why\":\"%s\"}", e.c_str()); say(b); return; }
    if (radio && !wl_allowed(j)) { say("{\"evt\":\"bad\",\"why\":\"only over USB\"}"); return; }
    lastRx = millis();
    ota_confirm();   // the display started and the Mac can reach us, so this program works
    if (j["ota"].is<const char *>()) { bool again = ota_message(j, b, sizeof b); say(b); if (again) restart(); return; }
    if (j["key"].is<const char *>()) {
        bool ok = radio_set_key(j["key"]);
        say(ok ? "{\"evt\":\"key\",\"ok\":true}" : "{\"evt\":\"key\",\"ok\":false}");
        if (ok) restart();   // Bluetooth starts, or stays off, from a clean state
        return;
    }
    if (j["shot"] | false) wantShot = true;
    if (j["page"].is<int>()) wantPage = constrain(j["page"].as<int>(), 0, radio ? OFFICE_PAGE : DAILY_PAGE);
    // USB screen checks use the same handler as a tap. -1 returns to the source page.
    if (!radio && j["officeDesk"].is<int>()) {
        int who = j["officeDesk"];
        if (who >= -1 && who < AI_COUNT) wantDesk = who;
    }
    // USB screen checks exercise the same controls, including clock tap/hold.
    if (!radio && j["officePlay"].is<const char *>()) {
        const char *play = j["officePlay"];
        if (!strcmp(play, "prank")) wantPlay = 1;
        if (!strcmp(play, "plane")) wantPlay = 2;
        if (!strcmp(play, "story")) wantPlay = 3;
        if (!strcmp(play, "cast")) wantPlay = 4;
        if (!strcmp(play, "visit")) wantPlay = 5;
        if (!strcmp(play, "motion1")) wantPlay = -1;
        if (!strcmp(play, "motion2")) wantPlay = -2;
        if (!strcmp(play, "life")) wantPlay = 6;
    }
    if (!radio && j["officeScene"].is<int>()) {
        int scene = j["officeScene"];
        if (scene > 0 && scene < 128) wantPlay = 6 + scene;
    }
    if (j["ai"].is<JsonArray>()) apply(j);
    snprintf(b, sizeof b, "{\"evt\":\"ack\",\"q\":%ld,\"fw\":\"%s\",\"ota\":1,\"bt\":\"%s\",\"free\":%lu}", (long)(j["q"] | -1L), FW, radio_id(),
             (unsigned long)heap_caps_get_free_size(MALLOC_CAP_INTERNAL)); say(b);
}
static void rxTask(void *) {
    static char line[8192], *air = (char *)malloc(8192); size_t n = 0; bool over = false; uint32_t hello = 0, cable = 0; char b[160];
    for (;;) {
        int got = 0;
        while (Serial.available()) {
            int ch = Serial.read(); got++;
            if (ch < 0) break;
            if (ch != '\n') { if (n < sizeof line - 1) line[n++] = ch; else over = true; continue; }
            line[n] = 0;
            cable = millis() | 1;
            handle(line, n, over, false);
            n = 0; over = false;
        }
        if (cable && (int32_t)(millis() - cable) > 5000) cable = 0;
        radio_hold(cable);
        if (air && radio_read(air, 8192)) { got++; if (!cable) handle(air, strlen(air), false, true); }
        if (ota_stalled()) restart();
        if (millis() - hello > 2000 && (!lastRx || millis() - lastRx > 3000)) {  // only when nobody is talking to us
            hello = millis(); viaRadio = false;
            snprintf(b, sizeof b, "{\"evt\":\"hello\",\"fw\":\"%s\",\"touch\":%d,\"up\":%lu,\"free\":%lu}", FW, gt, (unsigned long)millis() / 1000,
                     (unsigned long)heap_caps_get_free_size(MALLOC_CAP_INTERNAL)); say(b);
        }
        if (!got) vTaskDelay(pdMS_TO_TICKS(4));
    }
}
static void sendShot() {   // the exact pixels on the panel, for checking from the Mac
    lv_display_t *d = lv_display_get_default();
    const uint8_t *p = (const uint8_t *)lv_display_get_buf_active(d)->data;
    p = p == (uint8_t *)fb[0] ? (uint8_t *)fb[1] : (uint8_t *)fb[0];   // the one being shown
    xSemaphoreTake(txLock, portMAX_DELAY);
    Serial.setTxTimeoutMs(1000);
    if (office_visible())
        Serial.printf("{\"evt\":\"shot\",\"bytes\":%d,\"officeFrame\":%lu,\"throwStep\":%d,\"action\":\"%s\"}\n",
                      W * HGT * 2, (unsigned long)office_frame(), office_throw_step(), office_action());
    else Serial.printf("{\"evt\":\"shot\",\"bytes\":%d}\n", W * HGT * 2);
    for (int i = 0; i < W * HGT * 2; i += 2048) Serial.write(p + i, 2048);
    Serial.println();
    Serial.setTxTimeoutMs(20);
    xSemaphoreGive(txLock);
}

void setup() {
    Serial.setRxBufferSize(16384); Serial.setTxBufferSize(4096);
    Serial.begin(115200); Serial.setTxTimeoutMs(20);
    vsync = xSemaphoreCreateBinary(); txLock = xSemaphoreCreateMutex(); stLock = xSemaphoreCreateMutex();
    Wire.begin(8, 9, 400000);
    Wire.beginTransmission(0x24); Wire.write(0x01); Wire.endTransmission();   // control lines are outputs
    lines(0x12); delay(10); lines(0x1A); delay(50);                            // reset the LCD, light still off
    touchInit();
    if (!displayInit()) for (;;) { ota_reject(); say("{\"evt\":\"error\",\"why\":\"display init failed\"}"); delay(2000); }
    if (heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) < LV_MEM_SIZE)
        for (;;) { ota_reject(); say("{\"evt\":\"error\",\"why\":\"no room for UI\"}"); delay(2000); }
    lv_init();
    lv_tick_set_cb([]() -> uint32_t { return millis(); });
    lv_display_t *d = lv_display_create(W, HGT);
    lv_display_set_flush_cb(d, flush);
    lv_display_set_buffers(d, fb[1], fb[0], W * HGT * 2, LV_DISPLAY_RENDER_MODE_DIRECT);
    lv_indev_t *in = lv_indev_create(); lv_indev_set_type(in, LV_INDEV_TYPE_POINTER); lv_indev_set_read_cb(in, touchRead);
    ui_init([](const char *s) { say(s); });
    ui_set_sleep_cb([]() { manualSleep = true; backlight(false); });
    lv_refr_now(d);
    lit = false; backlight(true);
    radio_begin();
    if (xTaskCreatePinnedToCore(rxTask, "rx", 12288, nullptr, 5, nullptr, 0) != pdPASS)
        for (;;) { ota_reject(); say("{\"evt\":\"error\",\"why\":\"receiver init failed\"}"); delay(2000); }
    say("{\"evt\":\"boot\",\"fw\":\"" FW "\"}");
}
void loop() {
    static state_t s; static uint32_t quiet;
    if (ota_active) {
        if (!dark) {
            ui_updating(); lv_refr_now(nullptr); manualSleep = false; backlight(true); delay(3000);   // time to read it
            backlight(false); dark = true;
        }
        delay(50); return;
    }
    if (fresh || toastNew) {
        xSemaphoreTake(stLock, portMAX_DELAY);
        bool f = fresh, t = toastNew; char m[64]; bool ok = toastOk;
        if (f) s = shared;
        strlcpy(m, toastMsg, sizeof m); fresh = false; toastNew = false;
        xSemaphoreGive(stLock);
        if (f) { ui_update(&s); quiet = millis(); }
        if (t) ui_toast(m, ok);
    }
    if (touched && millis() - touched > 20000) touched = 0;
    int level = touched ? 100 : dim;
    if (level) ui_dim(level);
    if (quiet && millis() - quiet < 6000) backlight(!manualSleep && level);
    if (quiet && millis() - quiet > 6000) ui_link(false);
    if (quiet && millis() - max(quiet, (uint32_t)lastRx) > 10 * 60000UL) backlight(false);   // Mac asleep or bridge stopped
    if (wantPage >= 0) { ui_show(wantPage); wantPage = -1; }
    if (wantDesk >= -1) { int who = wantDesk; wantDesk = -2; ui_inspect(who); }
    if (wantPlay) {
        int action = wantPlay;
        wantPlay = 0;
        if (action < 0) bulletin_motion_preview(-action - 1);
        else if (action >= 6) office_life(action - 6);
        else if (action == 5) office_invite();
        else if (action == 4) office_guests();
        else if (action == 3) office_story();
        else office_play(action == 2);
    }
    if (wantShot) { wantShot = false; sendShot(); }
    uint32_t w = lv_timer_handler();
    delay(constrain(w, 1, 10));
}
