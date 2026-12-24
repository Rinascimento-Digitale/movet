"""Cover entity (Gate) for Limen Movet."""

from __future__ import annotations

from typing import Any

from homeassistant.components.cover import (
    CoverDeviceClass,
    CoverEntity,
    CoverEntityFeature,
)
from homeassistant.config_entries import ConfigEntry
from homeassistant.core import HomeAssistant
from homeassistant.helpers.entity_platform import AddEntitiesCallback
from homeassistant.helpers.update_coordinator import CoordinatorEntity

from .const import DOMAIN
from .coordinator import MovetCoordinator


async def async_setup_entry(
    hass: HomeAssistant, entry: ConfigEntry, async_add_entities: AddEntitiesCallback
) -> None:
    coordinator: MovetCoordinator = hass.data[DOMAIN][entry.entry_id]
    async_add_entities([MovetGateCover(coordinator)])


class MovetGateCover(CoordinatorEntity[MovetCoordinator], CoverEntity):
    _attr_device_class = CoverDeviceClass.GATE
    _attr_name = "Gate"
    _attr_supported_features = (
        CoverEntityFeature.OPEN | CoverEntityFeature.CLOSE | CoverEntityFeature.STOP
    )

    def __init__(self, coordinator: MovetCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_gate"

    @property
    def is_closed(self) -> bool | None:
        pos = self.coordinator.data.position
        if pos == "closed":
            return True
        if pos in ("open", "opening", "closing", "stopped"):
            return False
        return None

    @property
    def is_opening(self) -> bool:
        return self.coordinator.data.position == "opening"

    @property
    def is_closing(self) -> bool:
        return self.coordinator.data.position == "closing"

    async def async_open_cover(self, **kwargs: Any) -> None:
        await self.coordinator.client.open_gate()
        await self.coordinator.async_request_refresh()

    async def async_close_cover(self, **kwargs: Any) -> None:
        await self.coordinator.client.close_gate()
        await self.coordinator.async_request_refresh()

    async def async_stop_cover(self, **kwargs: Any) -> None:
        await self.coordinator.client.stop_gate()
        await self.coordinator.async_request_refresh()
