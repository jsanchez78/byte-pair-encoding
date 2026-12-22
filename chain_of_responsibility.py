from abc import ABC, abstractmethod
from typing import Any


class Handler(ABC):
    def __init__(self) -> None:
        self._next: Handler | None = None

    def set_next(self, handler: Handler) -> Handler:
        self._next = handler
        return handler

    @abstractmethod
    def handle(self, request: Any) -> Any:
        if self._next is not None:
            return self._next.handle(request)
        return None


class ExactMatchHandler(Handler):
    def handle(self, request: Any) -> Any:
        return super().handle(request)


class ComplexPredicateHandler(Handler):
    def handle(self, request: Any) -> Any:
        return super().handle(request)


class DefaultHandler(Handler):
    def handle(self, request: Any) -> Any:
        return request
