// A stand-in board for Bluetooth: the real firmware/src/wireless.cpp, with lines of hex on stdin/stdout for radio chunks.
// Usage: fake_radio KEY CHUNK_SIZE    "open" is a new connection. "drop" on stdout is where the board would disconnect.
#include "../firmware/src/wireless.h"
#include <iostream>
#include <random>
#include <string>
void wl_random(uint8_t *b, size_t n) { std::random_device r; while (n--) *b++ = r(); }
static size_t most;
static void put(const uint8_t *b, size_t n) {
    for (size_t at = 0; at < n; at += most) {
        size_t k = std::min(most, n - at);
        printf("%02x", at + k == n);
        for (size_t i = 0; i < k; i++) printf("%02x", b[at + i]);
        puts("");
    }
    fflush(stdout);
}
static void say(const std::string &s) { static uint8_t out[640]; size_t n = wl_seal(s.data(), s.size(), out, sizeof out); if (n) put(out, n); }
int main(int, char **a) {
    uint8_t key[WL_KEY]; char id[37]; static uint8_t out[WL_BUF]; std::string line;
    if (!wl_unhex(a[1], key) || !wl_begin(key)) return 1;
    most = atoi(a[2]) - 1;
    wl_id(id); puts(id); fflush(stdout);
    while (std::getline(std::cin, line)) {
        if (line == "open") { wl_open(); continue; }
        std::string c; size_t n = 0;
        for (size_t i = 0; i + 1 < line.size(); i += 2) c += char(std::stoi(line.substr(i, 2), nullptr, 16));
        wl_t r = wl_chunk((const uint8_t *)c.data(), c.size(), out, &n);
        if (r == WL_BAD) { puts("drop"); fflush(stdout); }
        if (r == WL_HELLO) put(out, n);
        if (r == WL_MSG) {
            JsonDocument j;
            if (deserializeJson(j, (char *)out, n)) say("{\"evt\":\"bad\",\"why\":\"unreadable\"}");
            else if (!wl_allowed(j)) say("{\"evt\":\"bad\",\"why\":\"only over USB\"}");
            else {
                if (j["press"].is<const char *>()) say("{\"cmd\":\"" + std::string(j["press"].as<const char *>()) + "\"}");
                say("{\"evt\":\"ack\",\"q\":" + std::to_string(j["q"] | -1L) + ",\"fw\":\"field04-ai 1.6\",\"ota\":1,\"bt\":\"" + id + "\",\"n\":" + std::to_string(n) + "}");
            }
        }
    }
}
