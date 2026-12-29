// Firmware updates over the USB cable. The Mac bridge sends the new program in pieces; it goes into the
// spare half of the flash, so the running one stays intact until the new one has been checked.
#pragma once
#include <ArduinoJson.h>
extern volatile bool ota_active;   // the display must stay idle: it can't be drawn while flash is being written
// Handles a message that has an "ota" field and writes the reply. Returns true when the board should restart.
bool ota_message(JsonVariantConst j, char *out, size_t n);
bool ota_stalled(void);            // the Mac stopped partway
void ota_confirm(void);            // this program works: keep it. Until then a restart goes back to the previous one.
void ota_reject(void);             // this program doesn't work: go back now, if it is a new one
void ota_prepare(void);            // supplied by main.cpp: tells the person, then turns the display off
