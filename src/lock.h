#ifndef UCONSOLE_LOCK_H
#define UCONSOLE_LOCK_H

#include <stdbool.h>

bool uconsole_is_locked(void);
void uconsole_trackball_lock_changed(void);

#endif
