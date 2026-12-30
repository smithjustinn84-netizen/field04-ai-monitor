#include "radio.h"
#include "wireless.h"
#include <Arduino.h>
#include <BLE.h>
#include <Preferences.h>
#include <esp_random.h>
#include <freertos/message_buffer.h>

// The same three are in field04_bridge.py.
static const BLEUUID SERVICE("f1e1d04a-6b0c-4f53-9a55-0d2c5e1b7a00"), TO_BOARD("f1e1d04a-6b0c-4f53-9a55-0d2c5e1b7a01"), TO_MAC("f1e1d04a-6b0c-4f53-9a55-0d2c5e1b7a02");
enum { CONNECTED = 0xFE };   // put in the queue between chunks, which start with 0 or 1
static MessageBufferHandle_t queue;
static SemaphoreHandle_t lock;   // for the sealing, which numbers messages, and the order they go out in
static BLEServer server; static BLECharacteristic toMac;
static char id[37] = ""; static bool on; static volatile bool held;
static volatile int conn = -1; static int current = -1;
static volatile bool lost; static uint32_t since; static uint8_t *msg;

void wl_random(uint8_t *b, size_t n) { esp_fill_random(b, n); }

static bool load(uint8_t key[WL_KEY]) {
    Preferences p;
    return p.begin("field04", true) && p.getBytesLength("key") == WL_KEY && p.getBytes("key", key, WL_KEY) == WL_KEY;
}
bool radio_set_key(const char *hex) {
    uint8_t key[WL_KEY]; Preferences p;
    if (!p.begin("field04", false)) return false;
    if (!*hex) return !p.isKey("key") || p.remove("key");
    return wl_unhex(hex, key) && p.putBytes("key", key, WL_KEY) == WL_KEY;
}
const char *radio_id() { return id; }
void radio_hold(bool usb) { held = usb; }

void radio_begin() {
    uint8_t key[WL_KEY];
    if (!load(key)) return;
    strcpy(id, "failed");
    lock = xSemaphoreCreateMutex(); msg = (uint8_t *)malloc(WL_BUF);
    // The queue goes in the large, slower memory, because Bluetooth itself leaves little of the fast kind.
    static StaticMessageBuffer_t state; uint8_t *room = (uint8_t *)ps_malloc(12289);
    if (room) queue = xMessageBufferCreateStatic(12289, room, &state);
    if (!lock || !queue || !msg || !wl_begin(key)) return;
    char name[37]; wl_id(name);
    if (!BLE.begin("FIELD-04")) return;
    BLE.setMTU(517);
    server = BLE.createServer();
    BLEService s = server.createService(SERVICE);
    BLECharacteristic toBoard = s.createCharacteristic(TO_BOARD, BLEProperty::Write, BLEPermission::WriteOpen);   // what's written is checked by wireless.cpp
    toMac = s.createCharacteristic(TO_MAC, BLEProperty::Notify, BLEPermission::None);
    if (!toBoard || !toMac) return;
    // These run in the Bluetooth task, so they only pass things on.
    server.onConnect([](BLEServer &, const BLEConnInfo &c) {
        uint8_t m[3] = {CONNECTED, (uint8_t)c.getHandle(), (uint8_t)(c.getHandle() >> 8)};
        if (conn >= 0 || !xMessageBufferSend(queue, m, 3, 0)) { server.disconnect(c.getHandle()); return; }
        conn = c.getHandle();
    });
    server.onDisconnect([](BLEServer &, const BLEConnInfo &c, uint8_t) { if (conn == c.getHandle()) conn = -1; });
    toBoard.onWrite([](BLECharacteristic &ch, const BLEConnInfo &c) {
        size_t n; const uint8_t *v = ch.getValue(&n);
        if (conn == c.getHandle() && n && !xMessageBufferSend(queue, v, n, 0)) lost = true;
    });
    server.advertiseOnDisconnect(true);
    if (!server.start()) return;
    BLEAdvertising a = BLE.getAdvertising();
    a.addServiceUUID(BLEUUID(name)); a.setScanResponse(true);   // the name goes in the scan response, because both don't fit in one
    if (!a.start()) return;
    strcpy(id, name); on = true;
}
static void hangUp() { if (conn >= 0) server.disconnect(conn); }

static bool put(const uint8_t *b, size_t n) {   // in chunks, with the lock held
    uint8_t c[512]; size_t most = constrain((int)server.getPeerMTU(current) - 3, 20, (int)sizeof c) - 1;
    for (size_t at = 0; at < n; at += most) {
        size_t k = min(most, n - at);
        c[0] = at + k == n; memcpy(c + 1, b + at, k);
        int tries = 0;
        while (!toMac.notify(current, c, k + 1)) { if (++tries > 20 || conn != current) return false; delay(10); }   // its buffers are full
    }
    return true;
}
void radio_send(const char *s) {
    static uint8_t out[640];   // everything the board says is short
    if (!on) return;
    xSemaphoreTake(lock, portMAX_DELAY);
    if (wl_trusted() && conn >= 0 && conn == current) {
        size_t n = wl_seal(s, strlen(s), out, sizeof out);
        if (!n || !put(out, n)) hangUp();
    }
    xSemaphoreGive(lock);
}
bool radio_read(char *line, size_t cap) {
    static uint8_t chunk[520];
    if (!on) return false;
    bool got = false; size_t n;
    if (held && conn >= 0) hangUp();
    while (!got && (n = xMessageBufferReceive(queue, chunk, sizeof chunk, 0))) {
        xSemaphoreTake(lock, portMAX_DELAY);
        if (chunk[0] == CONNECTED && n == 3) { wl_open(); current = chunk[1] | chunk[2] << 8; lost = false; since = millis(); }
        else {
            size_t len = 0; wl_t r = wl_chunk(chunk, n, msg, &len);
            if (r == WL_BAD || (r == WL_HELLO && !put(msg, len))) hangUp();
            if (r == WL_MSG && len < cap) { memcpy(line, msg, len + 1); got = true; since = millis(); }
        }
        xSemaphoreGive(lock);
    }
    // A stranger gets 5 seconds, so they can't keep the Mac out. The Mac gets 15 between messages.
    if (conn >= 0 && conn == current && (lost || millis() - since > (wl_trusted() ? 15000 : 5000))) { since = millis(); hangUp(); }
    return got;
}
