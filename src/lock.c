#include "lock.h"
#include "backlight.h"

#include <dt-bindings/zmk/hid_usage.h>
#include <zephyr/sys/atomic.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/events/position_state_changed.h>

#define ESC_POSITION 11
#define LEFT_FN_POSITION 67
#define RIGHT_FN_POSITION 73
#define KEY_COUNT 74

static atomic_t locked;
static uint8_t held_fn;
static bool forwarded[KEY_COUNT];

int __real_raise_zmk_position_state_changed(struct zmk_position_state_changed event);

bool uconsole_is_locked(void)
{
	return atomic_get(&locked) != 0;
}

static void toggle_lock(struct zmk_position_state_changed event)
{
	bool enable = !uconsole_is_locked();

	atomic_set(&locked, enable);
	uconsole_trackball_lock_changed();
	uconsole_backlight_lock_changed();

	if (enable) {
		/* Release keys that the keymap saw before the lock took effect. */
		event.state = false;
		for (event.position = 0; event.position < KEY_COUNT; event.position++) {
			if (forwarded[event.position]) {
				forwarded[event.position] = false;
				__real_raise_zmk_position_state_changed(event);
			}
		}
	}

	uint16_t usage = enable ? HID_USAGE_KEY_KEYBOARD_F18 : HID_USAGE_KEY_KEYBOARD_F19;
	uint32_t keycode = ZMK_HID_USAGE(HID_USAGE_KEY, usage);
	raise_zmk_keycode_state_changed_from_encoded(keycode, true, event.timestamp);
	raise_zmk_keycode_state_changed_from_encoded(keycode, false, event.timestamp);
}

int __wrap_raise_zmk_position_state_changed(struct zmk_position_state_changed event)
{
	if (event.position >= KEY_COUNT) {
		return -EINVAL;
	}

	uint8_t fn = event.position == LEFT_FN_POSITION ? BIT(0) :
		     event.position == RIGHT_FN_POSITION ? BIT(1) : 0;

	if (event.state) {
		held_fn |= fn;
		if (event.position == ESC_POSITION && held_fn != 0) {
			toggle_lock(event);
			return 0;
		}
		if (uconsole_is_locked()) {
			return 0;
		}
	} else {
		held_fn &= ~fn;
		if (!forwarded[event.position]) {
			return 0;
		}
	}

	forwarded[event.position] = event.state;
	return __real_raise_zmk_position_state_changed(event);
}
