/*
 * Mosaic — architecture-neutral translated block contracts.
 * Copyright (C) 2026 seregonwar and Mosaic contributors.
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once
#include <cstdint>
#include <vector>
namespace mosaic::dbt {
enum class BlockExitKind : uint8_t { Fallthrough, DirectJump, DirectCall, Return, Syscall, IndirectJump, IndirectCall, ConditionalJump };
struct TranslatedBlock {
    uint64_t guestPC = 0;
    uint32_t guestSize = 0;
    std::vector<uint32_t> hostWords;
    BlockExitKind exitKind = BlockExitKind::Fallthrough;
    uint64_t exitTarget = 0;
    uint8_t dynamicTargetHostRegister = 0xff;
};
}  // namespace mosaic::dbt
