#include <unity.h>

#include "gate_controller.h"

using movet::GateController;
using movet::GatePosition;

void setUp() {}
void tearDown() {}

void test_closed_to_opening_to_open_via_limit_switches() {
    GateController ctrl;

    // Initial tick: gate rests on closed endstop
    ctrl.tick(1000, true, false);
    TEST_ASSERT_EQUAL(GatePosition::Closed, ctrl.state().position);

    // Command open -> pulse active and state transitions to Opening
    TEST_ASSERT_TRUE(ctrl.open_gate(1100));
    TEST_ASSERT_EQUAL(GatePosition::Opening, ctrl.state().position);
    TEST_ASSERT_TRUE(ctrl.outputs().open_full_drv);
    TEST_ASSERT_FALSE(ctrl.outputs().open_ped_drv);

    // Gate still on closed reed 100 ms later -> stays Opening
    ctrl.tick(1200, true, false);
    TEST_ASSERT_EQUAL(GatePosition::Opening, ctrl.state().position);

    // Pulse completes at 1100 + 500 = 1600 ms
    ctrl.tick(1600, false, false);
    TEST_ASSERT_FALSE(ctrl.outputs().open_full_drv);
    TEST_ASSERT_EQUAL(GatePosition::Opening, ctrl.state().position);

    // Gate reaches open endstop at 14000 ms
    TEST_ASSERT_TRUE(ctrl.tick(14000, false, true));
    TEST_ASSERT_EQUAL(GatePosition::Open, ctrl.state().position);
    TEST_ASSERT_FALSE(ctrl.state().fault);
}

void test_idempotent_open_and_close() {
    GateController ctrl;

    // Start closed
    ctrl.tick(1000, true, false);
    TEST_ASSERT_FALSE(ctrl.close_gate(1100));  // Already closed -> no pulse
    TEST_ASSERT_EQUAL_UINT32(0, ctrl.state().cycle_count);

    // Open once
    TEST_ASSERT_TRUE(ctrl.open_gate(1200));
    TEST_ASSERT_EQUAL_UINT32(1, ctrl.state().cycle_count);

    // Pulse ends at 1700 ms; cooldown ends at 2700 ms
    ctrl.tick(1700, false, false);
    TEST_ASSERT_FALSE(ctrl.open_gate(3000));  // Already opening -> no pulse
    TEST_ASSERT_EQUAL_UINT32(1, ctrl.state().cycle_count);

    // Reach Open
    ctrl.tick(10000, false, true);
    TEST_ASSERT_EQUAL(GatePosition::Open, ctrl.state().position);
    TEST_ASSERT_FALSE(ctrl.open_gate(10500));  // Already open -> no pulse
    TEST_ASSERT_EQUAL_UINT32(1, ctrl.state().cycle_count);

    // Close gate
    TEST_ASSERT_TRUE(ctrl.close_gate(11000));
    TEST_ASSERT_EQUAL(GatePosition::Closing, ctrl.state().position);
    TEST_ASSERT_EQUAL_UINT32(2, ctrl.state().cycle_count);

    ctrl.tick(11500, false, false);
    TEST_ASSERT_FALSE(ctrl.close_gate(13000));  // Already closing -> no pulse
    TEST_ASSERT_EQUAL_UINT32(2, ctrl.state().cycle_count);

    // Reach Closed
    ctrl.tick(20000, true, false);
    TEST_ASSERT_EQUAL(GatePosition::Closed, ctrl.state().position);
}

