/*
 * MosaicX86-64 — compatibility adapter for Mosaic translated bridge ABI.
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <mosaic/exec/TranslatedBridgeABI.h>

namespace mosaic::dbt {
using TranslatedBridgeCallingConvention = exec::TranslatedBridgeCallingConvention;
using TranslatedBridgeValueClass = exec::TranslatedBridgeValueClass;
using TranslatedBridgeABI = exec::TranslatedBridgeABI;
inline constexpr size_t kTranslatedBridgeMaximumArguments =
    exec::kTranslatedBridgeMaximumArguments;
}  // namespace mosaic::dbt
