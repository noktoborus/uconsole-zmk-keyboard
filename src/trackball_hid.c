#define DT_DRV_COMPAT clockworkpi_uconsole_trackball_button

#include "trackball_hid.h"
#include "lock.h"

#include <string.h>
#include <drivers/behavior.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/hid.h>
#include <zmk/usb.h>

static const uint8_t report_descriptor[] = {
	HID_USAGE_PAGE(HID_USAGE_GEN_DESKTOP),
	HID_USAGE(HID_USAGE_GEN_DESKTOP_MOUSE),
	HID_COLLECTION(HID_COLLECTION_APPLICATION),
	HID_USAGE(HID_USAGE_GEN_DESKTOP_POINTER),
	HID_COLLECTION(HID_COLLECTION_PHYSICAL),
	HID_USAGE_PAGE(HID_USAGE_GEN_BUTTON),
	HID_USAGE_MIN8(1),
	HID_USAGE_MAX8(5),
	HID_LOGICAL_MIN8(0),
	HID_LOGICAL_MAX8(1),
	HID_REPORT_SIZE(1),
	HID_REPORT_COUNT(5),
	HID_INPUT(0x02),
	HID_REPORT_SIZE(3),
	HID_REPORT_COUNT(1),
	HID_INPUT(0x03),
	HID_USAGE_PAGE(HID_USAGE_GEN_DESKTOP),
	HID_USAGE(HID_USAGE_GEN_DESKTOP_X),
	HID_USAGE(HID_USAGE_GEN_DESKTOP_Y),
	HID_USAGE(HID_USAGE_GEN_DESKTOP_WHEEL),
	HID_LOGICAL_MIN16(0x00, 0x80),
	HID_LOGICAL_MAX16(0xff, 0x7f),
	HID_REPORT_SIZE(16),
	HID_REPORT_COUNT(3),
	HID_INPUT(0x06),
	HID_USAGE_PAGE(HID_USAGE_CONSUMER),
	HID_USAGE16_SINGLE(HID_USAGE_CONSUMER_AC_PAN),
	HID_REPORT_COUNT(1),
	HID_INPUT(0x06),
	HID_END_COLLECTION,
	HID_END_COLLECTION,
};

struct trackball_report {
	uint8_t buttons;
	int16_t x;
	int16_t y;
	int16_t wheel;
	int16_t pan;
} __packed;

BUILD_ASSERT(sizeof(struct trackball_report) == 9);
BUILD_ASSERT(sizeof(struct trackball_report) <= CONFIG_HID_INTERRUPT_EP_MPS);

static const struct device *trackball_hid;

/* Key scans, motion and USB notifications run on the system work queue. */
static struct trackball_report pending[16];
static size_t count;
static uint8_t buttons;
static uint8_t holds[5];

static void send_report(struct k_work *work)
{
	if (!trackball_hid || !zmk_usb_is_hid_ready() || zmk_usb_get_status() == USB_DC_SUSPEND) {
		count = 0;
		return;
	}
	if (count && hid_int_ep_write(trackball_hid, (const uint8_t *)pending,
				      sizeof(pending[0]), NULL) == 0) {
		count--;
		memmove(pending, pending + 1, count * sizeof(pending[0]));
	}
	if (count) {
		k_work_schedule(k_work_delayable_from_work(work), K_MSEC(CONFIG_USB_HID_POLL_INTERVAL_MS));
	}
}

static K_WORK_DELAYABLE_DEFINE(report_work, send_report);

static void queue_report(struct trackball_report report)
{
	if (zmk_usb_get_status() == USB_DC_SUSPEND) {
		usb_wakeup_request();
		return;
	}
	report.buttons = buttons;
	if (count && pending[count - 1].buttons == buttons) {
		struct trackball_report *last = &pending[count - 1];

		last->x = CLAMP(last->x + report.x, INT16_MIN, INT16_MAX);
		last->y = CLAMP(last->y + report.y, INT16_MIN, INT16_MAX);
		last->wheel = CLAMP(last->wheel + report.wheel, INT16_MIN, INT16_MAX);
		last->pan = CLAMP(last->pan + report.pan, INT16_MIN, INT16_MAX);
	} else {
		/* Preserve the latest button state even if the host stops polling. */
		if (count == ARRAY_SIZE(pending)) {
			count--;
		}
		pending[count++] = report;
	}
	k_work_schedule(&report_work, K_NO_WAIT);
}

void trackball_hid_motion(int32_t x, int32_t y, bool scroll)
{
	if (x == 0 && y == 0) {
		return;
	}
	if (scroll) {
		queue_report((struct trackball_report){.wheel = -y, .pan = x});
	} else {
		queue_report((struct trackball_report){.x = x, .y = y});
	}
}

void trackball_hid_release_all(void)
{
	memset(holds, 0, sizeof(holds));
	buttons = 0;
	count = 0;
	queue_report((struct trackball_report){0});
}

static int update_buttons(uint32_t mask, bool pressed)
{
	if (uconsole_is_locked()) {
		return ZMK_BEHAVIOR_OPAQUE;
	}

	/* The middle switch and the left + right combo can overlap. */
	uint8_t previous = buttons;

	for (size_t i = 0; i < ARRAY_SIZE(holds); i++) {
		if (!(mask & BIT(i))) {
			continue;
		}
		if (pressed) {
			holds[i]++;
			buttons |= BIT(i);
		} else if (holds[i] && --holds[i] == 0) {
			buttons &= ~BIT(i);
		}
	}
	if (previous != buttons) {
		queue_report((struct trackball_report){0});
	}
	return ZMK_BEHAVIOR_OPAQUE;
}

static int press(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event)
{
	return update_buttons(binding->param1, true);
}

static int release(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event)
{
	return update_buttons(binding->param1, false);
}

static const struct behavior_driver_api button_api = {
	.binding_pressed = press,
	.binding_released = release,
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
			CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &button_api);

static int usb_changed(const zmk_event_t *event)
{
	count = 0;
	if (zmk_usb_is_hid_ready() && zmk_usb_get_status() != USB_DC_SUSPEND) {
		queue_report((struct trackball_report){0});
	}
	return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(uconsole_trackball, usb_changed);
ZMK_SUBSCRIPTION(uconsole_trackball, zmk_usb_conn_state_changed);

static int trackball_hid_init(void)
{
	static const struct hid_ops ops;
	const struct device *dev = device_get_binding("HID_2");

	if (!dev) {
		return -ENODEV;
	}
	usb_hid_register_device(dev, report_descriptor, sizeof(report_descriptor), &ops);
	int result = usb_hid_init(dev);

	if (result == 0) {
		trackball_hid = dev;
	}
	return result;
}

SYS_INIT(trackball_hid_init, APPLICATION, CONFIG_ZMK_USB_HID_INIT_PRIORITY);
