"""Binary sensors for Limen Movet (fault, open-too-long, closed & open endstops)."""

from __future__ import annotations

from homeassistant.components.binary_sensor import (
    BinarySensorDeviceClass,
    BinarySensorEntity,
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
    async_add_entities(
        [
            MovetFaultSensor(coordinator),
            MovetOpenTooLongSensor(coordinator),
            MovetLimitClosedSensor(coordinator),
            MovetLimitOpenSensor(coordinator),
        ]
    )


class MovetFaultSensor(CoordinatorEntity[MovetCoordinator], BinarySensorEntity):
    _attr_device_class = BinarySensorDeviceClass.PROBLEM
    _attr_name = "Gate Fault"

    def __init__(self, coordinator: MovetCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_fault"

    @property
    def is_on(self) -> bool:
        return self.coordinator.data.fault


class MovetOpenTooLongSensor(CoordinatorEntity[MovetCoordinator], BinarySensorEntity):
    _attr_device_class = BinarySensorDeviceClass.PROBLEM
    _attr_name = "Open Too Long"

    def __init__(self, coordinator: MovetCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_open_too_long"

    @property
    def is_on(self) -> bool:
        return self.coordinator.data.open_too_long


class MovetLimitClosedSensor(CoordinatorEntity[MovetCoordinator], BinarySensorEntity):
    _attr_name = "Limit Switch Closed"

    def __init__(self, coordinator: MovetCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_limit_closed"

    @property
    def is_on(self) -> bool:
        return self.coordinator.data.limit_closed


class MovetLimitOpenSensor(CoordinatorEntity[MovetCoordinator], BinarySensorEntity):
    _attr_name = "Limit Switch Open"

    def __init__(self, coordinator: MovetCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_limit_open"

    @property
    def is_on(self) -> bool:
        return self.coordinator.data.limit_open
