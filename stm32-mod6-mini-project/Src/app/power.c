#include "app/power.h"

#include "FreeRTOS.h"
#include "main.h"

/* Written only by the idle task (inside the sleep hooks), read by the Manager. */
static volatile uint32_t sleep_count;

/* Called by the idle task with interrupts masked, right before WFI. */
void app_pre_sleep(uint32_t *expected_idle_ticks)
{
  /* NOTE: TIM10 is the HAL timebase and interrupts at 1 kHz; left running it would
     end every sleep after 1 ms. */
  HAL_SuspendTick();
  sleep_count++;
}

/* Called by the idle task right after WFI returns. */
void app_post_sleep(uint32_t *expected_idle_ticks)
{
  HAL_ResumeTick();
}

uint32_t app_sleep_count(void)
{
  return sleep_count;
}
