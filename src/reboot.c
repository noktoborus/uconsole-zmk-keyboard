#include <soc.h>
#include <zephyr/init.h>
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

void sys_arch_reboot(int type)
{
	ARG_UNUSED(type);

	clear_bootloader_flag();
	NVIC_SystemReset();
}
