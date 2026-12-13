/* Host unit tests for V1.5.0ES.
 *
 * These run the pure modules (no HAL, no FreeRTOS) on the build machine and are
 * the regression gate for the protocol, the safety machine, the motion shaping
 * and the parameter block. They prove behaviour, not hardware: anything that
 * needs a pin is listed as "bench pending" in docs/TEST_REPORT.md.
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "board_config.h"
#include "chassis.h"
#include "debug_service.h"
#include "features.h"
#include "keys.h"
#include "param_store.h"
#include "params.h"
#include "pid.h"
#include "product.h"
#include "profile.h"
#include "protocol.h"
#include "safety.h"
#include "servo_ctrl.h"
#include "snapshot.h"
#include "speed_loop.h"

/* ------------------------------------------------------------------ frames */

static Frame captured;
static unsigned frames;
static void on_frame(void *context, const Frame *frame)
{
    (void)context;
    captured = *frame;
    ++frames;
}

static void test_protocol(void)
{
    Frame f = {.type = MSG_STATUS, .sequence = 0x1234u, .length = 3u,
               .payload = {0x11u, 0x22u, 0x33u}};
    uint8_t wire[PROTOCOL_FRAME_MAX];
    const size_t size = protocol_encode(&f, wire, sizeof(wire));
    assert(size == 12u);
    assert(wire[0] == 0xA5u && wire[1] == 0x5Au && wire[2] == PROTOCOL_VERSION);
    assert(protocol_crc(wire + 2, size - 4u) == protocol_u16(wire + size - 2u));

    Parser parser = {0};
    frames = 0;
    for (size_t i = 0; i < size; ++i) protocol_feed(&parser, wire[i], 10u + (uint32_t)i, on_frame, NULL);
    assert(frames == 1u);
    assert(captured.type == MSG_STATUS && captured.sequence == 0x1234u);
    assert(parser.good == 1u);

    /* Leading noise is skipped without being counted as a damaged frame. */
    parser = (Parser){0};
    frames = 0;
    const uint8_t noise[] = {0x00u, 0xA5u, 0x11u, 0xFFu};
    for (size_t i = 0; i < sizeof(noise); ++i) protocol_feed(&parser, noise[i], 100u, on_frame, NULL);
    for (size_t i = 0; i < size; ++i) protocol_feed(&parser, wire[i], 200u + (uint32_t)i, on_frame, NULL);
    assert(frames == 1u && parser.bad == 0u);

    /* Corrupted CRC is rejected, not delivered. */
    parser = (Parser){0};
    frames = 0;
    uint8_t broken[sizeof(wire)];
    memcpy(broken, wire, size);
    broken[size - 1u] ^= 0xFFu;
    for (size_t i = 0; i < size; ++i) protocol_feed(&parser, broken[i], 300u + (uint32_t)i, on_frame, NULL);
    assert(frames == 0u && parser.bad > 0u);

    /* Two frames glued together, then a half frame that must expire. */
    parser = (Parser){0};
    frames = 0;
    for (size_t i = 0; i < size; ++i) protocol_feed(&parser, wire[i], 400u, on_frame, NULL);
    for (size_t i = 0; i < size; ++i) protocol_feed(&parser, wire[i], 400u, on_frame, NULL);
    assert(frames == 2u);
    protocol_feed(&parser, wire[0], 500u, on_frame, NULL);
    protocol_feed(&parser, wire[1], 500u + CHEN_FRAME_TIMEOUT_MS + 1u, on_frame, NULL);
    assert(parser.expired == 1u);

    /* Re-synchronisation: garbage, then a valid frame inside the buffer. */
    parser = (Parser){0};
    frames = 0;
    for (unsigned i = 0; i < 7u; ++i) protocol_feed(&parser, 0x5Au, 600u, on_frame, NULL);
    for (size_t i = 0; i < size; ++i) protocol_feed(&parser, wire[i], 700u + (uint32_t)i, on_frame, NULL);
    assert(frames == 1u);
}

/* ------------------------------------------------------------------ params */

