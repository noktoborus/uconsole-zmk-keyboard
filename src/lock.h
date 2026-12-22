#ifndef UCONSOLE_LOCK_H
#define UCONSOLE_LOCK_H

#include <stdbool.h>

bool uconsole_key_held(void);
bool uconsole_is_locked(void);
bool uconsole_raw_enabled(void);
bool uconsole_cursor_raw(void);
void uconsole_cursor_stop(void);
void uconsole_trackball_reset_motion(void);

#endif
