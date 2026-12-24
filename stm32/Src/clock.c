#include "clock.h"

#include "stm32f303xc.h"

static volatile uint32_t milliseconds = 0;

/* Runs every millisecond and advances the clock. */
void SysTick_Handler(void)
{
    milliseconds++;
}

/* Turns on the floating-point unit and starts the millisecond clock. */
void clock_init(void)
{
    SCB->CPACR |= (3UL << (10 * 2)) | (3UL << (11 * 2));
    __DSB();
    __ISB();
    SysTick_Config(SYSTEM_CLOCK_HZ / 1000);
}

/* Returns the number of milliseconds since start-up. */
uint32_t clock_ms(void)
{
    return milliseconds;
}