static void test_params(void)
{
    Params p;
    params_defaults(&p);
    assert(params_self_check(&p));
    assert((unsigned)PARAM_COUNT == 21u);

    int32_t value = 0;
    assert(params_get(&p, PARAM_TELEMETRY_MS, &value) && value == (int32_t)CHEN_TELEMETRY_PERIOD_MS);
    assert(!params_get(&p, PARAM_COUNT, &value));

    /* Both command windows are parameters, not constants. */
    assert(params_set(&p, PARAM_MOTION_TIMEOUT_MS, 150, true));
    assert(params_set(&p, PARAM_SERVO_TIMEOUT_MS, 250, true));
    assert(!params_set(&p, PARAM_MOTION_TIMEOUT_MS, 2000, true));

    /* Runtime values may change while moving, safety values may not. */
    assert(params_set(&p, PARAM_TELEMETRY_MS, 100, false));
    assert(!params_set(&p, PARAM_MOTOR_LIMIT, 500, false));
    assert(params_set(&p, PARAM_MOTOR_LIMIT, 500, true));
    assert(!params_set(&p, PARAM_MOTOR_LIMIT, 5000, true));

    /* Coupled servo limits are rejected when they would invert the travel. */
    assert(!params_set(&p, PARAM_SERVO_MIN_US, 1600, true));
    assert(params_set(&p, PARAM_SERVO_MIN_US, 600, true));
    assert(params_self_check(&p));

    /* ES has no pack voltage entries at all. */
    assert(params_index("vbat_min_mv") == -1);
    assert(params_index("k1_gain_milli") == -1);
    assert(params_index("vin_gain_milli") == (int)PARAM_VIN_GAIN_MILLI);

    Params bad = p;
    bad.value[PARAM_TELEMETRY_MS] = 999;
    assert(!params_self_check(&bad));

    params_reset(&p);
    assert(p.revision == 0u);
    assert(p.value[PARAM_MOTOR_LIMIT] == BOARD_MOTOR_LIMIT_PERMILLE);
}

/* -------------------------------------------------------------- param store */

static void test_param_store(void)
{
    Params p;
    params_defaults(&p);
    assert(params_set(&p, PARAM_MOTOR_LIMIT, 700, true));

    uint8_t record[PARAM_STORE_BYTES];
    assert(param_store_build(&p, record) == PARAM_STORE_BYTES);
    assert(protocol_u32(record) == PARAM_STORE_MAGIC);
    /* ES records carry version 2 so a vehicle image cannot load them. */
    assert(protocol_u32(record + 4) == PARAM_STORE_VERSION);
    assert(PARAM_STORE_VERSION == 2u);

    Params loaded;
    assert(param_store_parse(record, &loaded));
    assert(loaded.value[PARAM_MOTOR_LIMIT] == 700);

    record[40] ^= 0x01u;
    assert(!param_store_parse(record, &loaded));

    /* A record that passes the CRC but holds an out of range value is refused. */
    params_defaults(&p);
    (void)param_store_build(&p, record);
    record[16 + (unsigned)PARAM_MOTOR_LIMIT * 4u] = 0xFFu;
    record[16 + (unsigned)PARAM_MOTOR_LIMIT * 4u + 1u] = 0xFFu;
    const uint32_t crc_offset = PARAM_STORE_BYTES - 8u;
    uint32_t hash = 2166136261u;
    for (unsigned i = 0; i < crc_offset; ++i) {
        hash ^= record[i];
        hash *= 16777619u;
    }
    protocol_put_u32(record + crc_offset, hash);
    assert(!param_store_parse(record, &loaded));

    /* A version 1 record (vehicle build) must not load here. */
    (void)param_store_build(&p, record);
    protocol_put_u32(record + 4, 1u);
    hash = 2166136261u;
    for (unsigned i = 0; i < crc_offset; ++i) {
        hash ^= record[i];
        hash *= 16777619u;
    }
    protocol_put_u32(record + crc_offset, hash);
    assert(!param_store_parse(record, &loaded));

    /* Without flash the driver reports failure instead of pretending. */
    assert(!param_store_save(&p));
}

/* ----------------------------------------------------------------- product */

static void test_product(void)
{
    uint8_t record[PRODUCT_RECORD_BYTES];
    assert(product_encode(record) == PRODUCT_RECORD_BYTES);
    assert(memcmp(record, "V150ES", 6) == 0);
    assert(record[8] == PRODUCT_KIND_ES);
    assert(record[9] == PRODUCT_HW_V32);
    assert(record[10] == (uint8_t)CHEN_PROFILE);
    assert(product_is_es());
    assert(strcmp(product_name(), "V1.5.0ES") == 0);
}

