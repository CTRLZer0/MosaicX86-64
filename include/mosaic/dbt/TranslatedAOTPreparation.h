/*
 * Mosaic — bundle-local translated AOT preparation.
 * Copyright (C) 2026 seregonwar and Mosaic contributors.
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once
#include <string>
#include <mosaic/core/Status.h>
#include <mosaic/dbt/X86AOTCompiler.h>
namespace mosaic::dbt {
constexpr uint32_t kTranslatedAOTCacheVersion = 4;
struct TranslatedAOTPreparationResult {
    std::string imagePath;
    bool generated = false;
    X86AOTCompileReport compileReport;
};
class TranslatedAOTPreparationService {
public:
    core::Status ensureForBundle(const std::string& bundlePath, TranslatedAOTPreparationResult& result) const;
};
}  // namespace mosaic::dbt
