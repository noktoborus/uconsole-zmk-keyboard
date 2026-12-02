#ifndef UCONSOLE_BACKLIGHT_H
#define UCONSOLE_BACKLIGHT_H

#include <stdint.h>

#if defined(CONFIG_ZMK_BACKLIGHT)
void uconsole_backlight_activity(uint32_t now);
void uconsole_backlight_lock_changed(void);
#else
static inline void uconsole_backlight_activity(uint32_t now)
{
	(void)now;
}
static inline void uconsole_backlight_lock_changed(void)
{
}
#endif

#endif