/* ------------------------------------------------------------------ safety */

static SafetyInputs healthy(void)
{
    SafetyInputs in = {0};
    in.interlocks_valid = true;
    in.ble_link = true;
    in.ble_connected = true;
    in.estop = false;
    in.estop_monitored = true;
    return in;
}

static Safety armed_remote(void)
{
    Safety s;
    safety_begin(&s);
    safety_self_test(&s, true);
    assert(safety_reenable(&s, true, true, 50u));
    assert(safety_arm(&s, healthy(), OWNER_BLE, true, 100u));
    return s;
}

static void test_safety_arm(void)
{
    Safety s;
    safety_begin(&s);
    assert(s.state == SELF_TEST);
    safety_self_test(&s, true);
    assert(s.state == STANDBY);

    SafetyInputs in = healthy();
    assert(!safety_arm(&s, in, OWNER_BLE, true, 100u));   /* no re-enable yet */
    assert(safety_reenable(&s, true, true, 110u));
    assert(!safety_arm(&s, in, OWNER_PC, true, 120u));    /* PC may never drive */
    assert(safety_arm(&s, in, OWNER_BLE, true, 120u));
    assert(s.state == REMOTE_ACTIVE && s.owner == OWNER_BLE);
    assert(!s.reenable_ok);                                /* single use */
    const uint32_t session = s.session;

    assert(!safety_arm(&s, in, OWNER_LOCAL, true, 130u));  /* already active */

    assert(safety_motion(&s, in, OWNER_BLE, session, 1u, 300, -300, 140u));
    assert(s.left == 300 && s.right == -300);
    assert(!safety_motion(&s, in, OWNER_BLE, session, 1u, 400, 400, 150u));
    assert(!safety_motion(&s, in, OWNER_BLE, session, 2u, 2000, 0, 160u));
    assert(!safety_motion(&s, in, OWNER_BLE, session + 1u, 3u, 100, 100, 170u));

    /* The e-stop contact is required in ES: an open contact latches ESTOP. */
    SafetyInputs opened = healthy();
    opened.estop = true;
    safety_step(&s, opened, 180u);
    assert(s.state == ESTOP && (s.faults & FAULT_ESTOP) != 0u);
    assert(!safety_reenable(&s, false, true, 190u));
    assert(safety_reenable(&s, true, true, 200u));
    assert(s.state == STANDBY);
}

static void test_safety_timeouts(void)
{
    Safety s = armed_remote();
    SafetyInputs in = healthy();
    /* A tighter window applies immediately. */
    safety_set_timeouts(&s, 100u, 50u);
    assert(s.motion_timeout_ms == 100u && s.servo_timeout_ms == 50u);
    assert(safety_motion(&s, in, OWNER_BLE, s.session, 1u, 100, 100, 100u));
    safety_step(&s, in, 100u + 101u);
    assert((s.faults & FAULT_TIMEOUT) != 0u);
    assert(!safety_active(&s));
    assert(s.state == STANDBY);
    assert(s.want_power);           /* the link is still supervised */

    /* Clamped inputs are ignored instead of being applied blindly. */
    safety_set_timeouts(&s, 0u, 0u);
    assert(s.motion_timeout_ms == 100u && s.servo_timeout_ms == 50u);
}

static void test_safety_servo(void)
{
    Safety s = armed_remote();
    SafetyInputs in = healthy();
    assert(safety_servo(&s, in, OWNER_BLE, s.session, 1800u, 120u));
    assert(s.servo_us == 1800u && s.servo_valid);
    assert(!safety_servo(&s, in, OWNER_BLE, s.session, 4000u, 130u));

    uint16_t seq = 0u;
    for (uint32_t t = 150u; t <= 590u; t += 100u) {
        assert(safety_motion(&s, in, OWNER_BLE, s.session, ++seq, 50, 50, t));
    }
    safety_step(&s, in, 600u);
    assert(!s.servo_valid);
    assert(s.servo_us == 1800u);        /* holds the last pulse */
    assert(safety_active(&s));          /* chassis session untouched */
    assert((s.faults & (FAULT_TIMEOUT | FAULT_LINK)) == 0u);
}

