/*
 * Mosaic — translated artifact Mach-O carrier.
 * Copyright (C) 2026 seregonwar and Mosaic contributors.
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once
#include <cstdint>
#include <span>
#include <string>
#include <mosaic/core/Status.h>
#include <mosaic/dbt/TranslatedAOT.h>
#include <mosaic/loader/MachODylibBuilder.h>
namespace mosaic::dbt {
struct TranslatedMachOCarrierOptions {
    std::string installName = "@rpath/MosaicTranslated.dylib";
    uint32_t platform = loader::kMachOPlatformIOS;
    uint32_t minimumOS = 0x00110400U;
    uint32_t sdkVersion = 0x00110400U;
};
struct TranslatedMachOCarrierResult { loader::MachODylibBuildResult image; };
class TranslatedMachOCarrierBuilder {
public:
    core::Status build(const TranslatedAOTDescription& description, std::span<const uint8_t> code, std::span<const uint8_t> guestPayload, const TranslatedMachOCarrierOptions& options, TranslatedMachOCarrierResult& out) const;
    core::Status build(const TranslatedAOTDescription& description, std::span<const uint8_t> code, std::span<const uint8_t> guestPayload, std::span<const uint8_t> bridgeTable, const TranslatedMachOCarrierOptions& options, TranslatedMachOCarrierResult& out) const;
};
}  // namespace mosaic::dbt
