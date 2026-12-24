package hub

import (
	"encoding/json"
	"errors"
	"testing"
)

func TestHubLifecycleAndGateCommand(t *testing.T) {
	h := New()

	var received []byte
	h.Register("movet-4a1c", func(payload []byte) error {
		received = append([]byte(nil), payload...)
		return nil
	})

	h.UpdateState(DeviceState{
		DeviceID:    "movet-4a1c",
		Position:    "closed",
		LimitClosed: true,
		LimitOpen:   false,
		CycleCount:  12,
	})

	list := h.List()
	if len(list) != 1 {
		t.Fatalf("expected 1 device, got %d", len(list))
	}
	if !list[0].Online || list[0].Position != "closed" || !list[0].LimitClosed || list[0].CycleCount != 12 {
		t.Fatalf("unexpected device state: %+v", list[0])
	}

	if err := h.SendCommand("movet-4a1c", map[string]any{"action": "pedestrian"}); err != nil {
		t.Fatalf("SendCommand failed: %v", err)
	}

	var decoded map[string]any
	if err := json.Unmarshal(received, &decoded); err != nil {
		t.Fatalf("invalid json sent to device: %v", err)
	}
	if decoded["action"] != "pedestrian" {
		t.Fatalf("expected action=pedestrian, got %v", decoded["action"])
	}

	h.Unregister("movet-4a1c")
	err := h.SendCommand("movet-4a1c", map[string]any{"action": "open"})
	if !errors.Is(err, ErrDeviceOffline) {
		t.Fatalf("expected ErrDeviceOffline, got %v", err)
	}
}