static void test_safety_link(void)
{
    Safety s = armed_remote();
    SafetyInputs in = healthy();
    const uint32_t session = s.session;
    assert(safety_motion(&s, in, OWNER_BLE, session, 1u, 200, 200, 120u));

    SafetyInputs lost = healthy();
    lost.ble_link = false;
    safety_step(&s, lost, 700u);
    assert(safety_link_stage(&s) == LINK_DEGRADED);
    assert(!safety_active(&s));
    assert(s.want_power);

    safety_step(&s, lost, 700u + CHEN_LINK_LOST_MS - 1u);
    assert(safety_link_stage(&s) == LINK_DEGRADED);

    safety_step(&s, lost, 700u + CHEN_LINK_LOST_MS);
    assert(safety_link_stage(&s) == LINK_LOST);
    assert(s.state == FAULT && (s.faults & FAULT_LINK) != 0u);
    assert(!s.want_power);

    assert(safety_reenable(&s, true, true, 21000u));
    assert(safety_arm(&s, healthy(), OWNER_BLE, true, 21010u));
    assert(s.session == session + 1u);
}

/* A STOP must drop authority regardless of who sent it and without a queue. */
static void test_safety_stop(void)
{
    Safety s = armed_remote();
    safety_stop(&s);
    assert(s.state == STANDBY);
    assert(s.owner == OWNER_NONE);
    assert(!s.want_power);
    assert(s.reenable_required);
    assert(!safety_arm(&s, healthy(), OWNER_BLE, true, 500u));
}

/* ----------------------------------------------------------------- chassis */

static void test_chassis(void)
{
    Chassis c;
    chassis_init(&c, 1000, 100, 5u);
    assert(chassis_update(&c, 0, 0, true));
    for (unsigned i = 0; i < 20u; ++i) assert(chassis_update(&c, 500, 0, true));
    assert(chassis_wheel(&c, 0) == 500 && chassis_wheel(&c, 1) == 500);

    for (unsigned i = 0; i < 20u; ++i) assert(chassis_update(&c, 800, 400, true));
    assert(chassis_wheel(&c, 0) <= 1000 && chassis_wheel(&c, 1) >= -1000);
    assert(chassis_wheel(&c, 0) > chassis_wheel(&c, 1));

    chassis_init(&c, 1000, 200, 3u);
    for (unsigned i = 0; i < 10u; ++i) chassis_update(&c, 600, 0, true);
    chassis_update(&c, -600, 0, true);
    assert(chassis_wheel(&c, 0) >= 0);
    for (unsigned i = 0; i < 4u; ++i) chassis_update(&c, -600, 0, true);
    assert(chassis_wheel(&c, 0) == 0);
    for (unsigned i = 0; i < 10u; ++i) chassis_update(&c, -600, 0, true);
    assert(chassis_wheel(&c, 0) < 0);

    assert(chassis_update(&c, 500, 0, false));
    assert(chassis_wheel(&c, 0) == 0 && chassis_wheel(&c, 1) == 0);
}

static void test_stall_guard(void)
{
    Chassis c;
    chassis_init(&c, 1000, 100, 0u);
    chassis_configure_stall(&c, 700u, 500u, 10000u, 5000u);

    uint32_t now = 0u;
    for (unsigned i = 0; i < 120u && !chassis_stall_tripped(&c); ++i) {
        now += 5u;
        (void)chassis_set_wheels_at(&c, 1000, 1000, true, now);
    }
    assert(chassis_stall_tripped(&c));
    assert(chassis_wheel(&c, 0) == 0 && chassis_wheel(&c, 1) == 0);

    chassis_stall_release(&c, now);
    assert(!chassis_stall_tripped(&c));

    for (unsigned i = 0; i < 4000u; ++i) {
        now += 5u;
        (void)chassis_set_wheels_at(&c, 300, 300, true, now);
    }
    assert(!chassis_stall_tripped(&c));
}

/* -------------------------------------------------------------------- servo */

