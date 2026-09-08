cmake_minimum_required(VERSION 3.28)

if(TARGET mosaicx86::translator)
    return()
endif()

set(MOSAIC_X86_IS_TOP_LEVEL OFF)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(MOSAIC_X86_IS_TOP_LEVEL ON)
    project(MosaicX86_64
        VERSION 0.1.0
        DESCRIPTION "MosaicX86-64 x86-64 to AArch64 AOT frontend and runtime"
        LANGUAGES C CXX)

    set(CMAKE_CXX_STANDARD 20)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)

    option(MOSAIC_X86_BUILD_TESTS "Build MosaicX86-64 tests" ON)
    option(MOSAIC_X86_BUILD_HOST_TOOLS "Build MosaicX86-64 host tools" ON)
    set(MOSAIC_X86_MOSAIC_SOURCE_DIR "" CACHE PATH
        "Path to a compatible Mosaic checkout for standalone development")
    set(MOSAIC_X86_XEC_SOURCE_DIR "" CACHE PATH
        "Optional path to MosaicXEC when developing XEC-backed execution integration")

    # MosaicX86-64 owns translation, but deliberately reuses Mosaic product/runtime
    # infrastructure such as loaders, AOT preparation, codegen and guest address
    # helpers. A standalone checkout therefore imports a compatible Mosaic tree.
    if(NOT TARGET mosaic::core)
        if(NOT MOSAIC_X86_MOSAIC_SOURCE_DIR)
            message(FATAL_ERROR
                "Standalone MosaicX86-64 builds require -DMOSAIC_X86_MOSAIC_SOURCE_DIR=/path/to/Mosaic")
        endif()
        get_filename_component(MOSAIC_X86_MOSAIC_SOURCE_DIR
            "${MOSAIC_X86_MOSAIC_SOURCE_DIR}" ABSOLUTE)
        if(NOT EXISTS "${MOSAIC_X86_MOSAIC_SOURCE_DIR}/CMakeLists.txt")
            message(FATAL_ERROR "MOSAIC_X86_MOSAIC_SOURCE_DIR is not a Mosaic source tree")
        endif()

        # Do not let the host recursively import this repository while it is the
        # top-level project. Keep both names during the architectural transition.
        set(MOSAIC_BUILD_X86_64 OFF CACHE BOOL "" FORCE)
        set(MOSAIC_BUILD_DBT OFF CACHE BOOL "" FORCE)
        set(MOSAIC_BUILD_TESTS OFF CACHE BOOL "" FORCE)
        set(MOSAIC_BUILD_HOST_TOOLS OFF CACHE BOOL "" FORCE)
        set(MOSAIC_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
        add_subdirectory("${MOSAIC_X86_MOSAIC_SOURCE_DIR}"
            "${CMAKE_BINARY_DIR}/mosaic-host" EXCLUDE_FROM_ALL)
    endif()

    # XEC is intentionally optional at this layer. MosaicX86-64 may consume its
    # public execution APIs, but XEC must never depend back on MosaicX86-64.
    if(MOSAIC_X86_XEC_SOURCE_DIR AND NOT TARGET mosaicxec::core)
        get_filename_component(MOSAIC_X86_XEC_SOURCE_DIR
            "${MOSAIC_X86_XEC_SOURCE_DIR}" ABSOLUTE)
        if(NOT EXISTS "${MOSAIC_X86_XEC_SOURCE_DIR}/CMakeLists.txt")
            message(FATAL_ERROR "MOSAIC_X86_XEC_SOURCE_DIR is not a MosaicXEC source tree")
        endif()
        add_subdirectory("${MOSAIC_X86_XEC_SOURCE_DIR}"
            "${CMAKE_BINARY_DIR}/mosaicxec" EXCLUDE_FROM_ALL)
    endif()
else()
    set(MOSAIC_X86_BUILD_TESTS ${MOSAIC_BUILD_TESTS})
    set(MOSAIC_X86_BUILD_HOST_TOOLS ${MOSAIC_BUILD_HOST_TOOLS})
endif()

if(NOT COMMAND mosaic_enable_warnings)
    function(mosaic_enable_warnings target)
        if(MSVC)
            target_compile_options(${target} PRIVATE /W4)
        else()
            target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
        endif()
    endfunction()
endif()

foreach(required_target IN ITEMS
        mosaic::core mosaic::loader mosaic::exec mosaic::aot mosaic::codegen)
    if(NOT TARGET ${required_target})
        message(FATAL_ERROR "MosaicX86-64 requires Mosaic host target ${required_target}")
    endif()
endforeach()

# Executor-only x86 translated runtime. It is owned by MosaicX86-64; Mosaic only
# hosts/resources it. No decoder, compiler or code generator is linked here.
set(MOSAIC_X86_RUNTIME_SOURCES
    src/DarwinX86Runtime.cpp
    src/TranslatedAOTValidation.cpp
    src/TranslatedBridgeTable.cpp
    src/TranslatedDispatcher.cpp
    src/TranslatedExecutionSession.cpp
    src/TranslatedRuntimeC.cpp
    src/TranslationProfile.cpp)

add_library(mosaicx86_runtime STATIC ${MOSAIC_X86_RUNTIME_SOURCES})
add_library(mosaicx86::runtime ALIAS mosaicx86_runtime)
target_include_directories(mosaicx86_runtime PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(mosaicx86_runtime PUBLIC
    mosaic::core
    mosaic::loader
    mosaic::exec)
target_compile_definitions(mosaicx86_runtime PUBLIC
    MOSAIC_X86_TRANSLATED_RUNTIME_AOT_ONLY=1)
mosaic_enable_warnings(mosaicx86_runtime)

# x86-64 frontend/compiler/packager. TranslationEngine remains here by design;
# MosaicXEC provides generic execution machinery, never the x86 frontend itself.
set(MOSAIC_X86_TRANSLATOR_SOURCES
    src/DarwinX86BridgeABI.cpp
    src/TranslatedAOT.cpp
    src/TranslatedAOTGraphCarrier.cpp
    src/TranslatedAOTGraphPreparation.cpp
    src/TranslatedAOTLayout.cpp
    src/TranslatedAOTMapping.cpp
    src/TranslatedAOTPreparation.cpp
    src/TranslatedMachOCarrier.cpp
    src/TranslationEngine.cpp
    src/X86Addressing.cpp
    src/X86AOTCompiler.cpp
    src/X86AOTDependencyCompiler.cpp
    src/X86_64Decoder.cpp)

add_library(mosaicx86_translator STATIC ${MOSAIC_X86_TRANSLATOR_SOURCES})
add_library(mosaicx86::translator ALIAS mosaicx86_translator)
# Backward-compatible Mosaic target name; the implementation remains owned by
# the external MosaicX86-64 frontend.
if(NOT TARGET mosaic::dbt)
    add_library(mosaic::dbt ALIAS mosaicx86_translator)
endif()
target_include_directories(mosaicx86_translator PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(mosaicx86_translator PUBLIC
    mosaicx86::runtime
    mosaic::aot
    mosaic::codegen)
mosaic_enable_warnings(mosaicx86_translator)

# Do not link MosaicXEC merely because it is present. Components that start
# consuming XIR/scheduling/execution APIs must link the narrow public target they
# actually use (normally mosaicxec::core, optionally mosaicxec::metal).

if(MOSAIC_X86_BUILD_HOST_TOOLS AND CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    add_executable(mosaic-x86-aot tools/mosaic-x86-aot.cpp)
    target_link_libraries(mosaic-x86-aot PRIVATE mosaicx86::translator)
    mosaic_enable_warnings(mosaic-x86-aot)
endif()

if(MOSAIC_X86_BUILD_TESTS)
    enable_testing()

    add_executable(mosaic_x86_translation_test tests/x86_translation_test.cpp)
    target_link_libraries(mosaic_x86_translation_test PRIVATE mosaicx86::translator)
    mosaic_enable_warnings(mosaic_x86_translation_test)
    add_test(NAME x86_translation_contracts COMMAND mosaic_x86_translation_test)

    add_executable(mosaic_x86_alu_test tests/x86_alu_test.cpp)
    target_link_libraries(mosaic_x86_alu_test PRIVATE mosaicx86::translator)
    mosaic_enable_warnings(mosaic_x86_alu_test)
    add_test(NAME x86_integer_alu_contracts COMMAND mosaic_x86_alu_test)

    add_executable(mosaic_x86_compiler_glue_test tests/x86_compiler_glue_test.cpp)
    target_link_libraries(mosaic_x86_compiler_glue_test PRIVATE mosaicx86::translator)
    mosaic_enable_warnings(mosaic_x86_compiler_glue_test)
    add_test(NAME x86_compiler_glue_contracts COMMAND mosaic_x86_compiler_glue_test)

    add_executable(mosaic_x86_width_test tests/x86_width_test.cpp)
    target_link_libraries(mosaic_x86_width_test PRIVATE mosaicx86::translator)
    mosaic_enable_warnings(mosaic_x86_width_test)
    add_test(NAME x86_operand_width_contracts COMMAND mosaic_x86_width_test)

    add_executable(mosaic_translated_external_target_test
        tests/translated_external_target_test.cpp)
    target_link_libraries(mosaic_translated_external_target_test
        PRIVATE mosaicx86::runtime)
    mosaic_enable_warnings(mosaic_translated_external_target_test)
    add_test(NAME translated_external_target_contracts
        COMMAND mosaic_translated_external_target_test)

    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        add_test(NAME translated_aot_only_module_contract
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/verify_translated_aot_contract.py"
                --module-root "${CMAKE_CURRENT_SOURCE_DIR}")
    endif()
endif()
