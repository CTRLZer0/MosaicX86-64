## Summary

Describe the x86-64 instruction, ABI, artifact or runtime behavior changed by this PR.

## Architecture / AOT contract

- [ ] The change preserves the AOT-only execution model.
- [ ] No runtime x86 translation, `MAP_JIT`, RWX or RW→RX generated-code path was introduced.
- [ ] Unsupported semantics remain fail-closed.
- [ ] Generic execution functionality was not duplicated from MosaicXEC.
- [ ] Reusable Mosaic host/runtime infrastructure was reused where appropriate.

## Provenance

List the public architectural documentation or independent research used to establish behavior.

- [ ] No proprietary Rosetta bytes/source/decompiler output were copied.
- [ ] Any third-party material is identified with license and origin.

## Validation

List instruction fixtures, contract tests, translated artifacts or runtime checks used to validate the change.

## Compatibility impact

Note changes to guest ABI mapping, artifact format, bridge ABI, coverage behavior or public CMake targets.
