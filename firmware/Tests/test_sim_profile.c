/* SIM profile contract (V1.5.0ES): the simulated build cannot arm or energise.
 *
 * Compiled with -DCHEN_PROFILE=1. If a future change makes arming possible
 * because "the safety chain looks fine", this test fails.
 */
#include <assert.h>
#include <stdio.h>

#include "features.h"
#include "profile.h"
#include "safety.h"

#if CHEN_PROFILE != CHEN_SIM
#error "test_sim_profile.c must be built with CHEN_PROFILE=1"
#endif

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

int main(void)
{
    assert(CHEN_REAL_OUTPUTS == 0);

    Safety s;
    safety_begin(&s);
    safety_self_test(&s, true);
    assert(s.state == STANDBY);
    assert(safety_reenable(&s, true, true, 10u));
    assert(!safety_arm(&s, healthy(), OWNER_BLE, true, 20u));
    assert(!safety_arm(&s, healthy(), OWNER_LOCAL, true, 30u));
    assert(s.owner == OWNER_NONE);
    assert(!safety_active(&s));
    assert(!safety_want_power(&s));

    assert(!safety_motion(&s, healthy(), OWNER_BLE, s.session, 1u, 500, 500, 40u));
    assert(s.left == 0 && s.right == 0);
    assert(!safety_servo(&s, healthy(), OWNER_BLE, s.session, 1800u, 50u));
    assert(s.servo_us == 0u);

    puts("chen_bot_v1_5_0es: SIM profile cannot arm or energise (checked)");
    return 0;
}
