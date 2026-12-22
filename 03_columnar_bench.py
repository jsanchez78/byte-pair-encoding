import time
from pathlib import Path

import duckdb
import numpy as np
import polars as pl

N_ROWS = 2_000_000
DATA_DIR = Path("data")
DATA_DIR.mkdir(exist_ok=True)
CSV_PATH = DATA_DIR / "events.csv"
PARQUET_PATH = DATA_DIR / "events.parquet"


def bench(label: str, fn):
    t0 = time.perf_counter()
    res = fn()
    ms = (time.perf_counter() - t0) * 1000
    print(f"{label:32s} {ms:8.1f} ms")
    return res


def generate_data():
    rng = np.random.default_rng(42)
    df = pl.DataFrame(
        {
            "user_id": rng.integers(0, 100_000, size=N_ROWS, dtype=np.int32),
            "model": rng.choice(
                ["local-7b", "local-14b", "cloud-frontier"], size=N_ROWS
            ),
            "tokens": rng.integers(10, 2000, size=N_ROWS, dtype=np.int32),
            "latency_ms": rng.exponential(scale=120.0, size=N_ROWS).astype(np.float32),
        }
    )

    df.write_csv(CSV_PATH)
    df.write_parquet(PARQUET_PATH)
    print(
        f"CSV size:     {CSV_PATH.stat().st_size / 1e6:.1f} MB\n"
        f"Parquet size: {PARQUET_PATH.stat().st_size / 1e6:.1f} MB\n"
    )


if __name__ == "__main__":
    if not PARQUET_PATH.exists():
        generate_data()

    bench(
        "Polars CSV (lazy)",
        lambda: (
            pl.scan_csv(CSV_PATH)
            .filter(pl.col("tokens") > 500)
            .group_by("model")
            .agg(
                pl.col("latency_ms").mean().alias("avg_ms"),
                pl.col("latency_ms").quantile(0.99).alias("p99_ms"),
            )
            .collect()
        ),
    )

    polars_res = bench(
        "Polars Parquet (lazy)",
        lambda: (
            pl.scan_parquet(PARQUET_PATH)
            .filter(pl.col("tokens") > 500)
            .group_by("model")
            .agg(
                pl.col("latency_ms").mean().alias("avg_ms"),
                pl.col("latency_ms").quantile(0.99).alias("p99_ms"),
            )
            .collect()
        ),
    )

    # DuckDB: SQL over Parquet
    con = duckdb.connect()
    bench(
        "DuckDB Parquet (SQL)",
        lambda: con.execute(
            f"""
            SELECT model,
                   avg(latency_ms) AS avg_ms,
                   quantile_cont(latency_ms, 0.99) AS p99_ms
            FROM '{PARQUET_PATH}'
            WHERE tokens > 500
            GROUP BY model
            """
        ).to_arrow_table(),
    )

    # Zero-copy Arrow handoff: Polars -> Arrow -> DuckDB
    arrow_tbl = polars_res.to_arrow()
    zero_copy_res = bench(
        "Arrow zero-copy Polars->DuckDB",
        lambda: con.execute("SELECT * FROM arrow_tbl ORDER BY p99_ms DESC").fetchall(),
    )
    print("\nResult:\n", zero_copy_res)
