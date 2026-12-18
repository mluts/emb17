#ifndef APP_POWER_H
#define APP_POWER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Number of tickless-idle sleeps since boot. */
uint32_t app_sleep_count(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_POWER_H */
