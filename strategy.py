from abc import ABC, abstractmethod


class RouteStrategy(ABC):
    @abstractmethod
    def handle(self) -> bool:
        """Execute the routing strategy and return True if handled."""


class HotTierStrategy(RouteStrategy):
    def handle(self) -> bool:
        return True


class ColdTierStrategy(RouteStrategy):
    def handle(self) -> bool:
        return False


class RouteContext:
    def __init__(self, strategy: RouteStrategy) -> None:
        self._strategy = strategy

    def set_strategy(self, strategy: RouteStrategy) -> None:
        self._strategy = strategy

    def route(self) -> bool:
        return self._strategy.handle()
