// The few functions of the board's crypto library that firmware/src/wireless.cpp uses, done by OpenSSL instead.
#pragma once
#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <map>
#include <string>
typedef int psa_status_t, psa_algorithm_t, psa_key_type_t, psa_key_usage_t; typedef unsigned psa_key_id_t;
enum { PSA_SUCCESS, PSA_FAIL, PSA_ALG_SHA_256, PSA_ALG_GCM, PSA_KEY_TYPE_HMAC, PSA_KEY_TYPE_AES, PSA_KEY_USAGE_SIGN_MESSAGE = 1, PSA_KEY_USAGE_ENCRYPT = 2, PSA_KEY_USAGE_DECRYPT = 4 };
#define PSA_ALG_HMAC(x) (x)
struct psa_key_attributes_t { int use; };
#define PSA_KEY_ATTRIBUTES_INIT {}
inline std::map<unsigned, std::pair<std::string, int>> stub_keys;
inline void psa_set_key_type(psa_key_attributes_t *, int) {}
inline void psa_set_key_bits(psa_key_attributes_t *, size_t) {}
inline void psa_set_key_algorithm(psa_key_attributes_t *, int) {}
inline void psa_set_key_usage_flags(psa_key_attributes_t *a, int u) { a->use = u; }
inline int psa_crypto_init() { return 0; }
inline int psa_import_key(const psa_key_attributes_t *a, const uint8_t *k, size_t n, psa_key_id_t *id) {
    static unsigned next; stub_keys[*id = ++next] = {std::string((const char *)k, n), a->use}; return 0;
}
inline int psa_destroy_key(psa_key_id_t id) { stub_keys.erase(id); return 0; }
inline int psa_mac_compute(psa_key_id_t id, int, const uint8_t *in, size_t n, uint8_t *out, size_t, size_t *got) {
    unsigned l = 0; auto &k = stub_keys.at(id).first;
    if (!HMAC(EVP_sha256(), k.data(), k.size(), in, n, out, &l)) return PSA_FAIL;
    *got = l; return 0;
}
inline int stub_gcm(bool enc, psa_key_id_t id, const uint8_t *iv, const uint8_t *in, size_t n, uint8_t *out, uint8_t *tag) {
    auto &k = stub_keys.at(id); int l, ok;
    if (k.second != (enc ? PSA_KEY_USAGE_ENCRYPT : PSA_KEY_USAGE_DECRYPT)) return PSA_FAIL;
    EVP_CIPHER_CTX *c = EVP_CIPHER_CTX_new();
    ok = EVP_CipherInit_ex(c, EVP_aes_256_gcm(), nullptr, (const uint8_t *)k.first.data(), iv, enc) && EVP_CipherUpdate(c, out, &l, in, n);
    if (!enc) ok = ok && EVP_CIPHER_CTX_ctrl(c, EVP_CTRL_GCM_SET_TAG, 16, tag);
    ok = ok && EVP_CipherFinal_ex(c, out + n, &l) > 0;
    if (enc) ok = ok && EVP_CIPHER_CTX_ctrl(c, EVP_CTRL_GCM_GET_TAG, 16, tag);
    EVP_CIPHER_CTX_free(c); return ok ? PSA_SUCCESS : PSA_FAIL;
}
inline int psa_aead_encrypt(psa_key_id_t id, int, const uint8_t *iv, size_t, const uint8_t *, size_t, const uint8_t *in, size_t n, uint8_t *out, size_t cap, size_t *got) {
    if (n + 16 > cap) return PSA_FAIL;
    *got = n + 16; return stub_gcm(true, id, iv, in, n, out, out + n);
}
inline int psa_aead_decrypt(psa_key_id_t id, int, const uint8_t *iv, size_t, const uint8_t *, size_t, const uint8_t *in, size_t n, uint8_t *out, size_t cap, size_t *got) {
    if (n < 16 || n - 16 > cap) return PSA_FAIL;
    uint8_t tag[16]; memcpy(tag, in + n - 16, 16);
    *got = n - 16; return stub_gcm(false, id, iv, in, n - 16, out, tag);
}
