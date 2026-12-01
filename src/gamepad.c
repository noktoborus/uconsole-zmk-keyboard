#define DT_DRV_COMPAT clockworkpi_uconsole_gamepad

#include <drivers/behavior.h>
#include <dt-bindings/uconsole/gamepad.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>
#include <zephyr/usb/class/usb_hid.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/usb.h>

static const uint8_t report_descriptor[] = {
	HID_USAGE_PAGE(HID_USAGE_GEN_DESKTOP),
	HID_USAGE(HID_USAGE_GEN_DESKTOP_GAMEPAD),
	HID_COLLECTION(HID_COLLECTION_APPLICATION),
	HID_USAGE(HID_USAGE_GEN_DESKTOP_X),
	HID_USAGE(HID_USAGE_GEN_DESKTOP_Y),
	HID_LOGICAL_MIN8(-127),
	HID_LOGICAL_MAX8(127),
	HID_REPORT_SIZE(8),
	HID_REPORT_COUNT(2),
	HID_INPUT(0x02),
	HID_USAGE_PAGE(HID_USAGE_GEN_BUTTON),
	HID_USAGE_MIN8(1),
	HID_USAGE_MAX8(8),
	HID_LOGICAL_MIN8(0),
	HID_LOGICAL_MAX8(1),
	HID_REPORT_SIZE(1),
	HID_REPORT_COUNT(8),
	HID_INPUT(0x02),
	HID_END_COLLECTION,
};

static const struct device *gamepad_hid;
static atomic_t controls;

static int8_t axis(atomic_val_t state, uint8_t negative, uint8_t positive)
{
	return 127 * (!!(state & BIT(positive)) - !!(state & BIT(negative)));
}

static void send_report(struct k_work *work)
{
	atomic_val_t state = atomic_get(&controls);
	uint8_t report[] = {
		(uint8_t)axis(state, GP_LEFT, GP_RIGHT),
		(uint8_t)axis(state, GP_UP, GP_DOWN),
		(uint8_t)state,
	};

	if (gamepad_hid && zmk_usb_is_hid_ready() && zmk_usb_get_status() != USB_DC_SUSPEND &&
	    hid_int_ep_write(gamepad_hid, report, sizeof(report), NULL) < 0) {
		k_work_schedule(k_work_delayable_from_work(work), K_MSEC(2));
	}
}

static K_WORK_DELAYABLE_DEFINE(report_work, send_report);

static int press(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event)
{
	ARG_UNUSED(event);
	atomic_set_bit(&controls, binding->param1);
	k_work_reschedule(&report_work, K_NO_WAIT);
	return ZMK_BEHAVIOR_OPAQUE;
}

static int release(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event)
{
	ARG_UNUSED(event);
	atomic_clear_bit(&controls, binding->param1);
	k_work_reschedule(&report_work, K_NO_WAIT);
	return ZMK_BEHAVIOR_OPAQUE;
}

static int state_changed(const zmk_event_t *event)
{
	const struct zmk_layer_state_changed *layer = as_zmk_layer_state_changed(event);

	if (layer) {
		if (layer->layer != DT_NODE_CHILD_IDX(DT_NODELABEL(gamepad_layer)) || layer->state) {
			return ZMK_EV_EVENT_BUBBLE;
		}
		atomic_clear(&controls);
	}
	k_work_reschedule(&report_work, K_NO_WAIT);
	return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(uconsole_gamepad, state_changed);
ZMK_SUBSCRIPTION(uconsole_gamepad, zmk_layer_state_changed);
ZMK_SUBSCRIPTION(uconsole_gamepad, zmk_usb_conn_state_changed);

static int gamepad_init(void)
{
	static const struct hid_ops ops;
	const struct device *dev = device_get_binding("HID_1");
	int result;

	if (!dev) {
		return -ENODEV;
	}

	usb_hid_register_device(dev, report_descriptor, sizeof(report_descriptor), &ops);
	result = usb_hid_init(dev);

	if (result == 0) {
		gamepad_hid = dev;
	}
	return result;
}

SYS_INIT(gamepad_init, APPLICATION, CONFIG_ZMK_USB_HID_INIT_PRIORITY);

static const struct behavior_driver_api gamepad_api = {
	.binding_pressed = press,
	.binding_released = release,
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
			CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &gamepad_api);