void test_pedestrian_pulse_and_cooldown() {
    GateController ctrl;
    ctrl.tick(1000, true, false);

    // Trigger pedestrian pulse (500 ms default)
    TEST_ASSERT_TRUE(ctrl.trigger_pedestrian(2000));
    TEST_ASSERT_TRUE(ctrl.outputs().open_ped_drv);
    TEST_ASSERT_FALSE(ctrl.outputs().open_full_drv);
    TEST_ASSERT_EQUAL(GatePosition::Opening, ctrl.state().position);

    // Rejected while pulse active
    TEST_ASSERT_FALSE(ctrl.trigger_pedestrian(2200));
    TEST_ASSERT_FALSE(ctrl.trigger_full(2200));

    // Pulse finishes at 2500 ms
    ctrl.tick(2500, false, false);
    TEST_ASSERT_FALSE(ctrl.outputs().open_ped_drv);

    // Rejected during 1000 ms cooldown (2500..3499 ms)
    TEST_ASSERT_FALSE(ctrl.trigger_pedestrian(3000));
    TEST_ASSERT_FALSE(ctrl.trigger_full(3499));

    // Accepted once cooldown expires at 3500 ms
    TEST_ASSERT_TRUE(ctrl.trigger_pedestrian(3500));
    TEST_ASSERT_TRUE(ctrl.outputs().open_ped_drv);
}

void test_travel_timeout_triggers_fault_and_clear_fault() {
    GateController ctrl;
    ctrl.set_max_travel_s(20);
    ctrl.tick(1000, true, false);

    TEST_ASSERT_TRUE(ctrl.open_gate(2000));
    ctrl.tick(2500, false, false);

    // Still moving at 21999 ms (19.999 s elapsed)
    ctrl.tick(21999, false, false);
    TEST_ASSERT_EQUAL(GatePosition::Opening, ctrl.state().position);
    TEST_ASSERT_FALSE(ctrl.state().fault);

    // Exceeds 20 s at 22000 ms -> Fault
    TEST_ASSERT_TRUE(ctrl.tick(22000, false, false));
    TEST_ASSERT_EQUAL(GatePosition::Fault, ctrl.state().position);
    TEST_ASSERT_TRUE(ctrl.state().fault);

    // Smart open/close blocked while in fault
    TEST_ASSERT_FALSE(ctrl.open_gate(25000));
    TEST_ASSERT_FALSE(ctrl.close_gate(25000));

    // Clear fault returns to Stopped (neither endstop active)
    ctrl.clear_fault(26000);
    TEST_ASSERT_FALSE(ctrl.state().fault);
    TEST_ASSERT_EQUAL(GatePosition::Stopped, ctrl.state().position);
}

void test_pulse_clamping_and_open_too_long_alert() {
    GateController ctrl;

    // Clamp below minimum (200 ms) and above maximum (2000 ms)
    ctrl.set_pulse_ms(50);
    TEST_ASSERT_EQUAL_UINT32(200, ctrl.state().pulse_ms);
    ctrl.set_pulse_ms(5000);
    TEST_ASSERT_EQUAL_UINT32(2000, ctrl.state().pulse_ms);

    // Open-too-long warning after 60 s
    ctrl.set_auto_close_s(60);
    ctrl.tick(1000, true, false);
    TEST_ASSERT_FALSE(ctrl.state().open_too_long);

    // External remote opens gate -> leaves closed endstop at 2000 ms
    ctrl.tick(2000, false, false);
    TEST_ASSERT_EQUAL(GatePosition::Opening, ctrl.state().position);
    ctrl.tick(10000, false, true);
    TEST_ASSERT_EQUAL(GatePosition::Open, ctrl.state().position);
    TEST_ASSERT_FALSE(ctrl.state().open_too_long);

    // At 61999 ms (59.999 s non-closed) -> still false
    ctrl.tick(61999, false, true);
    TEST_ASSERT_FALSE(ctrl.state().open_too_long);

    // At 62000 ms (60.0 s non-closed) -> open_too_long = true
    ctrl.tick(62000, false, true);
    TEST_ASSERT_TRUE(ctrl.state().open_too_long);

    // Closing clears open_too_long
    ctrl.tick(70000, true, false);
    TEST_ASSERT_EQUAL(GatePosition::Closed, ctrl.state().position);
    TEST_ASSERT_FALSE(ctrl.state().open_too_long);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_closed_to_opening_to_open_via_limit_switches);
    RUN_TEST(test_idempotent_open_and_close);
    RUN_TEST(test_pedestrian_pulse_and_cooldown);
    RUN_TEST(test_travel_timeout_triggers_fault_and_clear_fault);
    RUN_TEST(test_pulse_clamping_and_open_too_long_alert);
    return UNITY_END();
}
