"""DataUpdateCoordinator for Limen Movet."""

from __future__ import annotations

from datetime import timedelta
import logging

from homeassistant.core import HomeAssistant
from homeassistant.helpers.update_coordinator import DataUpdateCoordinator, UpdateFailed

from .api import MovetClient, MovetState
from .const import DOMAIN, SCAN_INTERVAL_SECONDS

_LOGGER = logging.getLogger(__name__)


class MovetCoordinator(DataUpdateCoordinator[MovetState]):
    def __init__(self, hass: HomeAssistant, client: MovetClient) -> None:
        super().__init__(
            hass,
            _LOGGER,
            name=DOMAIN,
            update_interval=timedelta(seconds=SCAN_INTERVAL_SECONDS),
        )
        self.client = client

    async def _async_update_data(self) -> MovetState:
        try:
            return await self.client.get_state()
        except Exception as err:
            raise UpdateFailed(f"Failed to poll Movet gate controller: {err}") from err