static void test_servo(void)
{
    ServoCal cal = {.min_mdeg = -90000, .center_mdeg = 0, .max_mdeg = 90000,
                    .min_us = 500, .center_us = 1500, .max_us = 2500};
    assert(servo_cal_valid(&cal));
    ServoCtrl s;
    assert(servo_init(&s, &cal, 8u));
    assert(servo_output_us(&s) == 1500u);
    assert(servo_target(&s, 45000));
    servo_step(&s);
    assert(servo_output_us(&s) == 1508u);
    for (unsigned i = 0; i < 200u; ++i) servo_step(&s);
    assert(servo_output_us(&s) == 2000u);
    assert(servo_target(&s, 999999));
    assert(servo_command_mdeg(&s) == 90000);

    /* A calibrated narrow range maps exactly through the three points. */
    ServoCal narrow = {.min_mdeg = -45000, .center_mdeg = 0, .max_mdeg = 45000,
                       .min_us = 1000, .center_us = 1500, .max_us = 2000};
    assert(servo_init(&s, &narrow, 50u));
    assert(servo_target(&s, 45000));
    for (unsigned i = 0; i < 100u; ++i) servo_step(&s);
    assert(servo_output_us(&s) == 2000u);

    ServoCal inverted = cal;
    inverted.center_us = 400u;
    assert(!servo_cal_valid(&inverted));
}

static void test_pid(void)
{
    Pid pid;
    assert(pid_configure(&pid, 1000, 0, 0, -1000, 1000));
    assert(pid_update(&pid, 100, 0, 10u) == 100);
    assert(pid_configure(&pid, 5000, 5000, 0, -100, 100));
    for (unsigned i = 0; i < 100u; ++i) assert(pid_update(&pid, 1000, 0, 10u) == 100);
    assert(!pid_configure(&pid, 1, 1, 1, 10, 10));
}

static void test_speed_loop(void)
{
    SpeedLoop loop;
    speed_loop_init(&loop, false, 150, 1000, 1200, 400, 0);
    assert(speed_loop_step(&loop, 400, 0, true, 20u) == 400);   /* passthrough */

    speed_loop_init(&loop, true, 150, 1000, 1000, 0, 0);
    assert(speed_loop_step(&loop, 500, 0, false, 20u) == 500);  /* no measurement */
    assert(speed_loop_step(&loop, 500, 0, true, 20u) == 75);    /* 75 rpm set point */
    assert(speed_loop_step(&loop, 500, 75, true, 20u) == 0);
    assert(speed_loop_step(&loop, 0, 0, true, 20u) == 0);
}

/* --------------------------------------------------------------------- keys */

static void test_keys(void)
{
    assert(key_classify_raw(0) == KEY_CENTER);
    assert(key_classify_raw(816) == KEY_RIGHT);
    assert(key_classify_raw(1635) == KEY_LEFT);
    assert(key_classify_raw(2457) == KEY_UP);
    assert(key_classify_raw(3279) == KEY_DOWN);
    assert(key_classify_raw(4000) == KEY_NONE);
    assert(key_classify_raw(1200) == KEY_NONE);

    KeyFilter f = {0};
    Key event = KEY_NONE;
    assert(!key_update(&f, KEY_UP, 0u, &event));
    assert(key_update(&f, KEY_UP, 50u, &event) && event == KEY_UP);
    assert(!key_update(&f, KEY_UP, 200u, &event));
    assert(!key_update(&f, KEY_NONE, 220u, &event));
    assert(key_update(&f, KEY_NONE, 300u, &event) && event == KEY_NONE);
}

/* ---------------------------------------------------------------- snapshot */

