#define DT_DRV_COMPAT clockworkpi_uconsole_backlight

#include "backlight.h"
#include "lock.h"

#include <zephyr/device.h>
#include <zephyr/drivers/led.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>
#include <zmk/events/position_state_changed.h>

#define IDLE_MS 5000
#define FADE_OUT_MS 2000
#define FADE_STEP_MS 4
#define FULL_LIGHTNESS 1000

static const struct pwm_dt_spec backlight_pwm = PWM_DT_SPEC_GET(DT_CHILD(DT_DRV_INST(0), keys));
static K_MUTEX_DEFINE(backlight_lock);
static atomic_t last_activity;
static atomic_t held_keys;
static atomic_t enabled;
static atomic_t dimmed;

static uint32_t selected_level;
static uint32_t lightness;

static int write_lightness(void)
{
	uint32_t level = lightness;

	if (level > 0 && level < selected_level) {
		/* Ease the PWM duty cycle during the fade. Keep the chosen level at full strength. */
		uint32_t fraction = level * FULL_LIGHTNESS / selected_level;
		uint32_t cubic = level * fraction * fraction / (FULL_LIGHTNESS * FULL_LIGHTNESS);
		level = (level + 7 * cubic) / 8;
	}

	return pwm_set_pulse_dt(&backlight_pwm, (uint64_t)backlight_pwm.period * level / FULL_LIGHTNESS);
}

static void update_fade(struct k_work *work)
{
	k_mutex_lock(&backlight_lock, K_FOREVER);

	if (uconsole_is_locked() && lightness != 0) {
		lightness = 0;
		write_lightness();
	}
	if (selected_level == 0 || uconsole_is_locked()) {
		k_mutex_unlock(&backlight_lock);
		return;
	}

	uint32_t idle_for = k_uptime_get_32() - (uint32_t)atomic_get(&last_activity);
	bool held = atomic_get(&held_keys) > 0;
	uint32_t next = selected_level;

	if (!held && idle_for >= IDLE_MS) {
		uint32_t fade_time = MIN(idle_for - IDLE_MS, FADE_OUT_MS);

		next = selected_level * (FADE_OUT_MS - fade_time) / FADE_OUT_MS;
	}

	atomic_set(&dimmed, next < selected_level);
	if (next != lightness) {
		lightness = next;
		write_lightness();
	}

	if (!held && idle_for < IDLE_MS) {
		k_work_schedule(k_work_delayable_from_work(work), K_MSEC(IDLE_MS - idle_for));
	} else if (!held && lightness > 0) {
		k_work_schedule(k_work_delayable_from_work(work), K_MSEC(FADE_STEP_MS));
	}

	k_mutex_unlock(&backlight_lock);
}

static K_WORK_DELAYABLE_DEFINE(fade_work, update_fade);

void uconsole_backlight_activity(uint32_t now)
{
	atomic_set(&last_activity, now);
	if (atomic_get(&enabled)) {
		if (atomic_get(&dimmed)) {
			k_work_reschedule(&fade_work, K_NO_WAIT);
		} else {
			k_work_schedule(&fade_work, K_NO_WAIT);
		}
	}
}

void uconsole_backlight_lock_changed(void)
{
	atomic_set(&last_activity, k_uptime_get_32());
	k_work_reschedule(&fade_work, K_NO_WAIT);
}

static int position_changed(const zmk_event_t *event)
{
	const struct zmk_position_state_changed *position = as_zmk_position_state_changed(event);

	if (position->state) {
		atomic_inc(&held_keys);
	} else if (atomic_get(&held_keys) > 0) {
		atomic_dec(&held_keys);
	}

	uconsole_backlight_activity(k_uptime_get_32());
	return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(uconsole_backlight, position_changed);
ZMK_SUBSCRIPTION(uconsole_backlight, zmk_position_state_changed);

static int set_brightness(const struct device *dev, uint32_t led, uint8_t brightness)
{
	ARG_UNUSED(dev);

	if (led != 0 || brightness > 100) {
		return -EINVAL;
	}

	k_mutex_lock(&backlight_lock, K_FOREVER);
	selected_level = brightness * (FULL_LIGHTNESS / 100);
	lightness = uconsole_is_locked() ? 0 : selected_level;
	atomic_set(&last_activity, k_uptime_get_32());
	atomic_clear(&dimmed);
	atomic_set(&enabled, brightness > 0);
	int result = write_lightness();

	if (brightness > 0 && !uconsole_is_locked()) {
		k_work_reschedule(&fade_work, K_MSEC(IDLE_MS));
	} else {
		k_work_cancel_delayable(&fade_work);
	}
	k_mutex_unlock(&backlight_lock);

	return result;
}

static int backlight_on(const struct device *dev, uint32_t led)
{
	return set_brightness(dev, led, 100);
}

static int backlight_off(const struct device *dev, uint32_t led)
{
	return set_brightness(dev, led, 0);
}

static int backlight_init(const struct device *dev)
{
	ARG_UNUSED(dev);

	return pwm_is_ready_dt(&backlight_pwm) ? 0 : -ENODEV;
}

static DEVICE_API(led, backlight_api) = {
	.on = backlight_on,
	.off = backlight_off,
	.set_brightness = set_brightness,
};

DEVICE_DT_INST_DEFINE(0, backlight_init, NULL, NULL, NULL, POST_KERNEL,
		      CONFIG_LED_INIT_PRIORITY, &backlight_api);
