from dataclasses import dataclass

from chain_of_responsibility import Handler
from specification import Specification
from strategy import ColdTierStrategy, HotTierStrategy, RouteContext


@dataclass(frozen=True)
class QueryRequest:
    lookback_hours: int
    row_estimate: int


class IsRecentSpec(Specification[QueryRequest]):
    def __init__(self, max_hours: int = 24) -> None:
        self._max_hours = max_hours

    def is_satisfied_by(self, candidate: QueryRequest) -> bool:
        return candidate.lookback_hours <= self._max_hours


class IsSmallScanSpec(Specification[QueryRequest]):
    def __init__(self, max_rows: int = 1_000_000) -> None:
        self._max_rows = max_rows

    def is_satisfied_by(self, candidate: QueryRequest) -> bool:
        return candidate.row_estimate <= self._max_rows


class HotTierHandler(Handler):
    def __init__(self, spec: Specification[QueryRequest]) -> None:
        super().__init__()
        self._spec = spec
        self._ctx = RouteContext(HotTierStrategy())

    def handle(self, request: QueryRequest) -> str:
        if self._spec.is_satisfied_by(request) and self._ctx.route():
            return "hot: arrow_ipc / lz4"
        return super().handle(request)


class ColdTierHandler(Handler):
    def __init__(self) -> None:
        super().__init__()
        self._ctx = RouteContext(ColdTierStrategy())

    def handle(self, request: QueryRequest) -> str:
        self._ctx.route()
        return "cold: parquet / zstd"


def build_router() -> Handler:
    hot_spec = IsRecentSpec(max_hours=24) & IsSmallScanSpec(max_rows=1_000_000)
    hot = HotTierHandler(hot_spec)
    hot.set_next(ColdTierHandler())
    return hot


if __name__ == "__main__":
    router = build_router()
    samples = [
        QueryRequest(lookback_hours=6, row_estimate=250_000),
        QueryRequest(lookback_hours=72, row_estimate=500_000),
        QueryRequest(lookback_hours=12, row_estimate=5_000_000),
    ]
    for req in samples:
        print(f"{req} -> {router.handle(req)}")