static void test_snapshot(void)
{
    Snapshot s;
    snapshot_clear(&s);
    s.state = REMOTE_ACTIVE;
    s.owner = OWNER_BLE;
    s.left_cmd = -250;
    s.servo_us = 1750u;
    s.servo_mdeg = -45000;
    s.vin_mv = (Reading){5000, 0, DATA_UNCALIBRATED, true};
    s.wheel_rpm[0] = (Reading){-120, 0, DATA_MEASURED, true};
    s.faults = FAULT_LINK;
    s.power_requested = true;
    s.power_verified = false;
    s.uptime_s = 42u;
    s.health_mask = 0x1Fu;
    s.iwdg_ok = true;
    s.imu_ok = true;
    s.imu_valid = true;
    s.imu_temp_centi = 3150;

    uint8_t out[SNAPSHOT_STATUS_BYTES];
    snapshot_encode_status(&s, out);
    assert(SNAPSHOT_STATUS_BYTES == 48u);
    assert(out[0] == SNAPSHOT_STATUS_LAYOUT);
    assert(out[1] == (uint8_t)REMOTE_ACTIVE);
    assert((out[3] & SNAP_FLAG_POWER) != 0u);
    /* No contact feedback: the K1/K2 flag bits stay clear even while commanded. */
    assert((out[3] & (SNAP_FLAG_K1 | SNAP_FLAG_K2)) == 0u);
    /* Pack voltage is absent, so bit1 stays clear and offset 16 is zero. */
    assert((out[3] & SNAP_FLAG_BATTERY) == 0u);
    assert(protocol_u16(out + 16) == 0u);
    assert(out[34] == (uint8_t)DATA_ABSENT);
    /* The removed relay channels are reported with the explicit sentinel. */
    assert(protocol_u16(out + 40) == SNAPSHOT_ABSENT_MV);
    assert(protocol_u16(out + 42) == SNAPSHOT_ABSENT_MV);
    assert(protocol_u16(out + 44) == 0u);
    assert((out[46] & SNAP_FLAG2_IWDG) == 0u);      /* bit set only on fault */
    assert(out[47] == 0x1Fu);

    /* Watchdog fault is visible in flags2 bit5. */
    s.iwdg_ok = false;
    snapshot_encode_status(&s, out);
    assert((out[46] & SNAP_FLAG2_IWDG) != 0u);

    uint8_t health[SNAPSHOT_HEALTH_BYTES];
    snapshot_encode_health(&s, health);
    assert(SNAPSHOT_HEALTH_BYTES == 20u);
    assert(health[16] == 0x1Fu);
}

/* ------------------------------------------------------------ debug service */

