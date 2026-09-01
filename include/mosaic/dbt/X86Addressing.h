/*
 * Mosaic — reusable x86-64 ModRM/SIB address decoding.
 * Copyright (C) 2026 seregonwar and Mosaic contributors.
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <mosaic/core/Status.h>
#include <mosaic/dbt/TranslationProfile.h>
namespace mosaic::dbt {
struct X86MemoryAddress { X86Register base = X86Register::None; X86Register index = X86Register::None; uint8_t scale = 1; int64_t displacement = 0; bool ripRelative = false; };
struct X86ModRMOperand {
    uint8_t extension = 0;
    X86Register reg = X86Register::None;
    bool registerDirect = false;
    X86Register rmRegister = X86Register::None;
    X86MemoryAddress memory;
    size_t bytesConsumed = 0;
};
class X86AddressDecoder {
public:
    static core::Status decodeModRM(std::span<const uint8_t> bytes, bool rexR, bool rexX, bool rexB, X86ModRMOperand& out);
};
}  // namespace mosaic::dbt
