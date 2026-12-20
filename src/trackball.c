#define DT_DRV_COMPAT clockworkpi_uconsole_trackball

#include "backlight.h"
#include "lock.h"
#include "trackball_hid.h"

#include <drivers/behavior.h>
#include <dt-bindings/uconsole/positions.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>
#include <zmk/behavior.h>
#include <zmk/keymap.h>

enum direction {
	LEFT,
	RIGHT,
	UP,
	DOWN,
	DIRECTION_COUNT,
};

#define TRACKBALL_NODE DT_DRV_INST(0)
#define REPORT_MS 8
#define OUTPUT_MS 2
#define OUTPUT_PARTS (REPORT_MS / OUTPUT_MS)
#define SLOW_INTERVAL_MS DT_PROP_BY_IDX(TRACKBALL_NODE, acceleration_curve, \
				       UTIL_DEC(UTIL_DEC(DT_PROP_LEN(TRACKBALL_NODE, acceleration_curve))))
#define RESET_MS DT_PROP(TRACKBALL_NODE, acceleration_reset_ms)
#define SCROLL_COUNTS_PER_STEP DT_PROP(TRACKBALL_NODE, scroll_counts_per_step)
#define GLIDE_INTERVAL_MS DT_PROP(TRACKBALL_NODE, glide_max_interval_ms)
#define GLIDE_DELAY_MS DT_PROP(TRACKBALL_NODE, glide_start_delay_ms)
#define GLIDE_START_PERCENT DT_PROP(TRACKBALL_NODE, glide_start_percent)
#define GLIDE_MAX_DELTA DT_PROP(TRACKBALL_NODE, glide_max_delta)
#define GLIDE_SCALE 10000

#define SENSOR_SPEC(node_id, property, index) GPIO_DT_SPEC_GET_BY_IDX(node_id, property, index),

static const struct gpio_dt_spec sensors[] = {
	DT_FOREACH_PROP_ELEM(TRACKBALL_NODE, direction_gpios, SENSOR_SPEC)
};

BUILD_ASSERT(ARRAY_SIZE(sensors) == DIRECTION_COUNT);

/* Each property lists pairs of increasing times and non-increasing gains. */
#define CHECK_CURVE_ORDER(node, prop, idx)                                                          \
	BUILD_ASSERT((idx) < 2 ||                                                                   \
		     ((idx) % 2 == 0 ? DT_PROP_BY_IDX(node, prop, idx) >                             \
					    DT_PROP_BY_IDX(node, prop, UTIL_DEC(UTIL_DEC(idx))) :       \
				       DT_PROP_BY_IDX(node, prop, idx) <=                           \
					    DT_PROP_BY_IDX(node, prop, UTIL_DEC(UTIL_DEC(idx)))),      \
		     "Curve times must increase and gains must not increase");

#define CHECK_ACCELERATION_CELL(node, prop, idx)                                                    \
	CHECK_CURVE_ORDER(node, prop, idx)                                                          \
	BUILD_ASSERT(DT_PROP_BY_IDX(node, prop, idx) >= 1 &&                                         \
		     DT_PROP_BY_IDX(node, prop, idx) <= ((idx) % 2 == 0 ? 1000 : 32),                \
		     "Acceleration curve interval or gain is out of range");

#define CHECK_GLIDE_CELL(node, prop, idx)                                                           \
	CHECK_CURVE_ORDER(node, prop, idx)                                                          \
	BUILD_ASSERT(DT_PROP_BY_IDX(node, prop, idx) <= ((idx) % 2 == 0 ? 1000 : GLIDE_SCALE),       \
		     "Glide curve time or gain is out of range");

#define CHECK_PAIR_COUNT(prop)                                                                      \
	BUILD_ASSERT(DT_PROP_LEN(TRACKBALL_NODE, prop) >= 4 &&                                        \
		     DT_PROP_LEN(TRACKBALL_NODE, prop) % 2 == 0,                                     \
		     "A trackball curve needs at least two complete pairs")

