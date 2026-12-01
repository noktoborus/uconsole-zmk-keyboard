#define DT_DRV_COMPAT clockworkpi_uconsole_trackball

#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>
#include <zmk/keymap.h>

enum direction {
	LEFT,
	RIGHT,
	UP,
	DOWN,
	DIRECTION_COUNT,
};

#define TRACKBALL_NODE DT_DRV_INST(0)

#define SENSOR_SPEC(node_id, property, index) GPIO_DT_SPEC_GET_BY_IDX(node_id, property, index),

static const struct gpio_dt_spec sensors[] = {
	DT_FOREACH_PROP_ELEM(TRACKBALL_NODE, direction_gpios, SENSOR_SPEC)
};

BUILD_ASSERT(ARRAY_SIZE(sensors) == DIRECTION_COUNT);

static atomic_t horizontal_steps;
static atomic_t vertical_steps;
static struct gpio_callback sensor_callback;

static int32_t pointer_gain(int32_t x, int32_t y)
{
	if (zmk_keymap_layer_active(DT_NODE_CHILD_IDX(DT_NODELABEL(fn_layer))) ||
	    zmk_keymap_layer_active(DT_NODE_CHILD_IDX(DT_NODELABEL(scroll_layer)))) {
		return 1;
	}

	if (zmk_keymap_layer_active(DT_NODE_CHILD_IDX(DT_NODELABEL(precision_layer)))) {
		return 2;
	}

	/* Use the faster axis to apply the same gain in both directions. */
	int32_t speed = MAX(MAX(x, -x), MAX(y, -y));

	return CLAMP(speed + 1, 2, 8);
}

static void report_steps(struct k_work *work)
{
	const struct device *dev = DEVICE_DT_GET(TRACKBALL_NODE);
	int32_t x = atomic_set(&horizontal_steps, 0);
	int32_t y = atomic_set(&vertical_steps, 0);
	int32_t gain = pointer_gain(x, y);

	ARG_UNUSED(work);

	if (x != 0) {
		input_report_rel(dev, INPUT_REL_X, x * gain, y == 0, K_FOREVER);
	}
	if (y != 0) {
		input_report_rel(dev, INPUT_REL_Y, y * gain, true, K_FOREVER);
	}
}

static K_WORK_DELAYABLE_DEFINE(report_work, report_steps);

static void capture_steps(const struct device *port, struct gpio_callback *callback,
			  gpio_port_pins_t pins)
{
	ARG_UNUSED(port);
	ARG_UNUSED(callback);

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

	k_work_schedule(&report_work, K_MSEC(8));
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
		 POST_KERNEL, CONFIG_INPUT_INIT_PRIORITY, NULL);