static void test_debug(void)
{
    Params params;
    params_defaults(&params);
    Safety safety;
    safety_begin(&safety);
    safety_self_test(&safety, true);
    Snapshot snap;
    snapshot_clear(&snap);
    snap.now_ms = 1000u;
    snap.imu_ok = true;
    snap.imu_valid = true;

    DebugService svc;
    debug_init(&svc, &params, &safety, &snap);

    Frame request = {0}, reply = {0};

    assert(debug_is_inline(MSG_STATUS));
    assert(debug_is_inline(MSG_PRODUCT));
    assert(!debug_is_inline(MSG_ARM));
    assert(debug_changes_params(MSG_PARAM_SET));
    assert(!debug_changes_params(MSG_ARM));

    request.type = MSG_STATUS;
    request.sequence = 1u;
    debug_inline(&svc, OWNER_PC, &request, &reply);
    assert(reply.type == MSG_STATUS_REPLY && reply.length == SNAPSHOT_STATUS_BYTES);

    /* Product identity is machine readable and names the ES build. */
    request.type = MSG_PRODUCT;
    debug_inline(&svc, OWNER_PC, &request, &reply);
    assert(reply.type == MSG_PRODUCT_REPLY && reply.length == PRODUCT_RECORD_BYTES);
    assert(memcmp(reply.payload, "V150ES", 6) == 0);
    assert(reply.payload[8] == PRODUCT_KIND_ES);
    assert(reply.payload[10] == (uint8_t)CHEN_PROFILE);

    /* Version keeps the numeric 1.5.0 and the feature bitmap. */
    request.type = MSG_VERSION;
    debug_inline(&svc, OWNER_PC, &request, &reply);
    assert(reply.type == MSG_VERSION_REPLY && reply.length == 12u);
    assert(reply.payload[0] == 1u && reply.payload[1] == 5u && reply.payload[2] == 0u);
    const uint32_t features = (uint32_t)reply.payload[9] |
                              ((uint32_t)reply.payload[10] << 8) |
                              ((uint32_t)reply.payload[11] << 16);
    assert((features & CHEN_FEATURE_BIT_ACTUATION) != 0u);
    assert((features & CHEN_FEATURE_BIT_ENCODER) != 0u);
    assert((features & CHEN_FEATURE_BIT_ESTOP) != 0u);
    assert((features & CHEN_FEATURE_BIT_IMU) != 0u);
    /* V3.2 removed the relay sense channels: bit3 must be clear. */
    assert((features & CHEN_FEATURE_BIT_RELAY_FB) == 0u);
    assert((features & CHEN_FEATURE_BIT_CURRENT) == 0u);
    assert((features & CHEN_FEATURE_BIT_SERVO_FB) == 0u);

    /* IMU reply separates presence from sample validity. */
    request.type = MSG_IMU;
    debug_inline(&svc, OWNER_PC, &request, &reply);
    assert(reply.type == MSG_IMU_REPLY && reply.length == 16u);
    assert((reply.payload[0] & 0x03u) == 0x03u);
    snap.imu_valid = false;
    debug_inline(&svc, OWNER_PC, &request, &reply);
    assert((reply.payload[0] & 0x02u) == 0u);

    /* Parameter permissions: runtime values for PC, safety values only with
     * maintenance authority. */
    SafetyInputs in = healthy();
    request.type = MSG_PARAM_SET;
    request.length = 5u;
    request.payload[0] = (uint8_t)PARAM_TELEMETRY_MS;
    protocol_put_u32(request.payload + 1, 100u);
    debug_apply(&svc, OWNER_PC, &request, &in, 1000u, &reply);
    assert(reply.type == MSG_ACK);

    request.payload[0] = (uint8_t)PARAM_MOTOR_LIMIT;
    protocol_put_u32(request.payload + 1, 700u);
    debug_apply(&svc, OWNER_PC, &request, &in, 1000u, &reply);
    assert(reply.type == MSG_NAK);
    svc.maintenance = true;
    debug_apply(&svc, OWNER_BLE, &request, &in, 1000u, &reply);
    assert(reply.type == MSG_ACK);
    assert(params.value[PARAM_MOTOR_LIMIT] == 700);

    /* PC may not drive the motors. */
    request.type = MSG_MOTION;
    request.length = 4u;
    debug_apply(&svc, OWNER_PC, &request, &in, 1000u, &reply);
    assert(reply.type == MSG_NAK);

    /* Arming without the physical re-enable reports the specific reason. */
    request.type = MSG_ARM;
    request.length = 0u;
    debug_apply(&svc, OWNER_BLE, &request, &in, 1000u, &reply);
    assert(reply.type == MSG_NAK && reply.payload[0] == ACK_REENABLE);

    assert(safety_reenable(&safety, true, true, 1010u));
    debug_apply(&svc, OWNER_BLE, &request, &in, 1010u, &reply);
    assert(reply.type == MSG_ACK);

    request.type = MSG_MOTION;
    request.length = 4u;
    request.sequence = 10u;
    protocol_put_u16(request.payload, 100u);
    protocol_put_u16(request.payload + 2, 100u);
    debug_apply(&svc, OWNER_BLE, &request, &in, 1010u, &reply);
    assert(reply.type == MSG_MOTION_REPLY && reply.length == 4u);

    /* STOP is accepted from the PC as well. */
    request.type = MSG_STOP;
    request.length = 0u;
    debug_apply(&svc, OWNER_PC, &request, &in, 1020u, &reply);
    assert(reply.type == MSG_ACK);
    assert(safety.owner == OWNER_NONE && !safety_active(&safety));

    /* Saving while armed is refused before anything is cut. */
    assert(safety_reenable(&safety, true, true, 1030u));
    assert(safety_arm(&safety, in, OWNER_LOCAL, true, 1031u));
    request.type = MSG_PARAM_SAVE;
    request.length = 0u;
    debug_apply(&svc, OWNER_LOCAL, &request, &in, 1032u, &reply);
    assert(reply.type == MSG_NAK && reply.payload[0] == ACK_STATE);
}

int main(void)
{
    test_protocol();
    test_params();
    test_param_store();
    test_product();
    test_safety_arm();
    test_safety_timeouts();
    test_safety_servo();
    test_safety_link();
    test_safety_stop();
    test_chassis();
    test_stall_guard();
    test_servo();
    test_pid();
    test_speed_loop();
    test_keys();
    test_snapshot();
    test_debug();
    puts("chen_bot_v1_5_0es: protocol, params, store, product, safety, chassis,"
         " stall, servo, pid, speed loop, keys, snapshot, debug passed");
    return 0;
}
