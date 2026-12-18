#ifndef CONSOLE_H
#define CONSOLE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <stdint.h>

typedef void (*ConsoleCommandFn)(const char *);

typedef struct {
  const char *cmd;
  ConsoleCommandFn f;
} ConsoleCommandDef;

/* Feeds received bytes; each CR or LF ends a line and runs the first matching
   command, then prints the prompt. */
void console_feed(const uint8_t *data, size_t len);
void console_add_command(const char *cmd, ConsoleCommandFn f);

#ifdef __cplusplus
}
#endif

#endif /* CONSOLE_H */
