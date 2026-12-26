#include "lock.h"
#include "backlight.h"
#include "trackball_hid.h"

#include <string.h>
#include <drivers/behavior.h>
#include <dt-bindings/zmk/hid_usage.h>
#include <zephyr/settings/settings.h>
#include <zephyr/sys/atomic.h>
#include <zmk/behavior.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/keymap.h>

#define ESC_POSITION 11
#define LEFT_FN_POSITION 67
#define RIGHT_FN_POSITION 73
#define KEY_COUNT 74
#define GAMEPAD_LAYER DT_NODE_CHILD_IDX(DT_NODELABEL(gamepad_layer))
/* Older firmware used bit 0 for the input lock. */
#define SAVED_RAW BIT(1)
#define SAVED_GAMEPAD BIT(2)
#define SAVED_CURSOR_RAW BIT(3)
#define MOUSE_LAYER DT_NODE_CHILD_IDX(DT_NODELABEL(mouse_layer))

#define TRACKBALL DT_NODELABEL(trackball)
#define MODE_COUNT DT_PROP_LEN(TRACKBALL, mode_order)
#define RAW_FIRST DT_ENUM_HAS_VALUE_BY_IDX(TRACKBALL, mode_order, 0, raw)

BUILD_ASSERT(MODE_COUNT == 1 || MODE_COUNT == 2, "List one or two trackball modes");
BUILD_ASSERT(MODE_COUNT != 2 || RAW_FIRST != DT_ENUM_HAS_VALUE_BY_IDX(TRACKBALL, mode_order, 1, raw),
	     "Trackball modes must be distinct");

static atomic_t locked;
static atomic_t raw_modes = ATOMIC_INIT(RAW_FIRST ? SAVED_RAW : 0);
static uint8_t held_fn;
static bool forwarded[KEY_COUNT];

int __real_raise_zmk_position_state_changed(struct zmk_position_state_changed event);

/* The scanner and the fade worker both run on the system work queue. */
bool uconsole_key_held(void)
{
	for (size_t i = 0; i < KEY_COUNT; i++) {
		if (forwarded[i]) {
			return true;
		}
	}
	return false;
}

bool uconsole_is_locked(void)
{
	return atomic_get(&locked) != 0;
}

bool uconsole_raw_enabled(void)
{
	return MODE_COUNT == 1 ? RAW_FIRST : (atomic_get(&raw_modes) & SAVED_RAW) != 0;
}

bool uconsole_cursor_raw(void)
{
	return atomic_get(&raw_modes) & SAVED_CURSOR_RAW;
}

static void save_modes(struct k_work *work)
{
	ARG_UNUSED(work);

	/* Keep the saved preference even when the build forces one mode. */
	uint8_t modes = atomic_get(&raw_modes) |
		(zmk_keymap_layer_active(GAMEPAD_LAYER) ? SAVED_GAMEPAD : 0);

	settings_save_one("uconsole/modes", &modes, sizeof(modes));
}

static K_WORK_DELAYABLE_DEFINE(save_modes_work, save_modes);

static void schedule_save(void)
{
	k_work_reschedule(&save_modes_work, K_MSEC(CONFIG_ZMK_SETTINGS_SAVE_DEBOUNCE));
}

static int load_modes(const char *name, size_t len, settings_read_cb read, void *arg)
{
	uint8_t modes;

	if (name == NULL || strcmp(name, "modes") != 0) {
		return -ENOENT;
	}
	if (len != sizeof(modes)) {
		return -EINVAL;
	}
	ssize_t count = read(arg, &modes, sizeof(modes));

	if (count != sizeof(modes)) {
		return count < 0 ? count : -EINVAL;
	}
	atomic_set(&raw_modes, modes & (SAVED_RAW | SAVED_CURSOR_RAW));
	if (modes & SAVED_GAMEPAD) {
		/* Restore the lock set by &tog so the first toggle turns Gamepad off. */
		zmk_keymap_layer_activate(GAMEPAD_LAYER, true);
	}
	return 0;
}

SETTINGS_STATIC_HANDLER_DEFINE(uconsole, "uconsole", NULL, load_modes, NULL, NULL);

static int layer_changed(const zmk_event_t *event)
{
	const struct zmk_layer_state_changed *layer = as_zmk_layer_state_changed(event);

	if (layer->layer == MOUSE_LAYER) {
		uconsole_trackball_reset_motion();
		if (!layer->state) {
			uconsole_cursor_stop();
		}
	}
	if (layer->layer == GAMEPAD_LAYER) {
		if (layer->state) {
			zmk_keymap_layer_deactivate(MOUSE_LAYER, true);
		}
		schedule_save();
	}
	return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(uconsole_modes, layer_changed);
ZMK_SUBSCRIPTION(uconsole_modes, zmk_layer_state_changed);

static int toggle_raw(struct zmk_behavior_binding *binding,
			    struct zmk_behavior_binding_event event)
{
	ARG_UNUSED(binding);
	ARG_UNUSED(event);

	bool cursor = zmk_keymap_layer_active(MOUSE_LAYER);

	if (cursor || MODE_COUNT == 2) {
		atomic_xor(&raw_modes, cursor ? SAVED_CURSOR_RAW : SAVED_RAW);
		if (!cursor) {
			uconsole_trackball_reset_motion();
		}
		schedule_save();
	}
	return ZMK_BEHAVIOR_OPAQUE;
}

static int release_raw(struct zmk_behavior_binding *binding,
			     struct zmk_behavior_binding_event event)
{
	ARG_UNUSED(binding);
	ARG_UNUSED(event);
	return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api raw_api = {
	.binding_pressed = toggle_raw,
	.binding_released = release_raw,
};

BEHAVIOR_DT_DEFINE(DT_NODELABEL(raw_toggle), NULL, NULL, NULL, NULL, POST_KERNEL,
		   CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &raw_api);

static void toggle_lock(struct zmk_position_state_changed event)
{
	bool enable = !uconsole_is_locked();

	atomic_set(&locked, enable);
	uconsole_trackball_reset_motion();
	uconsole_backlight_lock_changed();

	if (enable) {
		uconsole_cursor_stop();
		trackball_hid_release_all();
		/* Release keys that the keymap saw before the lock took effect. */
		event.state = false;
		for (event.position = 0; event.position < KEY_COUNT; event.position++) {
			if (forwarded[event.position]) {
				forwarded[event.position] = false;
				__real_raise_zmk_position_state_changed(event);
			}
		}
	}

	uint16_t usage = enable ? HID_USAGE_KEY_KEYBOARD_F23 : HID_USAGE_KEY_KEYBOARD_F22;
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
	uconsole_backlight_activity(k_uptime_get_32());
	return __real_raise_zmk_position_state_changed(event);
}
