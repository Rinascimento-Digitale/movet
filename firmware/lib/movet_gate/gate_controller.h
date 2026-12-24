#pragma once

#include <cstdint>

namespace movet {

enum class GatePosition : uint8_t {
    Closed = 0,
    Opening,
    Open,
    Closing,
    Stopped,
    Fault,
};

const char* position_to_string(GatePosition pos);

struct GateOutputs {
    bool open_full_drv = false;
    bool open_ped_drv = false;
};

struct GateState {
    GatePosition position = GatePosition::Stopped;
    bool limit_closed = false;
    bool limit_open = false;
    bool pulse_full_active = false;
    bool pulse_ped_active = false;
    uint32_t pulse_ms = 500;
    uint32_t max_travel_s = 35;
    uint32_t auto_close_s = 0;  // 0 = disabled; >0 raises open_too_long alert
    bool open_too_long = false;
    bool fault = false;
    uint32_t cycle_count = 0;
};

class GateController {
public:
    static constexpr uint32_t kMinPulseMs = 200;
    static constexpr uint32_t kMaxPulseMs = 2000;
    static constexpr uint32_t kCooldownMs = 1000;
    static constexpr uint32_t kMinTravelS = 5;
    static constexpr uint32_t kMaxTravelS = 180;

    GateController() = default;

    void set_pulse_ms(uint32_t ms);
    void set_max_travel_s(uint32_t seconds);
    void set_auto_close_s(uint32_t seconds);

    // Direct pulse commands (respect cooldown and pulse clamping)
    bool trigger_full(uint32_t now_ms, uint32_t override_pulse_ms = 0);
    bool trigger_pedestrian(uint32_t now_ms, uint32_t override_pulse_ms = 0);

    // Idempotent high-level commands (only pulse if not already in target state)
    bool open_gate(uint32_t now_ms);
    bool close_gate(uint32_t now_ms);
    bool stop_gate(uint32_t now_ms);

    void clear_fault(uint32_t now_ms);

    // Returns true if position changed during this tick
    bool tick(uint32_t now_ms, bool limit_closed, bool limit_open);

    const GateState& state() const { return state_; }
    GateOutputs outputs() const {
        return GateOutputs{state_.pulse_full_active, state_.pulse_ped_active};
    }

private:
    static uint32_t clamp_pulse(uint32_t ms);
    bool can_pulse(uint32_t now_ms) const;
    void start_pulse(uint32_t now_ms, bool pedestrian, uint32_t duration_ms);

    GateState state_{};
    bool initialized_ = false;
    bool prev_limit_closed_ = false;
    bool prev_limit_open_ = false;

    uint32_t pulse_end_ms_ = 0;
    uint32_t last_pulse_end_ms_ = 0;
    bool has_pulsed_ = false;

    uint32_t motion_start_ms_ = 0;
    bool non_closed_tracking_ = false;
    uint32_t non_closed_since_ms_ = 0;
};

}  // namespace movet
