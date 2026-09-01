# x86-64 translation status

MosaicX86-64 is an **experimental, fail-closed AOT backend**. Its first personality targets Intel macOS Mach-O applications on AArch64 hosts. The architecture keeps guest ISA translation, object format and guest OS personality separate so the same compiler/artifact/runtime contracts can later support ELF/Linux without forking the core.

The iOS/iPadOS path is strictly AOT-only. See [`AOT_ONLY.md`](AOT_ONLY.md) for the non-negotiable execution contract.

## Module boundary

MosaicX86-64 owns the x86 decoder/addressing layer, translated artifact/carrier format, translation engine, Darwin x86 runtime contracts, bridge ABI catalog, host AOT tool and x86-specific tests.

Mosaic retains the reusable loader/code discovery, AOT cache/preparation lifecycle, AArch64 code generator, guest execution/address-space primitives, code signing, runner isolation and mobile integration. The repository is consumed by Mosaic as `third_party/MosaicX86-64` while retaining the stable CMake targets `mosaic::dbt` and `mosaic::translated_runtime`.

## Current pipeline

```text
Intel Mach-O
    -> Mosaic MachOLoader / MappedImage
    -> Mosaic MachOCodeDiscovery
    -> X86_64Decoder + X86AddressDecoder
    -> TranslationEngine
    -> Mosaic AArch64Encoder
    -> immutable TranslatedAOT (.aotx)
    -> TranslatedMachOCarrierBuilder
    -> ARM64 Mach-O dylib carrier
    -> Mosaic signing pipeline
    -> dyld / dlopen
    -> executor-only MTR.framework
    -> TranslatedExecutionSession -> DarwinX86Runtime
```

All executable AArch64 bytes are generated **before launch**. The mobile runtime never requests executable writable memory and never generates replacement blocks after execution begins.

## AOT coverage model

Only guest PCs present in the precompiled block table may execute. An uncovered PC produces `AOTCoverageFailure` and execution stops deterministically. It is not a runtime translation request and there is no JIT fallback.

Coverage currently grows from `LC_MAIN`, exports/resolver targets, `LC_FUNCTION_STARTS`, initializers, direct branch/call/fallthrough closure and both statically known outcomes of supported conditional branches. Indirect CALL/JMP/RET are executable only when the selected target is already in the immutable PC map.

## Execution ABI

The Darwin profile currently uses the public-research Rosetta-style mapping `RAX..R15 -> X0..X15`, with guest RSP therefore mapped to X4. Mosaic reserves X16 for dynamic/conditional guest-PC targets, X17 for guest-address scratch, X26/X27 for invoker state and X28 for guest-address bias. Guest RSP never aliases host SP.

## Next milestones

1. Persistent/lazy x86 RFLAGS across translated blocks while keeping the local NZCV fast path.
2. Broader integer ALU/shifts/group encodings.
3. Darwin syscall, TLS, signal/exception and commpage/CPU-feature surfaces.
4. Relocation/fixup and Objective-C/runtime callable-target discovery.
5. Full private x86 dylib dependency graphs.
6. SSE2/SSE4 → NEON and later useful AVX lowering.
7. Robust stack/heap/TLS/mmap guest address management.
8. ELF/Linux personality on the same ISA/artifact/executor contracts.
9. End-to-end device validation and cold-AOT versus warm-carrier benchmarks.
