// The private conversation that runs over Bluetooth. This part has no radio code, so tests/ runs it on a computer.
//
// A Mac makes a random key and gives it to the board over the USB cable; nothing secret is ever sent by radio.
// Each connection starts with 16 random bytes from each side, and the board proves it has the key:
//     Mac:   1, nM            board:   2, nB, HMAC(key, "field04 board" nM nB)
// Each direction then gets its own AES-256-GCM key, HMAC(key, "field04 to board" or "field04 to mac", nM nB). Messages
// are numbered from 0, so one that is changed, repeated, missing or from an earlier connection fails and ends the connection.
// A message is cut into chunks to fit the radio. Each chunk starts with 1 if it is the last of its message, otherwise 0.
#pragma once
#include <ArduinoJson.h>
#include <stddef.h>
#include <stdint.h>
#define WL_KEY 32
#define WL_LINE 8191                 // the longest message, as over USB
#define WL_BUF (WL_LINE + 17)        // the same with its seal
enum wl_t { WL_MORE, WL_HELLO, WL_MSG, WL_BAD };
bool wl_begin(const uint8_t key[WL_KEY]);
void wl_id(char out[37]);            // what the board advertises. Made from the key, so only its own Mac knows what to look for.
void wl_open(void);                  // a new connection
// Takes one chunk. WL_HELLO: send out[0..n) back as it is. WL_MSG: out is a message, ending in 0. WL_BAD: disconnect.
wl_t wl_chunk(const uint8_t *p, size_t len, uint8_t out[WL_BUF], size_t *n);
bool wl_trusted(void);               // the other side has proved that it has the key
size_t wl_seal(const char *s, size_t len, uint8_t *out, size_t cap);   // 0 if it can't be sent
bool wl_allowed(JsonVariantConst j); // false for what is only accepted over the cable: new firmware, a new key, a picture of the screen
bool wl_unhex(const char *s, uint8_t key[WL_KEY]);
void wl_random(uint8_t *b, size_t n);   // supplied by radio.cpp
