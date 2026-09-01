# x86-64 translation status

MosaicX86-64 is an **experimental, fail-closed AOT frontend/runtime**. Its first personality targets Intel macOS Mach-O applications on AArch64 hosts. The architecture keeps guest ISA translation, object format and guest OS personality separate so future personalities such as ELF/Linux can reuse the same translation/artifact contracts without moving x86 ownership into Mosaic or MosaicXEC.

The iOS/iPadOS path is strictly AOT-only. See [`AOT_ONLY.md`](AOT_ONLY.md) for the non-negotiable execution contract.

## Module boundary

MosaicX86-64 owns the x86 decoder/addressing layer, `TranslationEngine`, x86-64 → AArch64 AOT compiler, translated artifact/carrier format, Darwin x86 runtime contracts, bridge ABI catalog, host AOT tool and x86-specific tests.

Mosaic retains reusable product/runtime infrastructure: loader/code discovery, generic AOT cache/preparation, shared AArch64 codegen, guest stack/address-space helpers, code signing, runner isolation and mobile integration. Mosaic consumes this repository as `third_party/MosaicX86-64` and builds the public targets `mosaicx86::translator` and `mosaicx86::runtime`.

MosaicXEC owns generic heterogeneous execution infrastructure only: XIR, analysis/dataflow/liveness, translation caches, trace planning/materialization, scheduling/cost models, CPU/Metal execution tiers, ownership/hazard tracking, Virtual JIT metadata/gateway, telemetry and benchmarks. MosaicX86-64 may consume public `mosaicxec::core` / `mosaicxec::metal` APIs when needed; MosaicXEC must not depend on MosaicX86-64.

The existing `mosaic::dbt` C++ namespace is currently retained for source compatibility. It does not imply repository ownership.

## Current pipeline

```text
Intel Mach-O
    -> Mosaic MachOLoader / MappedImage
    -> Mosaic MachOCodeDiscovery
    -> MosaicX86-64 X86_64Decoder + X86AddressDecoder
    -> MosaicX86-64 TranslationEngine
    -> shared Mosaic AArch64Encoder
    -> immutable TranslatedAOT (.aotx)
    -> dependency graph + translated graph carrier
    -> ARM64 Mach-O dylib carrier
    -> Mosaic signing pipeline
    -> dyld / dlopen
    -> MosaicX86-64 executor-only translated runtime
```

All executable AArch64 bytes are generated **before launch**. The runtime never requests executable writable memory and never generates replacement x86 blocks after execution begins.

## AOT coverage model

Only guest PCs present in the precompiled block table may execute. An uncovered PC produces `AOTCoverageFailure` and execution stops deterministically. It is not a runtime translation request and there is no JIT fallback.

Coverage grows from static Mach-O code discovery plus direct control-flow closure. Private x86 dependency images are compiled into the same pre-launch graph. External function imports receive immutable guest bridge PCs and typed ABI records; bridge records with an unclassified ABI fail closed before carrier publication.

Indirect CALL/JMP/RET remain executable only when the selected target is already represented by the immutable precompiled map or by an explicitly registered external bridge target.

## Execution ABI

The Darwin profile currently uses the public-research Rosetta-style mapping `RAX..R15 -> X0..X15`, with guest RSP therefore mapped to X4. X16 is reserved for dynamic/conditional guest-PC targets, X17 for guest-address scratch, X26/X27 for invoker state and X28 for guest-address bias. Guest RSP never aliases host SP.

## Implemented compiler slice

The current frontend includes reusable ModRM/SIB and RIP-relative addressing, 32/64-bit MOV/LEA forms, stack operations, direct and indirect control flow, CMP/TEST, common integer ADD/SUB/AND/OR/XOR forms, immediate and memory RMW forms, local NZCV-backed Jcc lowering and deterministic fail-closed behavior for unsupported semantics.

## Next milestones

1. Persistent/lazy x86 RFLAGS across translated blocks while keeping the local NZCV fast path.
2. Broader integer shifts/rotates and remaining high-frequency group encodings.
3. Darwin syscall, TLS, signal/exception and commpage/CPU-feature surfaces.
4. Broader Objective-C/runtime callable-target and ABI metadata reuse.
5. SSE2/SSE4 → NEON and later useful AVX lowering.
6. Robust stack/heap/TLS/mmap guest address management.
7. Selective integration with MosaicXEC public execution APIs without moving the x86 frontend into XEC.
8. ELF/Linux personality on the same ISA/artifact/executor contracts.
9. End-to-end device validation and cold-AOT versus warm-carrier benchmarks.
