#include "wireless.h"
#include <psa/crypto.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const psa_algorithm_t MAC = PSA_ALG_HMAC(PSA_ALG_SHA_256);
static psa_key_id_t master, rxKey, txKey;
static uint8_t *in; static size_t have;
static uint64_t rxN, txN;
static bool greeted, trusted, broken;

static bool hmac(const char *label, const uint8_t *data, size_t n, uint8_t out[32]) {
    uint8_t b[64]; size_t l = strlen(label), got;
    if (l + n > sizeof b) return false;
    memcpy(b, label, l); if (n) memcpy(b + l, data, n);
    return psa_mac_compute(master, MAC, b, l + n, out, 32, &got) == PSA_SUCCESS && got == 32;
}
static bool import(const uint8_t *k, psa_key_type_t type, psa_algorithm_t alg, psa_key_usage_t use, psa_key_id_t *id) {
    psa_key_attributes_t a = PSA_KEY_ATTRIBUTES_INIT;
    psa_set_key_type(&a, type); psa_set_key_bits(&a, 256); psa_set_key_algorithm(&a, alg); psa_set_key_usage_flags(&a, use);
    return psa_import_key(&a, k, 32, id) == PSA_SUCCESS;
}
static void drop(psa_key_id_t *id) { if (*id) psa_destroy_key(*id); *id = 0; }
static void nonce(uint64_t n, uint8_t b[12]) { memset(b, 0, 12); for (int i = 11; i > 3; i--) { b[i] = n; n >>= 8; } }

bool wl_begin(const uint8_t key[WL_KEY]) {
    if (!in) in = (uint8_t *)malloc(WL_BUF);   // on the board, a block this big comes from the large, slower memory
    if (!in || psa_crypto_init() != PSA_SUCCESS) return false;
    wl_open(); drop(&master);
    return import(key, PSA_KEY_TYPE_HMAC, MAC, PSA_KEY_USAGE_SIGN_MESSAGE, &master);
}
void wl_id(char out[37]) {
    uint8_t b[32] = {};
    hmac("field04 id", nullptr, 0, b);
    for (int i = 0, o = 0; i < 16; i++) { if (i == 4 || i == 6 || i == 8 || i == 10) out[o++] = '-'; snprintf(out + o, 3, "%02x", b[i]); o += 2; }
}
void wl_open() {
    drop(&rxKey); drop(&txKey);
    have = 0; rxN = txN = 0; greeted = trusted = broken = false;
}
bool wl_trusted() { return trusted; }

static wl_t greet(uint8_t *out, size_t *n) {
    if (have != 17 || in[0] != 1) return WL_BAD;
    uint8_t both[32], k[32];
    memcpy(both, in + 1, 16); wl_random(both + 16, 16);
    out[0] = 2; memcpy(out + 1, both + 16, 16);
    bool ok = hmac("field04 board", both, 32, out + 17) &&
              hmac("field04 to board", both, 32, k) && import(k, PSA_KEY_TYPE_AES, PSA_ALG_GCM, PSA_KEY_USAGE_DECRYPT, &rxKey) &&
              hmac("field04 to mac", both, 32, k) && import(k, PSA_KEY_TYPE_AES, PSA_ALG_GCM, PSA_KEY_USAGE_ENCRYPT, &txKey);
    memset(k, 0, sizeof k);
    greeted = ok; *n = 49;
    return ok ? WL_HELLO : WL_BAD;
}
wl_t wl_chunk(const uint8_t *p, size_t len, uint8_t out[WL_BUF], size_t *n) {
    wl_t r = WL_BAD;
    if (!broken && master && len > 1 && p[0] <= 1 && have + len - 1 <= WL_BUF && (greeted || len == 18)) {
        memcpy(in + have, p + 1, len - 1); have += len - 1;
        if (!p[0]) return WL_MORE;
        if (!greeted) r = greet(out, n);
        else {
            uint8_t iv[12]; nonce(rxN++, iv);
            if (psa_aead_decrypt(rxKey, PSA_ALG_GCM, iv, 12, nullptr, 0, in, have, out, WL_LINE, n) == PSA_SUCCESS) { out[*n] = 0; trusted = true; r = WL_MSG; }
        }
        have = 0;
    }
    broken = r == WL_BAD;   // nothing more is accepted until the next connection
    if (broken) trusted = false;
    return r;
}
size_t wl_seal(const char *s, size_t len, uint8_t *out, size_t cap) {
    uint8_t iv[12]; size_t n = 0;
    if (!trusted) return 0;
    nonce(txN++, iv);
    return psa_aead_encrypt(txKey, PSA_ALG_GCM, iv, 12, nullptr, 0, (const uint8_t *)s, len, out, cap, &n) == PSA_SUCCESS ? n : 0;
}
bool wl_allowed(JsonVariantConst j) { return j["ota"].isNull() && j["key"].isNull() && j["shot"].isNull(); }
bool wl_unhex(const char *s, uint8_t key[WL_KEY]) {
    if (strlen(s) != WL_KEY * 2) return false;
    for (int i = 0; i < WL_KEY * 2; i++) {
        char c = s[i]; int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
        if (d < 0) return false;
        key[i / 2] = i & 1 ? key[i / 2] | d : d << 4;
    }
    return true;
}
