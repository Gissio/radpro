/*
 * Rad Pro
 * Power management
 *
 * (C) 2022-2026 Gissio
 *
 * License: MIT
 */

#if !defined(POWER_H)
#define POWER_H

#include <stdbool.h>
#include <stdint.h>

#include "../ui/menu.h"

#if defined(BATTERY_REMOVABLE) || defined(USB_AUTOPOWER_ON)
#define POWER_MENU
#endif

#if defined(POWER_MENU)
extern const Menu powerMenu;
#endif

void initPower(bool value);

void setPowerEnabled(bool value);
bool isUSBPowered(void);
bool isBatteryCharging(void);

bool wasResetByWatchdog(void);
void clearResetFlags(void);

void boot(void);
void powerOn(void);
void powerOff(void);
void powerOffWithBatteryIndicator(bool batteryIndicator);
bool isPoweredOn(void);

void updatePowerState(void);

float getBatteryVoltage(void);
uint8_t getBatteryLevel(void);


#endif
