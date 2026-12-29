#include "ota.h"
#include <Arduino.h>
#include <esp_ota_ops.h>

volatile bool ota_active;
static esp_ota_handle_t handle;
static size_t total, at;
static uint32_t last;

// Arduino normally approves a new program before it has done anything. This leaves that to ota_confirm().
extern "C" bool verifyRollbackLater() { return true; }

static bool pending() {
    esp_ota_img_states_t st;
    return esp_ota_get_state_partition(esp_ota_get_running_partition(), &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY;
}
void ota_confirm() {
    static bool done;
    if (done) return;
    done = true;
    if (pending()) esp_ota_mark_app_valid_cancel_rollback();
}
void ota_reject() { if (pending()) esp_ota_mark_app_invalid_rollback_and_reboot(); }
bool ota_stalled() { return ota_active && millis() - last > 15000; }

// Returns the number of bytes, or -1 if the text isn't plain base64 or doesn't fit.
static int unbase64(const char *s, uint8_t *dst, size_t cap) {
    uint32_t v = 0; int bits = 0; size_t n = 0;
    for (; *s && *s != '='; s++) {
        char c = *s;
        int d = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1;
        if (d < 0) return -1;
        v = v << 6 | d; bits += 6;
        if (bits >= 8) { bits -= 8; if (n >= cap) return -1; dst[n++] = v >> bits; }
    }
    return n;
}

bool ota_message(JsonVariantConst j, char *out, size_t n) {
    static uint8_t buf[4096];
    const char *op = j["ota"] | "", *err = nullptr;
    bool was = ota_active, done = false;
    last = millis();
    if (!strcmp(op, "begin")) {
        const esp_partition_t *spare = esp_ota_get_next_update_partition(nullptr);
        total = j["size"] | 0; at = 0;
        if (was) err = "already updating";
        else if (!spare || !total || total > spare->size) err = "it doesn't fit";
        else {
            ota_active = was = true;
            ota_prepare();
            if (esp_ota_begin(spare, OTA_WITH_SEQUENTIAL_WRITES, &handle) != ESP_OK) { handle = 0; err = "could not start"; }
            last = millis();
        }
    } else if (!was) err = "not updating";
    else if (!strcmp(op, "data")) {
        int len = unbase64(j["b"] | "", buf, sizeof buf);
        if (len <= 0 || (j["at"] | (size_t)-1) != at || at + len > total) err = "a piece was damaged";
        else if (esp_ota_write(handle, buf, len) != ESP_OK) err = "could not write";
        else at += len;
    } else if (!strcmp(op, "end")) {
        if (at != total) err = "it is incomplete";
        else {
            esp_err_t e = esp_ota_end(handle);   // checks the program's own checksum, and that it's for this chip
            handle = 0;
            if (e != ESP_OK) err = "it failed its check";
            else if (esp_ota_set_boot_partition(esp_ota_get_next_update_partition(nullptr)) != ESP_OK) err = "could not switch over";
            else done = true;
        }
    } else err = "cancelled";
    if (err) {
        if (handle) { esp_ota_abort(handle); handle = 0; }
        snprintf(out, n, "{\"evt\":\"ota\",\"err\":\"%s\"}", err);
        return was;   // a restart brings back the display, still with the program that was running
    }
    snprintf(out, n, "{\"evt\":\"ota\",\"at\":%u,\"done\":%s}", (unsigned)at, done ? "true" : "false");
    return done;
}
