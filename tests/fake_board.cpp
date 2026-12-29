// A stand-in board: the real firmware/src/ota.cpp, with files for its two flash slots and stdin/stdout for USB.
// Usage: fake_board DIR    Exits with 3 where a real board would restart; the test then starts it again.
// DIR/boot says which slot runs and whether it is still on trial, as the real boot data does.
#include "../firmware/src/ota.h"
#include <Arduino.h>
#include <chrono>
#include <esp_ota_ops.h>
#include <string>
#include <unistd.h>
static std::string dir; static int slot, trial; static esp_partition_t parts[2] = {{0x640000, 0}, {0x640000, 1}};
static FILE *out;
static std::string file(int s) { return dir + "/slot" + char('0' + s); }
static void save(int s, int t) { FILE *f = fopen((dir + "/boot").c_str(), "w"); fprintf(f, "%d %d", s, t); fclose(f); }
uint32_t millis() { using namespace std::chrono; return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count(); }
const esp_partition_t *esp_ota_get_running_partition() { return &parts[slot]; }
const esp_partition_t *esp_ota_get_next_update_partition(const esp_partition_t *) { return &parts[!slot]; }
esp_err_t esp_ota_get_state_partition(const esp_partition_t *, esp_ota_img_states_t *s) { *s = trial ? ESP_OTA_IMG_PENDING_VERIFY : ESP_OTA_IMG_VALID; return 0; }
esp_err_t esp_ota_begin(const esp_partition_t *p, size_t, esp_ota_handle_t *h) { out = fopen(file(p->slot).c_str(), "wb"); *h = 1; return 0; }
esp_err_t esp_ota_write(esp_ota_handle_t, const void *b, size_t n) { return fwrite(b, 1, n, out) != n; }
esp_err_t esp_ota_end(esp_ota_handle_t) { fclose(out); return access((dir + "/fail-check").c_str(), F_OK) == 0; }
esp_err_t esp_ota_abort(esp_ota_handle_t) { return fclose(out); }
esp_err_t esp_ota_set_boot_partition(const esp_partition_t *p) { save(p->slot, 1); return 0; }
esp_err_t esp_ota_mark_app_valid_cancel_rollback() { trial = 0; save(slot, 0); return 0; }
esp_err_t esp_ota_mark_app_invalid_rollback_and_reboot() { save(!slot, 0); _exit(3); }
void ota_prepare() {}
static std::string version() {   // the version text inside the slot that is running
    std::string s; FILE *f = fopen(file(slot).c_str(), "rb"); int c;
    while ((c = fgetc(f)) != EOF) s += char(c);
    fclose(f);
    size_t i = s.find("field04-ai "); return s.substr(i, s.find('\0', i) - i);
}
int main(int, char **a) {
    dir = a[1];
    FILE *f = fopen((dir + "/boot").c_str(), "r"); if (fscanf(f, "%d %d", &slot, &trial) != 2) return 1; fclose(f);
    if (trial == 2) { slot = !slot; trial = 0; save(slot, 0); }   // restarted while still on trial: the bootloader goes back
    else if (trial) save(slot, 2);
    std::string fw = version(), line;
    bool old = fw == "field04-ai 1.2", broken = fw == "field04-ai 9.9";
    if (broken) return 3;   // firmware that crashes as it starts
    printf("{\"evt\":\"boot\",\"fw\":\"%s\"}\n", fw.c_str()); fflush(stdout);
    for (int c; (c = getchar()) != EOF;) {
        if (c != '\n') { line += char(c); continue; }
        JsonDocument j; char b[120]; bool again = false;
        if (line.size() > 8191 || deserializeJson(j, line)) strcpy(b, "{\"evt\":\"bad\"}");
        else {
            if (!old) ota_confirm();
            if (!old && j["ota"].is<const char *>()) again = ota_message(j, b, sizeof b);
            else if (old) snprintf(b, sizeof b, "{\"evt\":\"ack\",\"q\":%ld}", (long)(j["q"] | -1L));
            else snprintf(b, sizeof b, "{\"evt\":\"ack\",\"q\":%ld,\"fw\":\"%s\",\"ota\":1}", (long)(j["q"] | -1L), fw.c_str());
        }
        line.clear(); puts(b); fflush(stdout);
        if (again) { usleep(300000); return 3; }   // the same pause as the real board, so the reply gets out
    }
}
