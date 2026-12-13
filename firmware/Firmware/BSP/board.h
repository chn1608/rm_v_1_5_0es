#ifndef CHEN_BSP_BOARD_H
#define CHEN_BSP_BOARD_H
#include <stdbool.h>
#include <stdint.h>
#include "devices.h"

/* Board support: clocks, safe defaults, PWM, analog, encoders, watchdog and the
 * two serial links. Nothing above this layer touches a register.
 *
 * ES has no relay contact feedback and no pack voltage channel; the analogue
 * front end is the board VIN divider (diagnostic) plus the key ladder.
 */

/* Reset causes recorded across a reset (RTC backup registers). */
#define BOARD_RST_POWER 0x01u
#define BOARD_RST_PIN 0x02u
#define BOARD_RST_IWDG 0x04u
#define BOARD_RST_WWDG 0x08u
#define BOARD_RST_SOFT 0x10u
#define BOARD_RST_BOR 0x20u
#define BOARD_RST_FAULT 0x40u
#define BOARD_RST_LPWR 0x80u

void board_clock_init(void);
/* Drives every actuator pin to its safe state before anything else runs. */
void board_safe_defaults(void);
/* Park with all outputs off. Never returns. Keeps feeding the watchdog so the
 * board stays parked instead of rebooting forever. */
void board_fatal(void) __attribute__((noreturn));
/* Drop outputs, record the reason and reset; after three consecutive panics the
 * board parks instead. */
void board_panic(uint32_t reason) __attribute__((noreturn));
/* Immediate, sequence-free removal of every actuator output (fault paths). */
void board_power_cut_now(void);

bool board_pwm_init(void);
bool board_analog_init(void);
bool board_encoder_init(void);
bool board_imu_init(void);
bool board_links_init(void);

void board_motor_set(int16_t left, int16_t right);
void board_motor_off(void);
void board_motor_enable(bool enable);
bool board_motor_enabled(void);
void board_servo_set(uint16_t pulse_us);
bool board_power_set(bool enable);
/* True when the relay sequence has finished (K1 and K2 commanded closed). This
 * is a command state, not evidence: see docs/HARDWARE_INTERFACE.md. */
bool board_power_ready(void);
bool board_power_closed(void);
bool board_pwm_ready(void);
bool board_analog_ready(void);
bool board_encoder_ready(void);
/* Signed count difference since the previous call. The hardware counter is
 * left free running: clearing it after a read loses the edges that arrive in
 * between, which is exactly the racing window the review flagged. */
int16_t board_encoder_delta(unsigned wheel);
int32_t board_encoder_total(unsigned wheel);
void board_encoder_reset_total(void);
bool board_estop_healthy(void);
bool board_reenable_pressed(void);

/* PC4 board VIN, diagnostic only (it is the logic rail in ES). */
bool board_analog_vin(Reading *out);
/* Two point calibration of the VIN divider. */
bool board_analog_set_cal(unsigned channel, int32_t gain_milli, int32_t offset_mv);
void board_analog_refresh(void);
bool board_analog_key(uint16_t *counts);

/* Returns false when the independent watchdog could not be started. */
bool board_iwdg_start(uint32_t timeout_ms);
void board_iwdg_feed(void);
bool board_iwdg_running(void);
void board_iwdg_hold(uint32_t max_ms);
bool board_iwdg_held(void);
void board_iwdg_tick(void);

uint32_t board_reset_cause(void);
uint32_t board_boot_count(void);
void board_boot_mark_healthy(void);
void board_persist(uint32_t slot, uint32_t value);
uint32_t board_recall(uint32_t slot);

void board_cycles_init(void);
uint32_t board_cycles(void);
uint32_t board_cycles_to_us(uint32_t cycles);

Transport board_pc_transport(void);
bool board_pc_ready(void);
Transport board_ble_transport(void);
bool board_ble_ready(void);
bool board_ble_linked(void);
bool board_ble_sta(void);

#endif
