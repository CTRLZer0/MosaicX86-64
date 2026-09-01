<div align="center">

<img src="https://github.com/CTRLZer0/Mosaic/raw/main/assets/logo-nobg.png" width="440" alt="Mosaic" />

# MosaicX86-64

### x86-64 → AArch64 ahead-of-time translation for the Mosaic ecosystem.

![Guest ISA: x86-64](https://img.shields.io/badge/Guest%20ISA-x86--64-8a63d2?style=flat-square)
![Host ISA: AArch64](https://img.shields.io/badge/Host%20ISA-AArch64-0ea5e9?style=flat-square)
![Execution: AOT only](https://img.shields.io/badge/Execution-AOT%20only-2f6feb?style=flat-square)
![Status: experimental](https://img.shields.io/badge/Status-experimental-f59e0b?style=flat-square)
![Licensing: AGPL / Commercial](https://img.shields.io/badge/Licensing-AGPL%20%2F%20Commercial-3da639?style=flat-square)

[Overview](#overview) · [Architecture](#architecture) · [Project status](#project-status) · [Build](#build) · [Documentation](#documentation)

</div>

---

## Overview

**MosaicX86-64** is the experimental x86-64 → AArch64 ahead-of-time translation frontend and translated runtime used by [Mosaic](https://github.com/CTRLZer0/Mosaic).

Its first guest personality targets **Intel macOS Mach-O applications** on AArch64 hosts. The architecture deliberately keeps guest ISA translation, object format and guest operating-system personality separate so the x86 translation/artifact contracts can evolve without being embedded into Mosaic itself.

> **Translate before launch, publish immutable signed artifacts, and fail closed when coverage or semantics are unknown.**

> [!IMPORTANT]
> The iOS/iPadOS execution path is strictly **AOT-only**. MosaicX86-64 has no JIT fallback, no runtime x86 block translation, no `MAP_JIT` requirement and no RW→RX executable-memory path.

## Architecture

```text
Intel macOS Mach-O
        │
        ▼
Mosaic loader / code discovery
        │
        ▼
MosaicX86-64 decoder + addressing
        │
        ▼
TranslationEngine
        │
        ▼
AArch64 AOT compiler
        │
        ▼
immutable translated artifact graph
        │
        ▼
ARM64 Mach-O carrier + Mosaic signing
        │
        ▼
      dyld
        │
        ▼
executor-only translated runtime
```

All executable AArch64 bytes are produced **before launch**. At runtime, execution is restricted to the immutable precompiled block map and explicitly registered bridge targets. Missing coverage fails deterministically rather than requesting dynamic translation.

### Repository boundary

| Project | Responsibility |
|---|---|
| [Mosaic](https://github.com/CTRLZer0/Mosaic) | Loader, process/runtime, generic AOT preparation/cache, shared codegen, signing, runner isolation and host integration |
| **MosaicX86-64** | x86 decoding/addressing, translation, AOT artifacts/carriers, Darwin x86 runtime and bridge ABI |
| [MosaicXEC](https://github.com/CTRLZer0/MosaicXEC) | Generic XIR execution, scheduling, traces, CPU/Metal tiers and execution telemetry |

**MosaicX86-64 generates/translates, MosaicXEC executes/optimizes generic workloads, and Mosaic orchestrates host/product resources.** MosaicXEC never owns the x86 frontend and must not depend on this repository.

## Public targets

- `mosaicx86::translator` — x86-64 frontend, translator and AOT artifact pipeline.
- `mosaicx86::runtime` — executor-only translated runtime; no decoder/compiler is linked into this target.

The C++ namespace `mosaic::dbt` is retained for source compatibility. Repository ownership lives here.

## Project status

| Area | Status |
|---|---|
| x86-64 decode / ModRM / SIB / RIP-relative addressing | **Implemented subset** |
| Common integer MOV / LEA / ALU forms | **Implemented subset** |
| Direct and bounded indirect control flow | **Implemented experimental path** |
| Immutable translated artifact / graph carrier pipeline | **Implemented experimental path** |
| Executor-only translated runtime | **Implemented experimental path** |
| External bridge ABI classification | **In development / fail-closed** |
| Persistent guest RFLAGS coverage | **In development** |
| Darwin syscall / TLS / signal / commpage surfaces | **Incomplete** |
| SSE2 / SSE4 → NEON | **Planned** |
| AVX lowering | **Future work** |
| ELF / Linux guest personality | **Architectural future target** |
| End-to-end broad Intel macOS compatibility | **Not yet a project claim** |

See [`docs/STATUS.md`](docs/STATUS.md) for the detailed coverage model and current milestones.

## Build

MosaicX86-64 reuses Mosaic host infrastructure instead of duplicating it. A standalone development build therefore points at a compatible Mosaic checkout.

### Requirements

- CMake **3.28+**
- C++20 toolchain
- compatible Mosaic source checkout
- macOS/Darwin when building the `mosaic-x86-aot` host tool

### Standalone development

```bash
cmake -S . -B build -G Ninja \
  -DMOSAIC_X86_MOSAIC_SOURCE_DIR=/path/to/Mosaic
cmake --build build
ctest --test-dir build --output-on-failure
```

Optional XEC integration work can point at a MosaicXEC checkout without making it a mandatory dependency:

```bash
cmake -S . -B build -G Ninja \
  -DMOSAIC_X86_MOSAIC_SOURCE_DIR=/path/to/Mosaic \
  -DMOSAIC_X86_XEC_SOURCE_DIR=/path/to/MosaicXEC
```

### Embedded in Mosaic

Mosaic consumes this repository as an external source and links the public targets above. It should not contain a second copy of the x86 translator.

## Repository

| Path | Purpose |
|---|---|
| `include/` | Public translator/runtime contracts |
| `src/` | Decoder, translator, artifact, carrier and runtime implementation |
| `tools/` | Host-side x86 AOT tooling |
| `tests/` | Translation, ABI, runtime and AOT-only contract coverage |
| `scripts/` | Structural verification tooling |
| `docs/` | AOT policy, status, provenance and licensing |

## Documentation

- **[Translation status](docs/STATUS.md)** — current pipeline, compiler coverage and milestones.
- **[AOT-only contract](docs/AOT_ONLY.md)** — non-negotiable execution-memory policy.
- **[Provenance](docs/PROVENANCE.md)** — clean-room research and source-origin policy.
- **[Dual licensing](docs/DUAL_LICENSING.md)** — Community, Commercial and Private Preview channels.
- **[Contributor License Agreement](docs/legal/CONTRIBUTOR_LICENSE_AGREEMENT.md)** — contributor rights required to preserve dual licensing.
- **[Contributing](CONTRIBUTING.md)** — architecture, testing and provenance expectations.
- **[Security policy](SECURITY.md)** — private vulnerability reporting guidance.

## Engineering principles

MosaicX86-64 is designed around deterministic pre-launch translation rather than runtime patching. New compiler work should preserve fail-closed semantics, reuse existing decoder/addressing/codegen contracts before adding parallel machinery, and keep translated-runtime dependencies smaller than compiler dependencies.

The project uses public architectural documentation and clean-room behavioral research. Proprietary Rosetta binaries, decompiler output, private Apple implementation source and copied external translator tables do not belong in this repository.

## Licensing

MosaicX86-64 follows the same three-channel licensing model as Mosaic for material whose copyright holders have granted the necessary rights:

- **Community:** MosaicX86-64-owned source is available under **GNU Affero General Public License v3.0 only (`AGPL-3.0-only`)**.
- **Commercial / Professional:** authorized licensors may grant separate commercial or enterprise rights under [`LICENSE-COMMERCIAL.md`](LICENSE-COMMERCIAL.md) and an applicable Order Form.
- **Private Preview:** non-public prerelease/testing builds may be supplied under [`LICENSE-PRIVATE-PREVIEW.md`](LICENSE-PRIVATE-PREVIEW.md).

The commercial license covers only MosaicX86-64-owned material. It grants **no rights** to Apple Rosetta, proprietary Apple software, externally owned research material or other third-party content.

See [`docs/DUAL_LICENSING.md`](docs/DUAL_LICENSING.md) and [`docs/PROVENANCE.md`](docs/PROVENANCE.md) for the complete policy and clean-room boundary.
