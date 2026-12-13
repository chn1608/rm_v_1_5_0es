#ifndef CHEN_SERVICE_SNAPSHOT_H
#define CHEN_SERVICE_SNAPSHOT_H
#include <stdbool.h>
#include <stdint.h>
#include "devices.h"
#include "safety.h"

/* One authoritative status structure. The LCD, the PC telemetry and the BLE
 * status reply all read this same shape so the three terminals can never
 * disagree about what the robot is doing.
 *
 * ES differences from the vehicle build:
 *   - no pack voltage reading: `battery_mv` stays absent forever, because PC4
 *     measures the board VIN rail, which is the ST-Link supply here
 *   - `vin_mv` is a diagnostic conversion of PC4, never an authorisation input
 *   - `power_verified` is always false: the board has no contact feedback
 *   - `relay_cmd[]` records the software intent on PE1/PE0, not the contacts
 */
typedef struct {
    uint32_t now_ms;
    uint32_t uptime_s;
    SafetyState state;
    Owner owner;
    uint32_t faults;
    uint32_t session;
    uint32_t arm_count;

    /* Commands actually handed to the actuators. */
    bool motion_permitted;
    int16_t left_cmd;        /* permille */
    int16_t right_cmd;       /* permille */
    int16_t left_out;        /* permille after ramp */
    int16_t right_out;
    uint16_t servo_us;       /* commanded pulse */
    int32_t servo_mdeg;      /* commanded angle */

    /* Measurements; check `.source` and `.valid` before displaying. */
    Reading battery_mv;      /* pack: always absent in ES */
    Reading vin_mv;          /* PC4 board VIN, diagnostic only */
    Reading current_ma;      /* no hardware */
    Reading wheel_rpm[2];    /* hall encoders, TIM3/TIM4 */
    Reading servo_feedback_mdeg;
    uint16_t key_raw;
    bool key_valid;

    /* Power stage: intent, not evidence. */
    bool power_requested;    /* relay sequence finished (K1+K2 commanded) */
    bool power_verified;     /* always false: no contact feedback exists */
    bool relay_cmd[2];       /* PE1/PE0 output level */

    bool estop_active;       /* true = e-stop chain open */
    bool estop_monitored;    /* false only in SIM */
    bool reenable_ok;
    bool encoder_ok;
    bool speed_loop;
    bool nvm_ok;
    bool iwdg_ok;
    uint16_t stall_ms;
    uint8_t link_stage;

    /* BMI088: presence, freshness and raw counts are separate facts. */
    bool imu_ok;             /* device answered WHO_AM_I */
    bool imu_valid;          /* the last read succeeded */
    uint16_t imu_age_ms;
    int16_t imu_accel[3];
    int16_t imu_gyro[3];
    int16_t imu_temp_centi;

    /* Link and health counters. */
    uint32_t good_frames;
    uint32_t bad_frames;
    uint32_t crc_errors;
    uint32_t timeouts;
    uint32_t dropped_tx;
    uint32_t loop_max_us;
    uint16_t stack_min_free;
    uint8_t health_mask;
    uint8_t reset_cause;
    uint16_t boot_count;
    bool ble_link;
    uint8_t ble_pins;   /* bit0 LINK, bit1 STA (raw module pins) */
    bool pc_link;
} Snapshot;

/* Status layout 2 (same 48 byte layout as V1.5.0). In ES the two relay voltage
 * fields at offsets 40 and 42 carry SNAPSHOT_ABSENT_MV (0xFFFF) because the
 * channels do not exist; a real reading never reaches that value with the 36.3 V
 * full scale. */
#define SNAPSHOT_STATUS_BYTES 48u
#define SNAPSHOT_STATUS_LAYOUT 2u
#define SNAPSHOT_HEALTH_BYTES 20u
#define SNAPSHOT_ABSENT_MV 0xFFFFu

/* Status flags, byte 3. bit6/bit7 stay 0 in ES: no contact evidence. */
#define SNAP_FLAG_MOTION 0x01u
#define SNAP_FLAG_BATTERY 0x02u
#define SNAP_FLAG_CURRENT 0x04u
#define SNAP_FLAG_POWER 0x08u
#define SNAP_FLAG_BLE 0x10u
#define SNAP_FLAG_PC 0x20u
#define SNAP_FLAG_K1 0x40u
#define SNAP_FLAG_K2 0x80u

/* Status flags 2, byte 46. */
#define SNAP_FLAG2_ESTOP 0x01u
#define SNAP_FLAG2_REENABLE 0x02u
#define SNAP_FLAG2_ENCODER 0x04u
#define SNAP_FLAG2_LINK_DEGRADED 0x08u
#define SNAP_FLAG2_LINK_LOST 0x10u
#define SNAP_FLAG2_IWDG 0x20u
#define SNAP_FLAG2_SPEED_LOOP 0x40u
#define SNAP_FLAG2_NVM 0x80u

/* Health mask bits, in task order. */
#define SNAP_HEALTH_CONTROL 0x01u
#define SNAP_HEALTH_COMM 0x02u
#define SNAP_HEALTH_HMI 0x04u
#define SNAP_HEALTH_TELEMETRY 0x08u
#define SNAP_HEALTH_DIAG 0x10u

void snapshot_clear(Snapshot *s);
void snapshot_encode_status(const Snapshot *s, uint8_t out[SNAPSHOT_STATUS_BYTES]);
void snapshot_encode_health(const Snapshot *s, uint8_t out[SNAPSHOT_HEALTH_BYTES]);

#endif
