#if defined(RG_TARGET_ODROID_GO)
#include "targets/odroid-go.h"
#elif defined(RG_TARGET_MRGC_G32)
#include "targets/mrgc-g32.h"
#elif defined(RG_TARGET_QTPY_GAMER)
#include "targets/qtpy-gamer.h"
#elif defined(RG_TARGET_RETRO_ESP32)
#include "targets/retro-esp32.h"
#elif defined(RG_TARGET_SDL2)
#include "targets/sdl2.h"
#else
#warning "No target defined. Defaulting to ODROID-GO."
#include "targets/odroid-go.h"
#define RG_TARGET_ODROID_GO
#endif

// #ifndef RG_ENABLE_NETPLAY
// #define RG_ENABLE_NETPLAY 0
// #endif

// #ifndef RG_ENABLE_PROFILING
// #define RG_ENABLE_PROFILING 0
// #endif

// This is the base task priority used for system tasks.
// It should be higher than user tasks but lower than esp-idf's tasks.
#ifndef RG_TASK_PRIORITY
#define RG_TASK_PRIORITY 10
#endif

#ifndef RG_APP_LAUNCHER
#define RG_APP_LAUNCHER "launcher"
#endif

#ifndef RG_APP_FACTORY
#define RG_APP_FACTORY NULL
#endif

#ifndef RG_PATH_MAX
#define RG_PATH_MAX 255
#endif

#ifndef RG_BUILD_TIME
// 2020-01-31 00:00:00, first retro-go commit :)
#define RG_BUILD_TIME 1580446800
#endif

#ifndef RG_BUILD_USER
#define RG_BUILD_USER "ducalex"
#endif

#ifndef RG_RECOVERY_BTN
#define RG_RECOVERY_BTN RG_KEY_ANY
#endif

// D-pad ADC thresholds (RG_GAMEPAD_DRIVER 1), a direction is pressed when the reading is above its value.
#ifndef RG_GAMEPAD_ADC_UP
#define RG_GAMEPAD_ADC_UP 3072
#endif

#ifndef RG_GAMEPAD_ADC_DOWN
#define RG_GAMEPAD_ADC_DOWN 1024
#endif

#ifndef RG_GAMEPAD_ADC_LEFT
#define RG_GAMEPAD_ADC_LEFT 3072
#endif

#ifndef RG_GAMEPAD_ADC_RIGHT
#define RG_GAMEPAD_ADC_RIGHT 1024
#endif

#ifndef RG_BATTERY_CALC_PERCENT
#define RG_BATTERY_CALC_PERCENT(raw) (100)
#endif

#ifndef RG_BATTERY_CALC_VOLTAGE
#define RG_BATTERY_CALC_VOLTAGE(raw) (0)
#endif

#ifndef RG_GPIO_LED
#define RG_GPIO_LED (-1)
#endif
