#include "gate_controller.h"

namespace movet {

const char* position_to_string(GatePosition pos) {
    switch (pos) {
        case GatePosition::Closed:
            return "closed";
        case GatePosition::Opening:
            return "opening";
        case GatePosition::Open:
            return "open";
        case GatePosition::Closing:
            return "closing";
        case GatePosition::Stopped:
            return "stopped";
        case GatePosition::Fault:
            return "fault";
    }
    return "stopped";
}

uint32_t GateController::clamp_pulse(uint32_t ms) {
    if (ms < kMinPulseMs) return kMinPulseMs;
    if (ms > kMaxPulseMs) return kMaxPulseMs;
    return ms;
}

void GateController::set_pulse_ms(uint32_t ms) {
    state_.pulse_ms = clamp_pulse(ms);
}

void GateController::set_max_travel_s(uint32_t seconds) {
    if (seconds < kMinTravelS) seconds = kMinTravelS;
    if (seconds > kMaxTravelS) seconds = kMaxTravelS;
    state_.max_travel_s = seconds;
}

void GateController::set_auto_close_s(uint32_t seconds) {
    state_.auto_close_s = seconds;
    if (seconds == 0) {
        state_.open_too_long = false;
    }
}

bool GateController::can_pulse(uint32_t now_ms) const {
    if (state_.pulse_full_active || state_.pulse_ped_active) {
        return false;
    }
    if (has_pulsed_ && (now_ms - last_pulse_end_ms_) < kCooldownMs) {
        return false;
    }
    return true;
}

void GateController::start_pulse(uint32_t now_ms, bool pedestrian, uint32_t duration_ms) {
    const uint32_t clamped = clamp_pulse(duration_ms);
    if (pedestrian) {
        state_.pulse_ped_active = true;
        state_.pulse_full_active = false;
    } else {
        state_.pulse_full_active = true;
        state_.pulse_ped_active = false;
    }
    pulse_end_ms_ = now_ms + clamped;
    state_.cycle_count++;
}

bool GateController::trigger_full(uint32_t now_ms, uint32_t override_pulse_ms) {
    if (!can_pulse(now_ms)) {
        return false;
    }
    const uint32_t dur = (override_pulse_ms > 0) ? override_pulse_ms : state_.pulse_ms;
    start_pulse(now_ms, false, dur);

    if (state_.position == GatePosition::Closed) {
        state_.position = GatePosition::Opening;
        motion_start_ms_ = now_ms;
    } else if (state_.position == GatePosition::Open) {
        state_.position = GatePosition::Closing;
        motion_start_ms_ = now_ms;
    } else if (state_.position == GatePosition::Opening || state_.position == GatePosition::Closing) {
        state_.position = GatePosition::Stopped;
    } else if (state_.position == GatePosition::Stopped) {
        state_.position = GatePosition::Opening;
        motion_start_ms_ = now_ms;
    }
    return true;
}

bool GateController::trigger_pedestrian(uint32_t now_ms, uint32_t override_pulse_ms) {
    if (!can_pulse(now_ms)) {
        return false;
    }
    const uint32_t dur = (override_pulse_ms > 0) ? override_pulse_ms : state_.pulse_ms;
    start_pulse(now_ms, true, dur);

    if (state_.position == GatePosition::Closed) {
        state_.position = GatePosition::Opening;
        motion_start_ms_ = now_ms;
    }
    return true;
}

bool GateController::open_gate(uint32_t now_ms) {
    if (state_.position == GatePosition::Open || state_.position == GatePosition::Opening) {
        return false;
    }
    if (state_.position == GatePosition::Fault || !can_pulse(now_ms)) {
        return false;
    }
    start_pulse(now_ms, false, state_.pulse_ms);
    state_.position = GatePosition::Opening;
    motion_start_ms_ = now_ms;
    return true;
}

bool GateController::close_gate(uint32_t now_ms) {
    if (state_.position == GatePosition::Closed || state_.position == GatePosition::Closing) {
        return false;
    }
    if (state_.position == GatePosition::Fault || !can_pulse(now_ms)) {
        return false;
    }
    start_pulse(now_ms, false, state_.pulse_ms);
    state_.position = GatePosition::Closing;
    motion_start_ms_ = now_ms;
    return true;
}

bool GateController::stop_gate(uint32_t now_ms) {
    if (state_.position != GatePosition::Opening && state_.position != GatePosition::Closing) {
        return false;
    }
    if (!can_pulse(now_ms)) {
        return false;
    }
    start_pulse(now_ms, false, state_.pulse_ms);
    state_.position = GatePosition::Stopped;
    return true;
}

void GateController::clear_fault(uint32_t now_ms) {
    if (state_.limit_closed && state_.limit_open) {
        return;  // Hardware conflict still active
    }
    state_.fault = false;
    if (state_.limit_closed) {
        state_.position = GatePosition::Closed;
        non_closed_tracking_ = false;
        state_.open_too_long = false;
    } else if (state_.limit_open) {
        state_.position = GatePosition::Open;
        non_closed_tracking_ = true;
        non_closed_since_ms_ = now_ms;
    } else {
        state_.position = GatePosition::Stopped;
        non_closed_tracking_ = true;
        non_closed_since_ms_ = now_ms;
    }
}

bool GateController::tick(uint32_t now_ms, bool limit_closed, bool limit_open) {
    const GatePosition prev_pos = state_.position;
    state_.limit_closed = limit_closed;
    state_.limit_open = limit_open;

    // 1. Update active output pulse timer
    if (state_.pulse_full_active || state_.pulse_ped_active) {
        if (static_cast<int32_t>(now_ms - pulse_end_ms_) >= 0) {
            state_.pulse_full_active = false;
            state_.pulse_ped_active = false;
            last_pulse_end_ms_ = now_ms;
            has_pulsed_ = true;
        }
    }

    // 2. Endstop conflict check (both closed and open simultaneously)
    if (limit_closed && limit_open) {
        state_.position = GatePosition::Fault;
        state_.fault = true;
        initialized_ = true;
        prev_limit_closed_ = limit_closed;
        prev_limit_open_ = limit_open;
        return state_.position != prev_pos;
    }

    // 3. Initial state synchronization from physical endstops
    if (!initialized_) {
        initialized_ = true;
        if (limit_closed) {
            state_.position = GatePosition::Closed;
        } else if (limit_open) {
            state_.position = GatePosition::Open;
        } else {
            state_.position = GatePosition::Stopped;
        }
        prev_limit_closed_ = limit_closed;
        prev_limit_open_ = limit_open;
    } else {
        const bool closed_rising = limit_closed && !prev_limit_closed_;
        const bool open_rising = limit_open && !prev_limit_open_;
        const bool closed_falling = !limit_closed && prev_limit_closed_;
        const bool open_falling = !limit_open && prev_limit_open_;

        if (closed_rising) {
            state_.position = GatePosition::Closed;
            state_.fault = false;
        } else if (open_rising) {
            state_.position = GatePosition::Open;
            state_.fault = false;
        } else if (closed_falling && state_.position == GatePosition::Closed) {
            // Gate left closed endstop (e.g. via physical wall button or RF remote)
            state_.position = GatePosition::Opening;
            motion_start_ms_ = now_ms;
        } else if (open_falling && state_.position == GatePosition::Open) {
            // Gate left open endstop (e.g. via physical wall button or RF remote)
            state_.position = GatePosition::Closing;
            motion_start_ms_ = now_ms;
        } else if (state_.position == GatePosition::Opening || state_.position == GatePosition::Closing) {
            if ((now_ms - motion_start_ms_) >= (state_.max_travel_s * 1000U)) {
                state_.position = GatePosition::Fault;
                state_.fault = true;
            }
        }

        prev_limit_closed_ = limit_closed;
        prev_limit_open_ = limit_open;
    }

    // 4. Open-too-long alert tracking
    if (state_.position == GatePosition::Closed) {
        non_closed_tracking_ = false;
        state_.open_too_long = false;
    } else {
        if (!non_closed_tracking_) {
            non_closed_tracking_ = true;
            non_closed_since_ms_ = now_ms;
        }
        if (state_.auto_close_s > 0 &&
            (now_ms - non_closed_since_ms_) >= (state_.auto_close_s * 1000U)) {
            state_.open_too_long = true;
        } else {
            state_.open_too_long = false;
        }
    }

    return state_.position != prev_pos;
}

}  // namespace movet
