#ifndef APP_LOG_RECORD_H
#define APP_LOG_RECORD_H

#include <stdbool.h>
#include <stdint.h>

#include "app/app_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Length of one EEPROM record: "NNN DD.MM HH:MM STT.TC HH% PPPP\n", no NUL. */
#define LOG_RECORD_LEN 32U

/*
 * Formats a snapshot as one record. out receives LOG_RECORD_LEN characters
 * plus a NUL; only the first LOG_RECORD_LEN bytes go to the EEPROM.
 * The caller checks snap->rtc_ok and snap->env_ok first.
 * Returns false when a value overflows its field (e.g. temperature beyond +-99.9 C);
 * out is then cut short and must not be stored.
 */
bool log_record_format(const Snapshot *snap, uint32_t seq, char out[LOG_RECORD_LEN + 1U]);

#ifdef __cplusplus
}
#endif

#endif /* APP_LOG_RECORD_H */
