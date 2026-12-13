#ifndef CHEN_CONTROL_SAFETY_H
#define CHEN_CONTROL_SAFETY_H
#include <stdbool.h>
#include <stdint.h>
#include "faults.h"

/* Control authority and safety state machine, V1.5.0ES.
 *
 *   BOOT -> SELF_TEST -> STANDBY <-> {LOCAL_ACTIVE, REMOTE_ACTIVE}
 *                            \-> FAULT / ESTOP (latched)
 *
 * ES keeps the same shape as the vehicle build with three deliberate
 * simplifications:
 *   - no pack voltage input: the bench cannot measure the traction battery, so
 *     there is nothing to gate on and nothing is pretended
 *   - no relay contact feedback: power is a *command*, `power_verified` is false
 *   - the e-stop contact is required (it is part of the bench chain)
 *
 * Rules that the rest of the firmware relies on:
 *   - only the control task may change motion, authority or the power request
 *   - arming needs a fresh physical re-enable after boot, any hard fault, an
 *     e-stop, an explicit stop or a link loss
 *   - command windows come from parameters and are reported in the status
 *   - a new session id is issued on every arm, so a replayed frame cannot move
 *     the robot and a reconnect never resumes an old command
 */
typedef enum {
    BOOT, SELF_TEST, STANDBY, LOCAL_ACTIVE, REMOTE_ACTIVE, FAULT, ESTOP
} SafetyState;

typedef enum { OWNER_NONE, OWNER_LOCAL, OWNER_BLE, OWNER_PC } Owner;

/* Link supervision stages (V3.2 §6.7). */
enum { LINK_OK = 0, LINK_DEGRADED = 1, LINK_LOST = 2 };

typedef struct {
    bool estop;              /* true = emergency stop asserted (contact open) */
    bool estop_monitored;    /* false only when the build has no e-stop input */
    bool interlocks_valid;   /* wiring/interlock chain proven closed */
    bool ble_link;           /* BLE transport considered healthy */
    bool ble_connected;      /* BLE transport initialised */
    uint32_t reported_faults;
} SafetyInputs;

typedef struct {
    SafetyState state;
    Owner owner;
    uint32_t faults;
    uint32_t session;
    uint32_t last_motion_ms;
    uint32_t last_arm_ms;
    uint32_t last_servo_ms;
    uint32_t reenable_ms;
    uint32_t link_lost_ms;
    uint16_t seq;
    int16_t left, right;
    uint16_t servo_us;
    uint16_t motion_timeout_ms;   /* applied from the parameter block */
    uint16_t servo_timeout_ms;
    bool have_seq;
    bool servo_valid;
    bool motion_permitted;
    bool reenable_ok;
    bool reenable_required;
    bool link_watch;
    bool want_power;
    uint8_t link_stage;
    uint32_t arm_count, trip_count;
} Safety;

void safety_begin(Safety *s);
/* Faults found before the first tick (watchdog reset, bad parameter block). */
void safety_note_boot_faults(Safety *s, uint32_t faults);
void safety_self_test(Safety *s, bool passed);
/* Physical re-enable (PE3): clears hard faults, returns to STANDBY and arms the
 * single-use confirmation window. Refused while the e-stop is asserted. */
bool safety_reenable(Safety *s, bool estop_ok, bool interlocks_ok, uint32_t now);
/* Command windows, normally refreshed from the parameter block. */
void safety_set_timeouts(Safety *s, uint16_t motion_ms, uint16_t servo_ms);
/* Latch a hard fault: power cut, motion disarmed, re-enable required. */
void safety_trip(Safety *s, uint32_t faults);
/* Latch a soft fault: motion disarmed, power may stay closed. */
void safety_soft_fault(Safety *s, uint32_t faults);
void safety_stop(Safety *s);
void safety_step(Safety *s, SafetyInputs in, uint32_t now);

bool safety_arm(Safety *s, SafetyInputs in, Owner owner, bool local_ack, uint32_t now);
void safety_disarm(Safety *s);
bool safety_motion(Safety *s, SafetyInputs in, Owner owner, uint32_t session,
                   uint16_t seq, int16_t left, int16_t right, uint32_t now);
bool safety_servo(Safety *s, SafetyInputs in, Owner owner, uint32_t session,
                  uint16_t pulse_us, uint32_t now);

bool safety_active(const Safety *s);
bool safety_want_power(const Safety *s);
uint8_t safety_link_stage(const Safety *s);
const char *safety_state_name(SafetyState state);
const char *owner_name(Owner owner);

#endif
