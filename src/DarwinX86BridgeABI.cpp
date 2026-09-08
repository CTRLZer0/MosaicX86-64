/*
 * MosaicX86-64 — compatibility adapter for Mosaic Darwin bridge ABI catalog.
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#include <mosaic/dbt/DarwinX86BridgeABI.h>

#include <mosaic/exec/DarwinBridgeABI.h>

namespace mosaic::dbt {

TranslatedBridgeABI darwinX86BridgeABIForSymbol(std::string_view symbolName) {
    return exec::darwinBridgeABIForSymbol(symbolName);
}

}  // namespace mosaic::dbt