CHECK_PAIR_COUNT(acceleration_curve);
CHECK_PAIR_COUNT(glide_curve);
DT_FOREACH_PROP_ELEM(TRACKBALL_NODE, acceleration_curve, CHECK_ACCELERATION_CELL)
DT_FOREACH_PROP_ELEM(TRACKBALL_NODE, glide_curve, CHECK_GLIDE_CELL)
BUILD_ASSERT(DT_PROP_BY_IDX(TRACKBALL_NODE, glide_curve, 0) == 0 &&
	     DT_PROP_BY_IDX(TRACKBALL_NODE, glide_curve, 1) == GLIDE_SCALE &&
	     DT_PROP_LAST(TRACKBALL_NODE, glide_curve) == 0,
	     "Glide must start at full gain at time zero and end at zero gain");
BUILD_ASSERT(RESET_MS > 0 && RESET_MS <= 1000);
BUILD_ASSERT(GLIDE_INTERVAL_MS > 0 && GLIDE_INTERVAL_MS <= 1000 && GLIDE_DELAY_MS <= 1000);
BUILD_ASSERT(GLIDE_START_PERCENT > 0 && GLIDE_START_PERCENT <= 100);
BUILD_ASSERT(GLIDE_MAX_DELTA > 0 && GLIDE_MAX_DELTA <= 1024);

struct axis_timing {
	atomic_t last_step_ms;
	atomic_t interval_ms;
};

static atomic_t horizontal_steps;
static atomic_t vertical_steps;
static struct axis_timing horizontal_timing = {.interval_ms = ATOMIC_INIT(SLOW_INTERVAL_MS)};
static struct axis_timing vertical_timing = {.interval_ms = ATOMIC_INIT(SLOW_INTERVAL_MS)};
static atomic_t last_step_ms;
static atomic_t motion_restarted;
static atomic_t clear_motion;
static struct gpio_callback sensor_callback;

static int32_t filtered_interval;
static bool bypassed_curve;
static int32_t glide_x;
static int32_t glide_y;
static uint16_t glide_elapsed_ms;

static int32_t max_axis(int32_t x, int32_t y)
{
	return MAX(MAX(x, -x), MAX(y, -y));
}

static const int32_t acceleration_curve[] = DT_PROP(TRACKBALL_NODE, acceleration_curve);
static const int32_t glide_curve[] = DT_PROP(TRACKBALL_NODE, glide_curve);

static int32_t interpolate_curve(const int32_t *curve, size_t count, int32_t time_x2)
{
	for (size_t i = 2; i < count; i += 2) {
		int32_t end = 2 * curve[i];

		if (time_x2 <= end) {
			int32_t width = end - 2 * curve[i - 2];
			int32_t remaining = MIN(end - time_x2, width);
			int32_t gain_drop = curve[i - 1] - curve[i + 1];

			return curve[i + 1] + DIV_ROUND_CLOSEST(gain_drop * remaining, width);
		}
	}

	return curve[count - 1];
}

static void accelerate(int32_t *x, int32_t *y, int32_t interval_x2)
{
	int32_t gain = interpolate_curve(acceleration_curve, ARRAY_SIZE(acceleration_curve),
					 interval_x2);

	*x *= gain;
	*y *= gain;
}

static void filter_interval(int32_t interval)
{
	int32_t sample = 2 * interval;

	/* Drop gain faster when the ball slows down. */
	if (filtered_interval == 0 || interval >= SLOW_INTERVAL_MS) {
		filtered_interval = sample;
	} else if (sample > filtered_interval) {
		filtered_interval = (filtered_interval + 3 * sample + 3) / 4;
	} else {
		filtered_interval = (filtered_interval + sample + 1) / 2;
	}
}

static int32_t motion_interval(int32_t x, int32_t y)
{
	/* Count the faster axis once. Use its gain on both axes to preserve direction. */
	int32_t horizontal = x != 0 ? atomic_get(&horizontal_timing.interval_ms) : SLOW_INTERVAL_MS;
	int32_t vertical = y != 0 ? atomic_get(&vertical_timing.interval_ms) : SLOW_INTERVAL_MS;

	return MIN(horizontal, vertical);
}

static atomic_t scroll_holds;

static bool scrolling(void)
{
	return zmk_keymap_layer_active(DT_NODE_CHILD_IDX(DT_NODELABEL(fn_layer))) ||
	       atomic_get(&scroll_holds) != 0;
}

#define CURSOR_RAMP_MS 800

