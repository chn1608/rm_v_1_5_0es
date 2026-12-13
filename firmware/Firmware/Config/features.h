#ifndef CHEN_CONFIG_FEATURES_H
#define CHEN_CONFIG_FEATURES_H

/* Hardware feature switches, V1.5.0ES.
 *
 * A feature is about *capability*, not permission:
 *
 *   - compiled in  -> the driver and the control path exist and run
 *   - fitted       -> the wiring/part is physically present (V3.2)
 *   - safe to run  -> the safety machine allows output right now
 *   - authorised   -> the operator armed the machine (re-enable + ARM)
 *
 * Enabling a feature never bypasses the safety chain, and a sensor that does not
 * exist stays 0 instead of being faked.
 */
#include "profile.h"

/* TB6612 bridge + LD-220MG servo output stage. Output still requires the ES
 * profile, a healthy e-stop chain and an armed session. */
#ifndef CHEN_FEATURE_ACTUATION
#define CHEN_FEATURE_ACTUATION 1
#endif
#ifndef CHEN_FEATURE_LCD
#define CHEN_FEATURE_LCD 1
#endif
#ifndef CHEN_FEATURE_LCD_KEY
#define CHEN_FEATURE_LCD_KEY 1
#endif
#ifndef CHEN_FEATURE_BLE
#define CHEN_FEATURE_BLE 1
#endif
#ifndef CHEN_FEATURE_PC_UART
#define CHEN_FEATURE_PC_UART 1
#endif
/* PC4 is the board VIN divider. In ES the board is fed from the ST-Link logic
 * supply and the external pack is not connected to VIN, so PC4 says nothing
 * about the pack. It is sampled for diagnostics only and never authorises
 * motion. */
#ifndef CHEN_FEATURE_BATTERY_ADC
#define CHEN_FEATURE_BATTERY_ADC 1
#endif
/* No shunt, no INA on this carrier: reported as absent. */
#ifndef CHEN_FEATURE_CURRENT_SENSOR
#define CHEN_FEATURE_CURRENT_SENSOR 0
#endif
/* V3.2 C01-C09: PA4/PA6 are only on the camera connector, so there is no K1/K2
 * voltage channel at all. With the pins floating the old code reported "closed"
 * all the time - a false value that is worse than no value. Removed. */
#ifndef CHEN_FEATURE_RELAY_FEEDBACK
#define CHEN_FEATURE_RELAY_FEEDBACK 0
#endif
/* LD-220MG is a plain PWM servo: no position wire. */
#ifndef CHEN_FEATURE_SERVO_FEEDBACK
#define CHEN_FEATURE_SERVO_FEEDBACK 0
#endif
/* 1:90 hall TT motors, A/B on PB4/PB5 (TIM3) and PB6/PB7 (TIM4). */
#ifndef CHEN_FEATURE_ENCODER
#define CHEN_FEATURE_ENCODER 1
#endif
/* LA38 2NC second contact on PE2. Required by the ES profile. */
#ifndef CHEN_FEATURE_ESTOP_INPUT
#define CHEN_FEATURE_ESTOP_INPUT 1
#endif
/* Parameter block persisted in flash sector 7, CRC protected. */
#ifndef CHEN_FEATURE_PARAM_NVM
#define CHEN_FEATURE_PARAM_NVM 1
#endif
/* BMI088 on SPI2, self-checked by WHO_AM_I. Not a prerequisite for anything. */
#ifndef CHEN_FEATURE_IMU
#define CHEN_FEATURE_IMU 1
#endif
/* Independent watchdog with task health gating. */
#ifndef CHEN_FEATURE_IWDG
#define CHEN_FEATURE_IWDG 1
#endif

/* Feature bitmap reported in the VERSION reply so a host can see what the
 * running image actually contains instead of trusting a document. */
#define CHEN_FEATURE_BIT_ACTUATION 0x000001u
#define CHEN_FEATURE_BIT_ENCODER 0x000002u
#define CHEN_FEATURE_BIT_ESTOP 0x000004u
#define CHEN_FEATURE_BIT_RELAY_FB 0x000008u
#define CHEN_FEATURE_BIT_PARAM_NVM 0x000010u
#define CHEN_FEATURE_BIT_IWDG 0x000020u
#define CHEN_FEATURE_BIT_CURRENT 0x000040u
#define CHEN_FEATURE_BIT_SERVO_FB 0x000080u
#define CHEN_FEATURE_BIT_BLE 0x000100u
#define CHEN_FEATURE_BIT_PC_UART 0x000200u
#define CHEN_FEATURE_BIT_LCD 0x000400u
#define CHEN_FEATURE_BIT_KEY 0x000800u
#define CHEN_FEATURE_BIT_IMU 0x001000u
#define CHEN_FEATURE_BIT_INPUT_ADC 0x002000u

#define CHEN_FEATURE_BITS \
    ((CHEN_FEATURE_ACTUATION ? CHEN_FEATURE_BIT_ACTUATION : 0u) | \
     (CHEN_FEATURE_ENCODER ? CHEN_FEATURE_BIT_ENCODER : 0u) | \
     (CHEN_FEATURE_ESTOP_INPUT ? CHEN_FEATURE_BIT_ESTOP : 0u) | \
     (CHEN_FEATURE_RELAY_FEEDBACK ? CHEN_FEATURE_BIT_RELAY_FB : 0u) | \
     (CHEN_FEATURE_PARAM_NVM ? CHEN_FEATURE_BIT_PARAM_NVM : 0u) | \
     (CHEN_FEATURE_IWDG ? CHEN_FEATURE_BIT_IWDG : 0u) | \
     (CHEN_FEATURE_CURRENT_SENSOR ? CHEN_FEATURE_BIT_CURRENT : 0u) | \
     (CHEN_FEATURE_SERVO_FEEDBACK ? CHEN_FEATURE_BIT_SERVO_FB : 0u) | \
     (CHEN_FEATURE_BLE ? CHEN_FEATURE_BIT_BLE : 0u) | \
     (CHEN_FEATURE_PC_UART ? CHEN_FEATURE_BIT_PC_UART : 0u) | \
     (CHEN_FEATURE_LCD ? CHEN_FEATURE_BIT_LCD : 0u) | \
     (CHEN_FEATURE_LCD_KEY ? CHEN_FEATURE_BIT_KEY : 0u) | \
     (CHEN_FEATURE_IMU ? CHEN_FEATURE_BIT_IMU : 0u) | \
     (CHEN_FEATURE_BATTERY_ADC ? CHEN_FEATURE_BIT_INPUT_ADC : 0u))

/* Real actuation is compiled in only when the output stage is present and the
 * build is not the simulated one. SIM must never drive a pin. */
#if CHEN_PROFILE == CHEN_SIM
#define CHEN_REAL_OUTPUTS 0
#else
#define CHEN_REAL_OUTPUTS CHEN_FEATURE_ACTUATION
#endif

#endif
