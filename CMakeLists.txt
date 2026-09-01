cmake_minimum_required(VERSION 3.28)

if(TARGET mosaic::dbt)
    return()
endif()

set(MOSAIC_X86_IS_TOP_LEVEL OFF)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(MOSAIC_X86_IS_TOP_LEVEL ON)
    project(MosaicX86_64
        VERSION 0.1.0
        DESCRIPTION "Mosaic x86-64 to AArch64 AOT translation module"
        LANGUAGES C CXX)

    set(CMAKE_CXX_STANDARD 20)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)

    option(MOSAIC_X86_BUILD_TESTS "Build MosaicX86-64 tests" ON)
    option(MOSAIC_X86_BUILD_HOST_TOOLS "Build MosaicX86-64 host tools" ON)
    set(MOSAIC_X86_MOSAIC_SOURCE_DIR "" CACHE PATH
        "Path to a compatible Mosaic checkout for standalone development")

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

        # Prevent the parent Mosaic checkout from recursively importing this
        # module. Only its reusable infrastructure is needed in standalone mode.
        set(MOSAIC_BUILD_DBT OFF CACHE BOOL "" FORCE)
        set(MOSAIC_BUILD_TESTS OFF CACHE BOOL "" FORCE)
        set(MOSAIC_BUILD_HOST_TOOLS OFF CACHE BOOL "" FORCE)
        set(MOSAIC_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
        add_subdirectory("${MOSAIC_X86_MOSAIC_SOURCE_DIR}"
            "${CMAKE_BINARY_DIR}/mosaic-core" EXCLUDE_FROM_ALL)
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
        message(FATAL_ERROR "MosaicX86-64 requires ${required_target}")
    endif()
endforeach()

# The translated runtime is intentionally a separate product from the AOT
# compiler. iOS runners link only this target: no decoder, code generator or
# compiler translation unit is reachable after guest launch.
set(MOSAIC_TRANSLATED_RUNTIME_SOURCES
    src/DarwinX86Runtime.cpp
    src/TranslatedAOTValidation.cpp
    src/TranslatedBridgeTable.cpp
    src/TranslatedDispatcher.cpp
    src/TranslatedExecutionSession.cpp
    src/TranslatedRuntimeC.cpp
    src/TranslationProfile.cpp)

add_library(mosaic_translated_runtime STATIC ${MOSAIC_TRANSLATED_RUNTIME_SOURCES})
add_library(mosaic::translated_runtime ALIAS mosaic_translated_runtime)
target_include_directories(mosaic_translated_runtime PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(mosaic_translated_runtime PUBLIC
    mosaic::core
    mosaic::loader
    mosaic::exec)
target_compile_definitions(mosaic_translated_runtime PUBLIC
    MOSAIC_TRANSLATED_RUNTIME_AOT_ONLY=1)
mosaic_enable_warnings(mosaic_translated_runtime)

# Pre-launch compiler/packager. Every source capable of decoding x86 or emitting
# AArch64 lives here and is never linked into the runner slots.
set(MOSAIC_DBT_COMPILER_SOURCES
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

add_library(mosaic_dbt STATIC ${MOSAIC_DBT_COMPILER_SOURCES})
add_library(mosaic::dbt ALIAS mosaic_dbt)
target_include_directories(mosaic_dbt PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(mosaic_dbt PUBLIC
    mosaic::translated_runtime
    mosaic::aot
    mosaic::codegen)
mosaic_enable_warnings(mosaic_dbt)

if(MOSAIC_X86_BUILD_HOST_TOOLS AND CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    add_executable(mosaic-x86-aot tools/mosaic-x86-aot.cpp)
    target_link_libraries(mosaic-x86-aot PRIVATE mosaic::dbt)
    mosaic_enable_warnings(mosaic-x86-aot)
endif()

if(MOSAIC_X86_BUILD_TESTS)
    enable_testing()

    add_executable(mosaic_x86_translation_test tests/x86_translation_test.cpp)
    target_link_libraries(mosaic_x86_translation_test PRIVATE mosaic::dbt)
    mosaic_enable_warnings(mosaic_x86_translation_test)
    add_test(NAME x86_translation_contracts COMMAND mosaic_x86_translation_test)

    add_executable(mosaic_x86_alu_test tests/x86_alu_test.cpp)
    target_link_libraries(mosaic_x86_alu_test PRIVATE mosaic::dbt)
    mosaic_enable_warnings(mosaic_x86_alu_test)
    add_test(NAME x86_integer_alu_contracts COMMAND mosaic_x86_alu_test)

    add_executable(mosaic_x86_compiler_glue_test tests/x86_compiler_glue_test.cpp)
    target_link_libraries(mosaic_x86_compiler_glue_test PRIVATE mosaic::dbt)
    mosaic_enable_warnings(mosaic_x86_compiler_glue_test)
    add_test(NAME x86_compiler_glue_contracts COMMAND mosaic_x86_compiler_glue_test)

    add_executable(mosaic_x86_width_test tests/x86_width_test.cpp)
    target_link_libraries(mosaic_x86_width_test PRIVATE mosaic::dbt)
    mosaic_enable_warnings(mosaic_x86_width_test)
    add_test(NAME x86_operand_width_contracts COMMAND mosaic_x86_width_test)

    add_executable(mosaic_translated_external_target_test
        tests/translated_external_target_test.cpp)
    target_link_libraries(mosaic_translated_external_target_test
        PRIVATE mosaic::translated_runtime)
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
