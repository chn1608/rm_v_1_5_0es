#ifndef CHEN_CONFIG_PROFILE_H
#define CHEN_CONFIG_PROFILE_H

/* Build profiles, V1.5.0ES.
 *
 *   SIM  host or MCU with mock devices, never drives a real pin
 *   ES   the bench engineering sample of this project: real buses, real
 *        outputs, emergency stop required, no vehicle-only assumptions
 *   RUN  reserved for the vehicle build; this project does not ship it
 *
 * The ES bench keeps the same protection chain as the vehicle build minus the
 * parts that need hardware it does not have (no pack voltage measurement, no
 * relay contact feedback). A missing protection is reported as missing, never
 * assumed to be present.
 */
#define CHEN_SIM 1
#define CHEN_ES 2
#define CHEN_RUN 3

#ifndef CHEN_PROFILE
#error Select CHEN_PROFILE=1 (SIM) or 2 (ES)
#endif
#if CHEN_PROFILE < CHEN_SIM || CHEN_PROFILE > CHEN_RUN
#error Unknown build profile
#endif

/* Scheduling periods. The control loop is the safety heartbeat; every other
 * task may slip but this one must keep its deadline. */
#define CHEN_CONTROL_PERIOD_MS 5u
#define CHEN_COMM_PERIOD_MS 5u
#define CHEN_HMI_PERIOD_MS 20u
#define CHEN_TELEMETRY_PERIOD_MS 50u
#define CHEN_DIAG_PERIOD_MS 1000u

/* Command validity windows (V3.2 §6.3). Both are also exposed as parameters so
 * the operator can tighten them without a rebuild; these are the defaults. */
#define CHEN_MOTION_TIMEOUT_MS 200u
#define CHEN_SERVO_TIMEOUT_MS 300u
#define CHEN_FRAME_TIMEOUT_MS 100u

/* Two stage link supervision (V3.2 §6.7 items 2 and 3). */
#define CHEN_LINK_DEGRADE_MS 500u
#define CHEN_LINK_LOST_MS 10000u
#define CHEN_LINK_TIMEOUT_MS 500u

/* A physical re-enable press authorises exactly one arming session. */
#define CHEN_REENABLE_WINDOW_MS 60000u

/* Task health and the independent watchdog. */
#define CHEN_HEALTH_CONTROL_MS 30u
#define CHEN_HEALTH_COMM_MS 60u
#define CHEN_HEALTH_HMI_MS 150u
#define CHEN_HEALTH_TELEMETRY_MS 300u
#define CHEN_HEALTH_DIAG_MS 2500u
#define CHEN_IWDG_TIMEOUT_MS 500u
#define CHEN_TASK_DEADLINE_MS 20u

/* Serial links. */
#define CHEN_DEBUG_BAUD 115200u
#define CHEN_BLE_BAUD 115200u

/* Stack sizes in words (4 bytes each). */
#define CHEN_STACK_CONTROL 512u
#define CHEN_STACK_COMM 512u
#define CHEN_STACK_HMI 1024u
#define CHEN_STACK_TELEMETRY 384u
#define CHEN_STACK_DIAG 384u

/* Priorities: numeric value is the FreeRTOS priority, higher runs first. */
#define CHEN_PRIO_CONTROL 5u
#define CHEN_PRIO_COMM 4u
#define CHEN_PRIO_TELEMETRY 2u
#define CHEN_PRIO_DIAG 1u
#define CHEN_PRIO_HMI 1u

/* Request/reply rings between the communication task and the control task.
 * STOP does not travel through these rings (it has its own latch), so a full
 * ring can never delay a stop. */
#define CHEN_REQUEST_RING 16u
#define CHEN_REPLY_RING 16u

/* Age after which a queued motion request is discarded instead of applied:
 * a command that waited longer than its own validity window is stale. */
#define CHEN_REQUEST_MAX_AGE_MS 200u

#endif
