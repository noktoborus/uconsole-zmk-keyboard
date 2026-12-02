#define DT_DRV_COMPAT clockworkpi_uconsole_volume

#include <drivers/behavior.h>
#include <dt-bindings/zmk/keys.h>
#include <zmk/behavior.h>
#include <zmk/endpoints.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/hid.h>

#define SHIFT_MODS (MOD_LSFT | MOD_RSFT)

static uint32_t pressed_keycode;

static int press(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event)
{
	ARG_UNUSED(binding);

	if (pressed_keycode != 0) {
		return ZMK_BEHAVIOR_OPAQUE;
	}
	pressed_keycode = (zmk_hid_get_explicit_mods() & SHIFT_MODS) ? C_VOL_UP : C_VOL_DN;

	/* Send the keyboard report before Volume Up so the host sees it without Shift. */
	if (pressed_keycode == C_VOL_UP && zmk_hid_masked_modifiers_set(SHIFT_MODS) > 0) {
		zmk_endpoint_send_report(HID_USAGE_KEY);
	}
	return raise_zmk_keycode_state_changed_from_encoded(pressed_keycode, true, event.timestamp);
}

static int release(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event)
{
	ARG_UNUSED(binding);

	uint32_t keycode = pressed_keycode;
	pressed_keycode = 0;
	if (keycode == 0) {
		return ZMK_BEHAVIOR_OPAQUE;
	}
	int result = raise_zmk_keycode_state_changed_from_encoded(keycode, false, event.timestamp);

	if (keycode == C_VOL_UP && zmk_hid_masked_modifiers_clear() > 0) {
		zmk_endpoint_send_report(HID_USAGE_KEY);
	}
	return result;
}

static const struct behavior_driver_api volume_api = {
	.binding_pressed = press,
	.binding_released = release,
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
			CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &volume_api);
