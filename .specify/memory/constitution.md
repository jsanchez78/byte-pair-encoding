<!--
Sync Impact Report
- Version change: none -> 1.0.0 (initial ratification)
- Modified principles: initial creation
- Added sections: Core Principles (I–V), Technical Constraints & Baselines, Development Workflow & Quality Gates, Governance
- Removed sections: none
- Follow-up TODOs: none
-->

# byte-pair-encoding Constitution

## Core Principles

### I. Benchmark Before Assuming
Every performance optimization claim MUST be backed by a repeatable benchmark measuring warmup, monotonic timing (`time.perf_counter()`), and percentile latencies (`p50`, `p95`, `p99`) where applicable. Averages alone MUST NOT be used to evaluate latency-sensitive code.

### II. Correctness & Type Safety First
Fast implementations (vectorized, batched, streamed, or native) MUST be verified against a clear reference implementation or strict contract check (e.g., `np.allclose`, `pytest`, `zip(..., strict=True)`). Public interfaces MUST use Python 3.14 type annotations and explicit schemas.

### III. Simplicity & Incremental Evolution
Prefer the simplest working design that satisfies the current milestone. Use established patterns (Strategy, Chain of Responsibility, Specification) only where they keep routing, orchestration, or extension seams cleanly separated. Avoid premature distributed complexity when single-node execution suffices.

### IV. Non-Blocking Control Plane
Orchestration and serving layers MUST NOT block the async event loop with synchronous I/O or CPU-bound work. CPU-heavy operations MUST be offloaded to worker threads/processes or native vectorized libraries (NumPy, Polars, DuckDB, Rust/C++).

### V. Reproducible Local-First Tooling
All Python dependencies MUST be declared in `pyproject.toml` and managed with `uv`. Code MUST pass `ruff check .`, `ruff format --check .`, and `pytest` locally and in CI before merging.

## Technical Constraints & Baselines

- **Runtime:** Python `>=3.14` managed with `uv` (`.venv` excluded from git); C++ components built via `CMakeLists.txt`.
- **Hardware Baseline:** ASUS Zenbook (AMD Ryzen AI 9 465, 10C/20T, Radeon 880M, ~15 GiB RAM in WSL2).
- **Recorded Baselines:**
  - `embedding.py`: Naive Python GEMV `4.493 ms` vs. NumPy GEMV `0.0092 ms` (`~487x` speedup).
  - `03_columnar_bench.py` (2M rows): `parquet/zstd-3` (`17.8 MB`, `40.5 ms` median) outperformed `parquet/snappy`, `arrow_ipc/lz4`, and `arrow_ipc/raw` for disk scans.

## Development Workflow & Quality Gates

- Use Spec Kit (`speckit-specify` → `speckit-plan` → `speckit-tasks` → `speckit-implement`) for multi-file features and milestones; small one-off benchmarks do not require a full spec.
- CI (`.github/workflows/ci.yml`) enforces: `uv sync --group dev`, `uv run ruff check .`, `uv run ruff format --check .`, and `uv run pytest`.
- Feature work happens on feature branches (`feature/...`); keep generated artifacts (`data/`, `.venv/`, caches) out of git.

## Governance

This constitution supersedes ad-hoc practices for this repository. Amendments require updating the version according to semantic versioning:
- **MAJOR:** Backward-incompatible principle removals or redefinitions.
- **MINOR:** New principle or materially expanded section.
- **PATCH:** Clarifications, wording, or non-semantic fixes.

**Version**: 1.0.0 | **Ratified**: 2026-12-22 | **Last Amended**: 2026-12-22
