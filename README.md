# MosaicX86-64

MosaicX86-64 is the experimental x86-64 → AArch64 ahead-of-time translation frontend used by [Mosaic](https://github.com/CTRLZer0/Mosaic).

It started as Mosaic PR #37 and was split into its own repository once the translator, AOT artifact pipeline, Darwin x86-64 runtime contracts, bridge ABI catalog and test surface became large enough to evolve independently.

## Ownership and dependency direction

MosaicX86-64 is developed independently, but remains a first-class third-party component of Mosaic. Mosaic consumes this repository under `third_party/MosaicX86-64` and builds it in-tree when `MOSAIC_BUILD_DBT=ON`.

The boundary is intentional:

- **MosaicX86-64 owns** x86-64 decoding and addressing, `TranslationEngine`, x86-64 → AArch64 AOT compilation, translated AOT artifacts/carriers, Darwin x86-64 ABI/runtime contracts, x86 bridge ABI classification, the x86 AOT tool and x86-specific tests.
- **MosaicXEC owns** generic heterogeneous execution infrastructure such as XIR semantics/analysis, generic translation caches, trace planning/profiling, schedulers/cost models, CPU/Metal execution tiers, ownership/hazard tracking, Virtual JIT metadata/gateway, telemetry and benchmarks.
- **Mosaic owns** product/runtime orchestration: loader, process/runtime, generic AOT preparation/cache, shared codegen where appropriate, host graphics/Metal device ownership, signing, runner isolation, VFS/address-space and mobile integration.

Dependency direction is one way: MosaicX86-64 may consume public MosaicXEC APIs when generic execution infrastructure is needed; MosaicXEC must not depend on MosaicX86-64. MosaicX86-64 may also consume host/runtime contracts from Mosaic such as `mosaic::exec` guest stack/address-space helpers when those contracts do not belong to MosaicXEC.

In short: **MosaicX86-64 generates/translates work, MosaicXEC executes/optimizes it, and Mosaic orchestrates the product and host resources.**

The public CMake integration targets owned by this repository are `mosaicx86::translator` and `mosaicx86::runtime`. The C++ namespace remains `mosaic::dbt` for source compatibility while ownership lives here.

## AOT-only contract

The iOS/iPadOS path is strictly ahead-of-time. There is no JIT fallback, no runtime x86 translation, no `MAP_JIT`, and no RW→RX executable-memory path. AArch64 code must be produced before launch, packaged into a signed native Mach-O carrier and mapped executable by dyld.

## Building as part of Mosaic

Clone Mosaic with its third-party sources and enable the translated backend:

```sh
git clone --recurse-submodules https://github.com/CTRLZer0/Mosaic.git
cmake -S Mosaic -B build-x86 -DMOSAIC_BUILD_DBT=ON
cmake --build build-x86 --target mosaic-x86-aot mosaic_x86_translation_test
```

Mosaic does not contain a second copy of the translator. `MOSAIC_BUILD_DBT=ON` adds `third_party/MosaicX86-64` to the build and consumes the targets above.

## Standalone development

MosaicX86-64 deliberately does not duplicate reusable Mosaic host infrastructure. Point a standalone build at a compatible Mosaic checkout:

```sh
cmake -S . -B build \
  -DMOSAIC_X86_MOSAIC_SOURCE_DIR=/path/to/Mosaic
cmake --build build
ctest --test-dir build --output-on-failure
```

The standalone configuration imports Mosaic with `MOSAIC_BUILD_DBT=OFF`, then builds this repository against the same `mosaic::core`, `mosaic::loader`, `mosaic::exec`, `mosaic::aot` and `mosaic::codegen` contracts used by the integrated build. Public MosaicXEC targets may be consumed separately when a translator component needs generic execution infrastructure; they are not treated as replacements for Mosaic-owned host helpers.

## Current status

The backend is experimental and fail-closed. Intel macOS Mach-O is the first guest personality; the architecture keeps guest ISA, object format and guest OS ABI separate so future personalities such as ELF/Linux can reuse the same translation/artifact/runtime contracts.

See `docs/STATUS.md` and `docs/AOT_ONLY.md`.

## Provenance

Architecture and behavior are studied from public research and architectural documentation only. No Apple Rosetta binaries/runtime bytes, decompiler output, opcode tables or external translator source are copied into this project.

See `docs/PROVENANCE.md`.

## License

AGPL-3.0-only. See `LICENSE`.
