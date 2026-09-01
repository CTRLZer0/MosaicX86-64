# Security Policy

MosaicX86-64 translates untrusted guest code and produces executable AArch64 artifacts. Reports involving decoder correctness, bounds safety, artifact validation, bridge ABI handling, address-space isolation or AOT coverage enforcement are security-sensitive.

## Reporting a vulnerability

Please do **not** publish exploit details in a public issue.

Use GitHub's private vulnerability reporting / Security Advisory flow for this repository when available. If private reporting is not exposed by GitHub, contact a project maintainer through an existing private channel before sharing technical details publicly.

A useful report includes:

- the affected revision and component;
- guest bytes, Mach-O fixture or translated artifact needed to reproduce the issue;
- expected versus observed translation/runtime behavior;
- whether the issue can escape the immutable AOT coverage model;
- memory-safety or host-control-flow impact; and
- any proposed mitigation.

## Security-sensitive areas

Particular care is expected around:

- instruction-length, prefix, ModRM/SIB and displacement parsing;
- guest/host integer-width and sign-extension semantics;
- guest-address arithmetic and relocation mapping;
- indirect CALL/JMP/RET target validation;
- translated artifact and carrier layout validation;
- external bridge ABI classification;
- guest stack/address-space separation;
- AOT block-map coverage enforcement; and
- any change that could create writable executable host memory.

## AOT-only security invariant

The supported iOS/iPadOS design must not introduce runtime x86 translation, `MAP_JIT`, unrestricted RWX mappings or RW→RX generated-code flows. A report showing that runtime execution can reach code outside the immutable precompiled/registered target set is especially important.

## Supported versions

MosaicX86-64 is experimental and currently supports the active development line rather than stable release branches.

## Disclosure

Please allow maintainers reasonable time to reproduce, patch and coordinate a fix before public disclosure. Security fixes should strengthen reusable decoder, compiler, artifact or runtime invariants rather than special-case one input.