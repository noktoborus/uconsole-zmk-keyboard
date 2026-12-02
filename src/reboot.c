#include <soc.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

static int clear_bootloader_flag(void)
{
	RCC->APB1ENR |= RCC_APB1ENR_PWREN | RCC_APB1ENR_BKPEN;
	(void)RCC->APB1ENR;
	uint32_t write_access = PWR->CR & PWR_CR_DBP;
	PWR->CR |= PWR_CR_DBP;
	(void)PWR->CR;

	/* Maple uses this backup register to request a forced DFU session. */
	BKP->DR10 = 0;
	(void)BKP->DR10;
	if (write_access == 0) {
		PWR->CR &= ~PWR_CR_DBP;
	}
	return 0;
}

SYS_INIT(clear_bootloader_flag, POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT);

static int disconnect_maple_usb(void)
{
	const struct device *gpio = DEVICE_DT_GET(DT_NODELABEL(gpioa));
	int ret = gpio_pin_configure(gpio, 12, GPIO_OUTPUT_LOW | GPIO_OPEN_DRAIN);

	if (ret != 0) {
		return ret;
	}
	/* Drop D+ before USB starts so the host discards the Maple descriptors. */
	k_msleep(50);
	return gpio_pin_configure(gpio, 12, GPIO_INPUT);
}

SYS_INIT(disconnect_maple_usb, APPLICATION, 90);

void sys_arch_reboot(int type)
{
	ARG_UNUSED(type);

	clear_bootloader_flag();
	NVIC_SystemReset();
}
