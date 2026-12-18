#ifndef APP_APP_RTOS_H
#define APP_APP_RTOS_H

#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "stream_buffer.h"
#include "task.h"
#include "timers.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Created in app_init() before the scheduler starts; never deleted. */
extern QueueHandle_t manager_q;     /* AppEvent x8: timer, Clock, Sensor, UART -> Manager */
extern QueueHandle_t display_q;     /* Snapshot x1 mailbox: Manager -> Display */
extern QueueHandle_t latest_q;      /* Snapshot x1 mailbox: Manager -> Logger (peek) */
extern QueueHandle_t logger_q;      /* LogCmd x4: Manager -> Logger */
extern StreamBufferHandle_t rx_sb;  /* USART1 RX ISR -> UART task */
extern SemaphoreHandle_t i2c_mutex; /* one I2C1 device operation at a time */
extern TimerHandle_t tick_timer;    /* 1000 ms, posts EV_TICK */

/* Longest wait for i2c_mutex; on timeout the device operation counts as failed. */
#define I2C_MUTEX_TIMEOUT_MS 300U

extern TaskHandle_t manager_task;
extern TaskHandle_t clock_task;
extern TaskHandle_t sensor_task;
extern TaskHandle_t uart_task;
extern TaskHandle_t display_task;
extern TaskHandle_t logger_task;

void task_manager(void *arg);
void task_clock(void *arg);
void task_sensor(void *arg);
void task_uart(void *arg);
void task_display(void *arg);
void task_logger(void *arg);

#ifdef __cplusplus
}
#endif

#endif /* APP_APP_RTOS_H */
