#ifndef APP_APP_H
#define APP_APP_H

#ifdef __cplusplus
extern "C" {
#endif

/* Call after osKernelInitialize() and before osKernelStart(). */
void app_init(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_APP_H */
