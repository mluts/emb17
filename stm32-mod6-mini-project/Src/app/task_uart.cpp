#include <cstdio>

#include "main.h"
#include "app/app_rtos.h"
#include "app/app_types.h"
#include "console/console.h"

/* Bytes taken from rx_sb per wake-up; the rest stay buffered for the next read. */
#define RX_CHUNK 16U
/* Longest command run (a full EEPROM read or erase) plus margin. */
#define CMD_DONE_TIMEOUT_MS 10000U

static uint8_t rx_byte;

static void rx_arm(void)
{
  HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance != USART1)
  {
    return;
  }

  BaseType_t woken = pdFALSE;
  /* NOTE: a full stream buffer drops the byte; the console then rejects that line. */
  xStreamBufferSendFromISR(rx_sb, &rx_byte, 1, &woken);
  rx_arm();
  portYIELD_FROM_ISR(woken);
}

/* An overrun ends the interrupt reception; start it again. */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1)
  {
    rx_arm();
  }
}

/* Hands the command to the Manager and waits until the Manager or Logger finishes it,
   so the console prints the prompt only after the command's output. */
static void run_cmd(ConsoleCmd cmd)
{
  AppEvent ev = {};
  ev.type = EV_CMD;
  ev.cmd = cmd;

  /* NOTE: drops a "done" left over from a command that timed out earlier. */
  ulTaskNotifyTake(pdTRUE, 0);

  if (xQueueSend(manager_q, &ev, 0) != pdTRUE)
  {
    printf("\r\nerror: system busy, try again\r\n");
    return;
  }

  if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(CMD_DONE_TIMEOUT_MS)) == 0U)
  {
    printf("\r\nerror: command timed out\r\n");
  }
}

static void add_commands(void)
{
  console_add_command("status", [](const char *) { run_cmd(CMD_STATUS); });
  console_add_command("log on", [](const char *) { run_cmd(CMD_LOG_ON); });
  console_add_command("log off", [](const char *) { run_cmd(CMD_LOG_OFF); });
  console_add_command("flush", [](const char *) { run_cmd(CMD_FLUSH); });
  console_add_command("read", [](const char *) { run_cmd(CMD_READ); });
  console_add_command("erase", [](const char *) { run_cmd(CMD_ERASE); });
}

void task_uart(void *arg)
{
  add_commands();

  /* NOTE: armed here, not in app_init(), so the first byte finds rx_sb and a running
     scheduler. */
  rx_arm();

  for (;;)
  {
    uint8_t buf[RX_CHUNK];
    const size_t n = xStreamBufferReceive(rx_sb, buf, sizeof(buf), portMAX_DELAY);
    console_feed(buf, n);
  }
}
