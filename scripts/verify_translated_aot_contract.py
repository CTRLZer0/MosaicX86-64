#!/usr/bin/env python3
# MosaicX86-64 — translated AOT-only architecture contract verifier.
# Copyright (C) 2026 seregonwar and Mosaic contributors.
# SPDX-License-Identifier: AGPL-3.0-only

from __future__ import annotations

import argparse
from pathlib import Path
import sys

FORBIDDEN_RUNTIME_SOURCES = (
    "X86_64Decoder.cpp",
    "X86AOTCompiler.cpp",
    "X86AOTDependencyCompiler.cpp",
    "TranslationEngine.cpp",
    "X86Addressing.cpp",
    "AArch64Encoder.cpp",
    "DebugJITProvider.cpp",
    "NativeJITProvider.cpp",
    "ExecutableMemory.cpp",
)


def fail(message: str) -> None:
    raise RuntimeError(message)


def text(path: Path) -> str:
    try:
        return path.read_text(encoding="utf-8")
    except OSError as exc:
        fail(f"cannot read {path}: {exc}")


def require(path: Path, value: str, needle: str) -> None:
    if needle not in value:
        fail(f"{path}: missing contract fragment: {needle}")


def verify(module_root: Path) -> None:
    cmake = module_root / "CMakeLists.txt"
    cmake_text = text(cmake)
    require(cmake, cmake_text, "add_library(mosaic_translated_runtime STATIC")
    require(cmake, cmake_text, "add_library(mosaic_dbt STATIC")
    require(cmake, cmake_text, "MOSAIC_TRANSLATED_RUNTIME_AOT_ONLY=1")
    require(cmake, cmake_text, "mosaic::aot")
    require(cmake, cmake_text, "mosaic::codegen")

    runtime_prefix = cmake_text.split("add_library(mosaic_translated_runtime STATIC", 1)[0]
    runtime_sources = runtime_prefix.split("set(MOSAIC_TRANSLATED_RUNTIME_SOURCES", 1)[-1]
    for forbidden in FORBIDDEN_RUNTIME_SOURCES:
        if forbidden in runtime_sources:
            fail(f"{cmake}: executor-only runtime contains generator {forbidden}")

    dispatcher = module_root / "include/mosaic/dbt/TranslatedDispatcher.h"
    dispatcher_text = text(dispatcher)
    require(dispatcher, dispatcher_text, "AOTCoverageFailure")
    if "MissingTarget" in dispatcher_text:
        fail(f"{dispatcher}: runtime target gaps retain fallback terminology")

    session = module_root / "src/TranslatedExecutionSession.cpp"
    session_text = text(session)
    require(session, session_text, "DispatchAction::AOTCoverageFailure")
    require(session, session_text, "RuntimeExitKind::ExternalTarget")

    runtime_c = module_root / "include/mosaic/dbt/TranslatedRuntimeC.h"
    runtime_c_text = text(runtime_c)
    require(runtime_c, runtime_c_text, "int32_t mosaic_translated_carrier_probe")
    if "bool mosaic_translated_carrier_probe" in runtime_c_text:
        fail(f"{runtime_c}: carrier probe ABI must not rely on language bool representation")

    aot_doc = module_root / "docs/AOT_ONLY.md"
    aot_text = text(aot_doc)
    require(aot_doc, aot_text, "runner never translates x86 instructions after guest launch begins")
    require(aot_doc, aot_text, "AOT coverage failure")


def main() -> int:
    parser = argparse.ArgumentParser(description="Verify MosaicX86-64 AOT-only module contracts")
    parser.add_argument("--module-root", type=Path,
                        default=Path(__file__).resolve().parents[1])
    args = parser.parse_args()
    try:
        verify(args.module_root.resolve())
    except RuntimeError as exc:
        print(f"translated AOT module contract: FAIL: {exc}", file=sys.stderr)
        return 1
    print("translated AOT module contract: OK — compiler pre-launch, executor-only runtime")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
