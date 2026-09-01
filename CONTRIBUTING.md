# Contributing to MosaicX86-64

MosaicX86-64 welcomes contributions to the x86-64 frontend, AOT compiler, translated artifact pipeline and executor-only runtime. The project has unusually strict architecture and provenance constraints because it targets compatibility with a proprietary platform while remaining clean-room and AOT-only.

## Read first

Before changing translation behavior, read:

- [`README.md`](README.md) for repository ownership;
- [`docs/STATUS.md`](docs/STATUS.md) for current compiler/runtime coverage;
- [`docs/AOT_ONLY.md`](docs/AOT_ONLY.md) for the execution-memory contract;
- [`docs/PROVENANCE.md`](docs/PROVENANCE.md) for clean-room rules; and
- [`docs/DUAL_LICENSING.md`](docs/DUAL_LICENSING.md) for the repository licensing model.

## Non-negotiable architecture rules

Contributions must preserve the following boundaries:

- x86-64 decoding, addressing and `TranslationEngine` remain owned by MosaicX86-64;
- reusable Mosaic loader, AOT, codegen, signing and host/runtime helpers should be reused rather than copied here;
- generic XIR execution/scheduling machinery belongs in MosaicXEC, not in the x86 frontend;
- the iOS/iPadOS path remains AOT-only;
- no runtime x86 translation fallback may be introduced; and
- unsupported semantics must fail closed rather than silently emit approximate code.

## Clean-room and provenance

Do not submit:

- Apple Rosetta binaries or extracted runtime bytes;
- decompiler output from proprietary Apple software;
- copied proprietary opcode/ABI tables;
- confidential platform source;
- third-party translator source that cannot be legally incorporated; or
- generated code whose source/provenance prevents redistribution.

Public architecture manuals, ABI documentation, public research papers and independently written behavioral tests are appropriate sources. When a contribution relies on external research, identify it in the pull request and update [`docs/PROVENANCE.md`](docs/PROVENANCE.md) when the repository should preserve that reference.

## Compiler expectations

Translation changes should:

- reuse existing decode/addressing helpers and codegen paths;
- preserve exact guest-width and flag semantics;
- keep uncovered control flow deterministic;
- avoid hidden runtime patching assumptions;
- keep bridge ABI classification explicit;
- include contract tests for new instruction families or edge cases; and
- consider translated-runtime footprint when adding dependencies.

## Contributor License Agreement

MosaicX86-64 uses the Mosaic dual-licensing model. External contributions therefore require acceptance of [`docs/legal/CONTRIBUTOR_LICENSE_AGREEMENT.md`](docs/legal/CONTRIBUTOR_LICENSE_AGREEMENT.md) before merge so the contributor keeps copyright while granting the project sufficient rights to distribute accepted contributions under Community, Commercial and Private Preview terms.

A pull request alone is not CLA acceptance unless the repository later enables an explicitly reviewed electronic acceptance workflow. Until then, maintainers must obtain a durable written acceptance before merging an external contribution.

The CLA cannot grant rights over Apple, Rosetta, or other third-party material the contributor does not own.

## Pull requests

A good pull request explains:

1. the guest instruction/ABI/runtime behavior being added;
2. the architectural source used to establish semantics;
3. why the change belongs in MosaicX86-64;
4. AOT-only implications and failure behavior; and
5. tests or translated fixtures used for validation.

Prefer focused, reviewable changes over large rewrites of working decoder/compiler infrastructure.

## Licensing

Community releases of MosaicX86-64-owned source use `AGPL-3.0-only`. Authorized licensors may separately offer MosaicX86-64-owned material under the repository's Commercial or Private Preview terms. Third-party material retains its original rights and license requirements.

By contributing, you must have the right to submit the material and, for external contributions, satisfy the CLA process described above.
