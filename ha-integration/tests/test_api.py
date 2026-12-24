"""Unit tests for the Movet Home Assistant authenticated local API client."""

from __future__ import annotations

import asyncio
import importlib.util
import sys
from pathlib import Path
from typing import Any

_API_PATH = Path(__file__).resolve().parents[1] / "custom_components" / "movet" / "api.py"
_SPEC = importlib.util.spec_from_file_location("movet_api", _API_PATH)
assert _SPEC and _SPEC.loader
_MOD = importlib.util.module_from_spec(_SPEC)
sys.modules["movet_api"] = _MOD
_SPEC.loader.exec_module(_MOD)
MovetState = _MOD.MovetState
MovetClient = _MOD.MovetClient


class _FakeResponse:
    def __init__(self, payload: dict[str, Any]) -> None:
        self._payload = payload

    def raise_for_status(self) -> None:
        return None

    async def json(self) -> dict[str, Any]:
        return self._payload

    async def __aenter__(self) -> _FakeResponse:
        return self

    async def __aexit__(self, *args: Any) -> None:
        return None


class _FakeSession:
    def __init__(self, payload: dict[str, Any]) -> None:
        self._payload = payload
        self.requests: list[tuple[str, str, dict[str, str], dict[str, Any] | None]] = []

    def get(self, url: str, headers: dict[str, str] | None = None, **kwargs: Any) -> _FakeResponse:
        self.requests.append(("GET", url, headers or {}, None))
        return _FakeResponse(self._payload)

    def post(
        self,
        url: str,
        headers: dict[str, str] | None = None,
        json: dict[str, Any] | None = None,
        **kwargs: Any,
    ) -> _FakeResponse:
        self.requests.append(("POST", url, headers or {}, json))
        return _FakeResponse(self._payload)


def test_movet_state_parsing() -> None:
    raw = {
        "device_id": "movet-4a1c",
        "position": "closed",
        "limit_closed": True,
        "limit_open": False,
        "pulse_full_active": False,
        "pulse_ped_active": False,
        "pulse_ms": 500,
        "max_travel_s": 35,
        "auto_close_s": 300,
        "open_too_long": False,
        "fault": False,
        "cycle_count": 19,
        "uptime_s": 3600,
    }
    st = MovetState.from_dict(raw)
    assert st.device_id == "movet-4a1c"
    assert st.position == "closed"
    assert st.limit_closed is True
    assert st.limit_open is False
    assert st.pulse_ms == 500
    assert st.max_travel_s == 35
    assert st.auto_close_s == 300
    assert st.cycle_count == 19


def test_movet_client_auth_and_actions() -> None:
    sample = {
        "device_id": "movet-4a1c",
        "position": "opening",
        "limit_closed": False,
        "limit_open": False,
        "pulse_full_active": True,
        "pulse_ped_active": False,
        "pulse_ms": 500,
        "max_travel_s": 35,
        "auto_close_s": 0,
        "open_too_long": False,
        "fault": False,
        "cycle_count": 20,
        "uptime_s": 120,
    }
    session = _FakeSession(sample)
    client = MovetClient("192.168.1.92", "gate-secret-token", session, port=80)

    st = asyncio.run(client.get_state())
    assert st.position == "opening"
    assert session.requests[0] == (
        "GET",
        "http://192.168.1.92:80/api/v1/state",
        {"Authorization": "Bearer gate-secret-token"},
        None,
    )

    asyncio.run(client.open_gate())
    assert session.requests[1][3] == {"action": "open"}

    asyncio.run(client.close_gate())
    assert session.requests[2][3] == {"action": "close"}

    asyncio.run(client.stop_gate())
    assert session.requests[3][3] == {"action": "stop"}

    asyncio.run(client.open_pedestrian())
    assert session.requests[4][3] == {"action": "pedestrian"}

    asyncio.run(client.clear_fault())
    assert session.requests[5][3] == {"action": "clear_fault"}
