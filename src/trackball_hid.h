#ifndef UCONSOLE_TRACKBALL_HID_H
#define UCONSOLE_TRACKBALL_HID_H

#include <stdbool.h>
#include <stdint.h>

void trackball_hid_motion(int32_t x, int32_t y, bool scroll);
void trackball_hid_release_all(void);

#endif
