// Bluetooth. It stays off until a Mac has given this board a key over USB.
#pragma once
#include <stddef.h>
#include <stdint.h>
void radio_begin(void);                    // starts it if there is a saved key. The board works without it if this fails.
const char *radio_id(void);                // which key it has: "" for none, "failed" if Bluetooth couldn't start
bool radio_set_key(const char *hex);       // from the cable: 64 digits, or "" to forget the key. Restart the board afterwards.
bool radio_read(char *line, size_t cap);   // the next message from the Mac. Call often: it also drops strangers.
void radio_send(const char *s);            // does nothing unless the Mac that has the key is connected
void radio_hold(bool usb);                 // true while the cable is in use, which always comes first