/* Check the arrow directions against the physical key positions. */
#define CHECK_ARROW(dir) \
	BUILD_ASSERT(DT_PHA_BY_IDX(DT_NODELABEL(mouse_layer), bindings, \
				   UCONSOLE_POS_##dir, param1) == dir)
CHECK_ARROW(LEFT);
CHECK_ARROW(RIGHT);
CHECK_ARROW(UP);
CHECK_ARROW(DOWN);

static uint8_t cursor_keys;
static uint32_t cursor_start;

static void report_motion(int32_t x, int32_t y, bool scroll, bool smooth);
static void cursor_step(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(cursor_work, cursor_step);

void uconsole_cursor_stop(void)
{
	cursor_keys = 0;
	k_work_cancel_delayable(&cursor_work);
}

static void cursor_step(struct k_work *work)
{
	int32_t x = !!(cursor_keys & BIT(RIGHT)) - !!(cursor_keys & BIT(LEFT));
	int32_t y = !!(cursor_keys & BIT(DOWN)) - !!(cursor_keys & BIT(UP));

	if ((!x && !y) || uconsole_is_locked()) {
		return;
	}

	uint32_t now = k_uptime_get_32();
	int32_t interval = REPORT_MS;

	/* Shorten the virtual tick interval without changing the sensor filter. */
	if (!uconsole_cursor_raw()) {
		uint32_t elapsed = MIN(now - cursor_start, CURSOR_RAMP_MS);

		interval = SLOW_INTERVAL_MS -
			(SLOW_INTERVAL_MS - acceleration_curve[0]) * elapsed / CURSOR_RAMP_MS;
		accelerate(&x, &y, 2 * interval);
	}
	report_motion(x, y, scrolling(), false);
	k_work_reschedule(&cursor_work, K_TIMEOUT_ABS_TICKS(k_uptime_ticks() +
							     k_ms_to_ticks_ceil32(interval)));
}

static int cursor_press(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event)
{
	uint32_t dir = binding->param1;

	if (dir >= DIRECTION_COUNT || uconsole_is_locked()) {
		return ZMK_BEHAVIOR_OPAQUE;
	}
	/* Opposite directions are adjacent pairs in enum direction. */
	if (!cursor_keys || (cursor_keys & BIT(dir ^ 1))) {
		cursor_start = k_uptime_get_32();
	}
	cursor_keys |= BIT(dir);
	cursor_step(NULL);
	return ZMK_BEHAVIOR_OPAQUE;
}

static int cursor_release(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event)
{
	uint32_t dir = binding->param1;

	if (dir < DIRECTION_COUNT && (cursor_keys & BIT(dir))) {
		cursor_keys &= ~BIT(dir);
		if (!cursor_keys) {
			uconsole_cursor_stop();
		} else if (cursor_keys & BIT(dir ^ 1)) {
			cursor_start = k_uptime_get_32();
			cursor_step(NULL);
		}
	}
	return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api cursor_api = {
	.binding_pressed = cursor_press,
	.binding_released = cursor_release,
};

BEHAVIOR_DT_DEFINE(DT_NODELABEL(cursor), NULL, NULL, NULL, NULL, POST_KERNEL,
		   CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &cursor_api);

static int32_t initial_glide_delta(int32_t delta, int32_t divisor)
{
	int32_t magnitude = delta < 0 ? -delta : delta;
	int32_t scaled = MIN(magnitude / divisor, magnitude * GLIDE_START_PERCENT / 100);

	return delta < 0 ? -scaled : scaled;
}

static int32_t glide_gain(uint16_t elapsed_ms)
{
	return interpolate_curve(glide_curve, ARRAY_SIZE(glide_curve), 2 * elapsed_ms);
}

static void scale_motion(int32_t *x, int32_t *y, bool raw)
{
	bool restarted = atomic_clear(&motion_restarted);
	bool reset = restarted || bypassed_curve;
	int32_t interval = reset ? SLOW_INTERVAL_MS : motion_interval(*x, *y);

	bypassed_curve = raw;

	if (reset || bypassed_curve) {
		filtered_interval = 0;
		glide_x = 0;
		glide_y = 0;
	}

	if (raw) {
		return;
	}

	if (*x != 0 || *y != 0) {
		filter_interval(interval);
		accelerate(x, y, filtered_interval);
		int32_t divisor = MAX(1, DIV_ROUND_UP(max_axis(*x, *y), GLIDE_MAX_DELTA));

		glide_x = interval <= GLIDE_INTERVAL_MS ? initial_glide_delta(*x, divisor) : 0;
		glide_y = interval <= GLIDE_INTERVAL_MS ? initial_glide_delta(*y, divisor) : 0;
		glide_elapsed_ms = 0;
	} else if ((glide_x != 0 || glide_y != 0) &&
		   k_uptime_get_32() - (uint32_t)atomic_get(&last_step_ms) > GLIDE_DELAY_MS) {
		int32_t gain_now = glide_gain(glide_elapsed_ms);

		*x = glide_x * gain_now / GLIDE_SCALE;
		*y = glide_y * gain_now / GLIDE_SCALE;
		glide_elapsed_ms += REPORT_MS;

		int32_t next_gain = glide_gain(glide_elapsed_ms);

		if (max_axis(glide_x, glide_y) * next_gain < GLIDE_SCALE) {
			glide_x = 0;
			glide_y = 0;
		}
	}
}

static int32_t pending_x;
static int32_t pending_y;
static int32_t scroll_remainder_x;
static int32_t scroll_remainder_y;
static uint8_t output_parts;
static bool report_scroll;

BUILD_ASSERT(SCROLL_COUNTS_PER_STEP > 0 && SCROLL_COUNTS_PER_STEP <= INT32_MAX,
	     "Scroll counts per step must be a positive signed integer");

static int32_t scroll_steps(int32_t counts, int32_t *remainder)
{
	int64_t total = (int64_t)counts + *remainder;

	*remainder = total % SCROLL_COUNTS_PER_STEP;
	return total / SCROLL_COUNTS_PER_STEP;
}

static int32_t split_delta(int32_t delta, uint8_t parts)
{
	/* Send the first count now, even when the delta is smaller than the number of parts. */
	return delta >= 0 ? DIV_ROUND_UP(delta, parts) : -DIV_ROUND_UP(-delta, parts);
}

static void send_output_part(struct k_work *work)
{
	int32_t x;
	int32_t y;

	if (uconsole_is_locked() || atomic_get(&clear_motion) ||
	    scrolling() != report_scroll || uconsole_raw_enabled() || output_parts == 0) {
		pending_x = 0;
		pending_y = 0;
		output_parts = 0;
		return;
	}

	x = split_delta(pending_x, output_parts);
	y = split_delta(pending_y, output_parts);
	pending_x -= x;
	pending_y -= y;
	output_parts--;

	trackball_hid_motion(x, y, report_scroll);
	if (output_parts > 0 && (pending_x != 0 || pending_y != 0)) {
		k_work_schedule(k_work_delayable_from_work(work), K_MSEC(OUTPUT_MS));
	}
}

static K_WORK_DELAYABLE_DEFINE(output_work, send_output_part);

static void report_motion(int32_t x, int32_t y, bool scroll, bool smooth)
{
	if (scroll) {
		x = scroll_steps(x, &scroll_remainder_x);
		y = scroll_steps(y, &scroll_remainder_y);
	}
	if (!smooth) {
		trackball_hid_motion(x, y, scroll);
	} else if (x != 0 || y != 0) {
		pending_x += x;
		pending_y += y;
		output_parts = OUTPUT_PARTS;
		k_work_schedule(&output_work, K_NO_WAIT);
	}
}

static void report_steps(struct k_work *work)
{
	int32_t x = atomic_set(&horizontal_steps, 0);
	int32_t y = atomic_set(&vertical_steps, 0);
	bool scroll = scrolling();
	bool raw = uconsole_raw_enabled();
	bool reset = atomic_clear(&clear_motion) || uconsole_is_locked();

	if (reset || scroll != report_scroll) {
		report_scroll = scroll;
		scroll_remainder_x = scroll_remainder_y = 0;
		pending_x = pending_y = glide_x = glide_y = 0;
		output_parts = 0;
		atomic_set(&motion_restarted, 1);
	}
	if (reset) {
		return;
	}

	scale_motion(&x, &y, raw);

	report_motion(x, y, scroll, !raw);
	if (glide_x != 0 || glide_y != 0) {
		k_work_schedule(k_work_delayable_from_work(work), K_MSEC(REPORT_MS));
	}
}

static K_WORK_DELAYABLE_DEFINE(report_work, report_steps);

void uconsole_trackball_reset_motion(void)
{
	atomic_set(&clear_motion, 1);
	k_work_reschedule(&report_work, K_NO_WAIT);
}

static int scroll_press(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event)
{
	ARG_UNUSED(binding);
	ARG_UNUSED(event);

	if (atomic_inc(&scroll_holds) == 0) {
		uconsole_trackball_reset_motion();
	}
	return ZMK_BEHAVIOR_OPAQUE;
}

static int scroll_release(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event)
{
	ARG_UNUSED(binding);
	ARG_UNUSED(event);

	if (atomic_dec(&scroll_holds) == 1) {
		uconsole_trackball_reset_motion();
	}
	return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api scroll_api = {
	.binding_pressed = scroll_press,
	.binding_released = scroll_release,
};

BEHAVIOR_DT_DEFINE(DT_NODELABEL(scroll_hold), NULL, NULL, NULL, NULL, POST_KERNEL,
		   CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &scroll_api);

static void capture_interval(struct axis_timing *timing, uint32_t now)
{
	uint32_t previous = atomic_set(&timing->last_step_ms, now);

	if (now != previous) {
		uint32_t interval = previous ? now - previous : SLOW_INTERVAL_MS;
		atomic_set(&timing->interval_ms, MIN(interval, SLOW_INTERVAL_MS));
	}
}

static void capture_steps(const struct device *port, struct gpio_callback *callback,
			  gpio_port_pins_t pins)
{
	ARG_UNUSED(port);
	ARG_UNUSED(callback);

	if (uconsole_is_locked()) {
		return;
	}

	uint32_t now = k_uptime_get_32();
	uint32_t previous = atomic_set(&last_step_ms, now);

	uconsole_backlight_activity(now);

	if (!previous || now - previous >= RESET_MS) {
		atomic_set(&motion_restarted, 1);
	}

	if (pins & (BIT(sensors[LEFT].pin) | BIT(sensors[RIGHT].pin))) {
		capture_interval(&horizontal_timing, now);
	}
	if (pins & (BIT(sensors[UP].pin) | BIT(sensors[DOWN].pin))) {
		capture_interval(&vertical_timing, now);
	}

	if (pins & BIT(sensors[LEFT].pin)) {
		atomic_dec(&horizontal_steps);
	}
	if (pins & BIT(sensors[RIGHT].pin)) {
		atomic_inc(&horizontal_steps);
	}
	if (pins & BIT(sensors[UP].pin)) {
		atomic_dec(&vertical_steps);
	}
	if (pins & BIT(sensors[DOWN].pin)) {
		atomic_inc(&vertical_steps);
	}

	k_work_schedule(&report_work, K_MSEC(REPORT_MS));
}

static int trackball_init(const struct device *dev)
{
	gpio_port_pins_t mask = 0;
	int result;

	ARG_UNUSED(dev);

	for (size_t i = 0; i < ARRAY_SIZE(sensors); i++) {
		if (!gpio_is_ready_dt(&sensors[i])) {
			return -ENODEV;
		}
		result = gpio_pin_configure_dt(&sensors[i], GPIO_INPUT);
		if (result < 0) {
			return result;
		}
		mask |= BIT(sensors[i].pin);
	}

	gpio_init_callback(&sensor_callback, capture_steps, mask);
	result = gpio_add_callback(sensors[LEFT].port, &sensor_callback);
	if (result < 0) {
		return result;
	}

	for (size_t i = 0; i < ARRAY_SIZE(sensors); i++) {
		result = gpio_pin_interrupt_configure_dt(&sensors[i], GPIO_INT_EDGE_BOTH);
		if (result < 0) {
			while (i > 0) {
				gpio_pin_interrupt_configure_dt(&sensors[--i], GPIO_INT_DISABLE);
			}
			gpio_remove_callback(sensors[LEFT].port, &sensor_callback);
			return result;
		}
	}

	return 0;
}

DEVICE_DT_DEFINE(TRACKBALL_NODE, trackball_init, NULL, NULL, NULL,
		 POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEVICE, NULL);
