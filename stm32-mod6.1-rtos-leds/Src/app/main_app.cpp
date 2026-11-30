#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include "led/led.h"
#include "main.h"
#include "printf/usb_printf.h"
#include "task.h"
#include <stdio.h>

#define LED_GPIO_PORT GPIOA
#define LED_GPIO_CLK_ENABLE() __HAL_RCC_GPIOA_CLK_ENABLE()
#define LED1_GPIO_PIN GPIO_PIN_1
#define LED2_GPIO_PIN GPIO_PIN_2
#define LED3_GPIO_PIN GPIO_PIN_3

namespace {
struct LedSettings {
  const char *name;
  Led led;
  TickType_t period;
  bool on;
};

static LedSettings led1_cfg{"Led1", Led(LED_GPIO_PORT, LED1_GPIO_PIN),
                            pdMS_TO_TICKS(200)};
static LedSettings led2_cfg{"Led2", Led(LED_GPIO_PORT, LED2_GPIO_PIN),
                            pdMS_TO_TICKS(500)};
static LedSettings led3_cfg{"Led3", Led(LED_GPIO_PORT, LED3_GPIO_PIN),
                            pdMS_TO_TICKS(1000)};
} // namespace

void led_task(void *arg) {
  auto led = static_cast<LedSettings *>(arg);
  TickType_t last_wake = xTaskGetTickCount();

  while (1) {
    vTaskDelayUntil(&last_wake, led->period);
    led->on = !led->on;
    led->on ? led->led.on() : led->led.off();
    printf("%s is %s\r\n", led->name, led->on ? "on" : "off");
  }
}

extern "C" void main_cpp() {
  LED_GPIO_CLK_ENABLE();
  // /* Перед налаштуванням виходів початковий стан усіх LED — вимкнено. */
  HAL_GPIO_WritePin(LED_GPIO_PORT,
                    LED1_GPIO_PIN | LED2_GPIO_PIN | LED3_GPIO_PIN,
                    GPIO_PIN_RESET);

  GPIO_InitTypeDef gpio = {};
  gpio.Pin = LED1_GPIO_PIN | LED2_GPIO_PIN | LED3_GPIO_PIN;
  gpio.Mode = GPIO_MODE_OUTPUT_PP;
  gpio.Pull = GPIO_NOPULL;
  gpio.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_GPIO_PORT, &gpio);

  // /* Створюємо отримувача першим, щоб його handle був готовий для
  // відправника.
  //    Розмір стеку xTaskCreate задано у словах, а не в байтах. */
  if (xTaskCreate(led_task, "ledTask1", 192U, &led1_cfg, tskIDLE_PRIORITY + 1U,
                  nullptr) != pdPASS) {
    printf("[ERROR] Failed to create %s task\r\n", led1_cfg.name);
    Error_Handler();
  }

  if (xTaskCreate(led_task, "ledTask2", 192U, &led2_cfg, tskIDLE_PRIORITY + 1U,
                  nullptr) != pdPASS) {
    printf("[ERROR] Failed to create %s task\r\n", led2_cfg.name);
    Error_Handler();
  }

  if (xTaskCreate(led_task, "ledTask3", 192U, &led3_cfg, tskIDLE_PRIORITY + 1U,
                  nullptr) != pdPASS) {
    printf("[ERROR] Failed to create %s task\r\n", led3_cfg.name);
    Error_Handler();
  }
}
