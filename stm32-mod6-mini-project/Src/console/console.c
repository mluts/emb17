#include "console/console.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* 63 characters plus NUL: longer lines are rejected. */
#define CONSOLE_LINE_SIZE 64

static uint32_t console_commands_len = 0;
static ConsoleCommandDef console_commands[32];

static void console_prompt(void) {
  printf("> ");
  // NOTE: stdout is line-buffered and the prompt has no newline
  fflush(stdout);
}

static void console_run_cmd(const char *line) {
  for (size_t i = 0; i < console_commands_len; i++) {
    const char *cmd = console_commands[i].cmd;
    const uint32_t cmd_len = strlen(cmd);

    if (cmd != NULL && strncmp(line, cmd, strlen(cmd)) == 0 &&
        (line[cmd_len] == '\0' || isspace(line[cmd_len]))) {
      console_commands[i].f(line);
      console_prompt();
      return;
    }
  }
  printf("\r\nUnknown command: \"%s\"\r\n", line);
  console_prompt();
}

///
/// @brief Collect bytes into lines and run the first matching command fn
///
/// @param data: received bytes
/// @param len: number of bytes in data
///
void console_feed(const uint8_t *data, size_t len) {
  static char line[CONSOLE_LINE_SIZE];
  static size_t line_len;
  static bool overflow;
  static bool prev_cr;

  for (size_t i = 0; i < len; i++) {
    const char c = (char)data[i];

    // NOTE: a terminal's CR LF is one line end, not a line plus an empty one
    if (c == '\n' && prev_cr) {
      prev_cr = false;
      continue;
    }
    prev_cr = (c == '\r');

    if (c == '\r' || c == '\n') {
      line[line_len] = '\0';

      if (overflow) {
        printf("\r\nerror: line too long (max %u characters)\r\n",
               CONSOLE_LINE_SIZE - 1);
        console_prompt();
      } else if (line_len == 0) {
        console_prompt();
      } else {
        console_run_cmd(line);
      }

      line_len = 0;
      overflow = false;
    } else if (line_len < sizeof(line) - 1) {
      line[line_len++] = c;
    } else {
      overflow = true;
    }
  }
}

///
/// @brief Add new command to be run
///
/// @param cmd: string matched against console input
/// @param f: function to be called when string matched against input
///
void console_add_command(const char *cmd, ConsoleCommandFn f) {
  console_commands[console_commands_len++] = (ConsoleCommandDef){cmd, f};
}
