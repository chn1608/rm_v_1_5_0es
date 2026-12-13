#ifndef CHEN_CONFIG_PARAMS_H
#define CHEN_CONFIG_PARAMS_H
#include <stdbool.h>
#include <stdint.h>

/* Central parameter block, V1.5.0ES.
 *
 * Three classes (see docs/ARCHITECTURE.md):
 *   PARAM_RUNTIME  may be changed while running
 *   PARAM_SAFETY   only with motion stopped and local maintenance authority
 *   PARAM_CAL      calibration values, require a stopped, unpowered machine
 *
 * Values are integers with explicit units so no float ABI crosses the protocol.
 * The ADC gain is "millivolts per raw count, times 1000" for the PC4 divider.
 *
 * ES does not have pack voltage monitoring, so the V1.5.0 vbat_min/vbat_max and
 * the k1/k2 calibration entries are gone; their absence is deliberate and
 * documented rather than left as dead knobs.
 */
typedef enum {
    PARAM_TELEMETRY_MS = 0,
    PARAM_MOTOR_LIMIT,
    PARAM_MOTOR_RAMP,
    PARAM_REVERSAL_TICKS,
    PARAM_SERVO_CENTER_US,
    PARAM_SERVO_MIN_US,
    PARAM_SERVO_MAX_US,
    PARAM_SERVO_SLEW_US,
    PARAM_MOTION_TIMEOUT_MS,
    PARAM_SERVO_TIMEOUT_MS,
    PARAM_LINK_TIMEOUT_MS,
    PARAM_ARM_REQUIRE_LOCAL,
    PARAM_VIN_GAIN_MILLI,
    PARAM_VIN_OFFSET_MV,
    PARAM_SPEED_LOOP,
    PARAM_MOTOR_MAX_RPM,
    PARAM_PID_KP,
    PARAM_PID_KI,
    PARAM_PID_KD,
    PARAM_STALL_PWM,
    PARAM_STALL_MS,
    PARAM_COUNT
} ParamId;

typedef enum { PARAM_RUNTIME, PARAM_SAFETY, PARAM_CAL } ParamClass;

typedef struct {
    const char *name;
    int32_t minimum;
    int32_t maximum;
    int32_t fallback;
    ParamClass klass;
    const char *unit;
} ParamInfo;

typedef struct {
    int32_t value[PARAM_COUNT];
    uint32_t revision;   /* incremented on every accepted write */
    uint32_t crc;        /* over the value array, for NVM integrity */
} Params;

void params_defaults(Params *params);
const ParamInfo *params_info(ParamId id);
bool params_range_ok(ParamId id, int32_t value);
bool params_get(const Params *params, ParamId id, int32_t *value);
bool params_set(Params *params, ParamId id, int32_t value, bool stopped);
uint32_t params_block_crc(const Params *params);
bool params_self_check(const Params *params);
void params_reset(Params *params);
int params_index(const char *name);

#endif
