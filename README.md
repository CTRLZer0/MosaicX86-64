# MosaicX86-64

MosaicX86-64 is the experimental x86-64 → AArch64 ahead-of-time translation module used by [Mosaic](https://github.com/CTRLZer0/Mosaic).

It started as Mosaic PR #37 and was split into its own repository once the translator, AOT artifact pipeline, Darwin x86-64 runtime contracts, bridge ABI catalog and test surface became large enough to evolve independently.

## Relationship with Mosaic

MosaicX86-64 is developed independently, but remains a first-class part of Mosaic. Mosaic consumes this repository under `third_party/MosaicX86-64` and builds it in-tree when `MOSAIC_BUILD_DBT=ON`.

The boundary is intentional:

- **MosaicX86-64 owns** x86 decoding/addressing, translation, translated AOT artifacts/carriers, Darwin x86-64 execution contracts, bridge ABI classification, the x86 AOT tool and x86-specific tests.
- **Mosaic owns** reusable loader, AOT preparation/cache, AArch64 codegen, execution/address-space infrastructure, signing, runner isolation and mobile-host integration.

This keeps the translator unplugable without duplicating Mosaic infrastructure, while allowing both projects to progress in parallel.

## AOT-only contract

The iOS/iPadOS path is strictly ahead-of-time. There is no JIT fallback, no runtime x86 translation, no `MAP_JIT`, and no RW→RX executable-memory path. AArch64 code must be produced before launch, packaged into a signed native Mach-O carrier and mapped executable by dyld.

## Building as part of Mosaic

Clone Mosaic with its submodules and enable the translated backend:

```sh
git clone --recurse-submodules https://github.com/CTRLZer0/Mosaic.git
cmake -S Mosaic -B build-x86 -DMOSAIC_BUILD_DBT=ON
cmake --build build-x86 --target mosaic-x86-aot mosaic_x86_translation_test
```

The stable integration targets are `mosaic::dbt` and `mosaic::translated_runtime`.

## Standalone development

MosaicX86-64 deliberately does not duplicate the reusable Mosaic core. Point a standalone build at a compatible Mosaic checkout:

```sh
cmake -S . -B build \
  -DMOSAIC_X86_MOSAIC_SOURCE_DIR=/path/to/Mosaic
cmake --build build
ctest --test-dir build --output-on-failure
```

The standalone configuration imports Mosaic with `MOSAIC_BUILD_DBT=OFF`, then builds this repository's translator and tests against the same `mosaic::core`, `mosaic::loader`, `mosaic::exec`, `mosaic::aot` and `mosaic::codegen` contracts used by the integrated build.

## Current status

The backend is experimental and fail-closed. Intel macOS Mach-O is the first guest personality; the architecture keeps guest ISA, object format and guest OS ABI separate so future personalities such as ELF/Linux can reuse the same translation/artifact/runtime contracts.

See `docs/STATUS.md` and `docs/AOT_ONLY.md`.

## Provenance

Architecture and behavior are studied from public research and architectural documentation only. No Apple Rosetta binaries/runtime bytes, decompiler output, opcode tables or external translator source are copied into this project.

See `docs/PROVENANCE.md`.

## License

AGPL-3.0-only. See `LICENSE`.
