"""Authenticated local HTTP API client for Limen Movet gate controllers."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Any

import aiohttp


@dataclass(slots=True)
class MovetState:
    device_id: str
    position: str
    limit_closed: bool
    limit_open: bool
    pulse_full_active: bool
    pulse_ped_active: bool
    pulse_ms: int
    max_travel_s: int
    auto_close_s: int
    open_too_long: bool
    fault: bool
    cycle_count: int
    uptime_s: int

    @classmethod
    def from_dict(cls, data: dict[str, Any]) -> MovetState:
        return cls(
            device_id=str(data.get("device_id", "movet")),
            position=str(data.get("position", "stopped")),
            limit_closed=bool(data.get("limit_closed", False)),
            limit_open=bool(data.get("limit_open", False)),
            pulse_full_active=bool(data.get("pulse_full_active", False)),
            pulse_ped_active=bool(data.get("pulse_ped_active", False)),
            pulse_ms=int(data.get("pulse_ms", 500)),
            max_travel_s=int(data.get("max_travel_s", 35)),
            auto_close_s=int(data.get("auto_close_s", 0)),
            open_too_long=bool(data.get("open_too_long", False)),
            fault=bool(data.get("fault", False)),
            cycle_count=int(data.get("cycle_count", 0)),
            uptime_s=int(data.get("uptime_s", 0)),
        )


class MovetClient:
    """Async HTTP client talking directly to a Movet gate module on the local LAN."""

    def __init__(self, host: str, token: str, session: aiohttp.ClientSession, port: int = 80) -> None:
        self._base_url = f"http://{host}:{port}"
        self._headers = {"Authorization": f"Bearer {token}"}
        self._session = session

    async def get_state(self) -> MovetState:
        async with self._session.get(
            f"{self._base_url}/api/v1/state",
            headers=self._headers,
            timeout=aiohttp.ClientTimeout(total=5),
        ) as resp:
            resp.raise_for_status()
            payload = await resp.json()
            return MovetState.from_dict(payload)

    async def send_command(self, command: dict[str, Any]) -> MovetState:
        async with self._session.post(
            f"{self._base_url}/api/v1/command",
            headers=self._headers,
            json=command,
            timeout=aiohttp.ClientTimeout(total=5),
        ) as resp:
            resp.raise_for_status()
            payload = await resp.json()
            return MovetState.from_dict(payload)

    async def open_gate(self) -> MovetState:
        return await self.send_command({"action": "open"})

    async def close_gate(self) -> MovetState:
        return await self.send_command({"action": "close"})

    async def stop_gate(self) -> MovetState:
        return await self.send_command({"action": "stop"})

    async def open_pedestrian(self) -> MovetState:
        return await self.send_command({"action": "pedestrian"})

    async def clear_fault(self) -> MovetState:
        return await self.send_command({"action": "clear_fault"})
