#ifndef UCONSOLE_LOCK_H
#define UCONSOLE_LOCK_H

#include <stdbool.h>

bool uconsole_is_locked(void);
bool uconsole_precision_enabled(void);
void uconsole_trackball_reset_motion(void);

#endif
