"""Pedestrian open button for Limen Movet."""

from __future__ import annotations

from homeassistant.components.button import ButtonEntity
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
    async_add_entities([MovetPedestrianButton(coordinator)])


class MovetPedestrianButton(CoordinatorEntity[MovetCoordinator], ButtonEntity):
    _attr_name = "Open Pedestrian"
    _attr_icon = "mdi:gate-open"

    def __init__(self, coordinator: MovetCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_pedestrian"

    async def async_press(self) -> None:
        await self.coordinator.client.open_pedestrian()
        await self.coordinator.async_request_refresh()
