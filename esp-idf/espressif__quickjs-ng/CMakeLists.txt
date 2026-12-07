# SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
# SPDX-License-Identifier: Apache-2.0
#
# Applications include only quickjs.h / quickjs-libc.h from INCLUDE_DIRS; port/include is
# for compiling this component only (poll.h, esp_libc_compat, etc.).

option(JXSCRIPT_ENABLE_JIT "Enable the experimental S31 baseline JIT" OFF)
idf_component_register(
    SRCS
        "../../dtoa.c"
        "../../libregexp.c"
        "../../libunicode.c"
        "../../quickjs.c"
        "../../quickjs-libc.c"
        "port/stub.c"
    INCLUDE_DIRS
        "../.."
    PRIV_INCLUDE_DIRS
        "port/include"
    PRIV_REQUIRES
        vfs
)

if(JXSCRIPT_ENABLE_JIT)
    target_sources(${COMPONENT_LIB} PRIVATE "../../jit/backend-s31.c")
    target_compile_definitions(${COMPONENT_LIB} PUBLIC JXSCRIPT_ENABLE_JIT)
endif()

option(JAXCORE_JS_INTL_LOCALE "Include Intl.Locale in Intl-enabled builds" OFF)
option(JAXCORE_JS_INTL_PLURAL_RULES "Include cardinal and ordinal Intl.PluralRules in Intl-enabled builds" OFF)
option(JAXCORE_JS_INTL_RELATIVE_TIME_FORMAT "Include Intl.RelativeTimeFormat in Intl-enabled builds" OFF)
option(JAXCORE_JS_INTL_SEGMENTER "Include Intl.Segmenter in Intl-enabled builds" OFF)
option(JAXCORE_JS_INTL_LUNISOLAR "Include Chinese and Dangi DateTimeFormat calendars in Intl-enabled builds" OFF)
option(JAXCORE_JS_INTL_ISLAMIC_CIVIL "Include Islamic civil DateTimeFormat calendar in Intl-enabled builds" OFF)
option(JAXCORE_JS_INTL_LIST_FORMAT "Include Intl.ListFormat in Intl-enabled builds without Temporal" OFF)
option(JAXCORE_JS_INTL_DURATION_FORMAT "Include Intl.DurationFormat in Intl-enabled builds without Temporal" OFF)
option(JAXCORE_JS_INTL_CANONICAL_LOCALES "Include Intl.getCanonicalLocales in Intl-enabled builds" OFF)
option(JAXCORE_JS_SOURCE_PHASE_IMPORTS "Build source-phase import support" OFF)
option(JAXCORE_JS_DEFERRED_IMPORTS "Build deferred import evaluation support" OFF)
option(JAXCORE_JS_TEMPORAL "Include experimental Temporal.Instant support" OFF)
option(JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS "Include Islamic, Coptic, Ethiopic, Chinese, and Dangi calendar variants" ON)
option(JAXCORE_JS_TEMPORAL_HEBREW "Include the Hebrew calendar when Temporal is enabled" ON)
option(JAXCORE_JS_EXPLICIT_RESOURCE_MANAGEMENT "Include explicit resource management" ON)
option(JAXCORE_JS_SHADOW_REALM "Include ShadowRealm construction and evaluation" OFF)
option(JAXCORE_JS_LEGACY_FUNCTION_REFLECTION "Expose caller and arguments on ordinary non-strict functions" OFF)
option(JAXCORE_JS_PROMISE_KEYED "Include Promise.allKeyed and Promise.allSettledKeyed" OFF)
option(JAXCORE_JS_UINT8ARRAY_BASE64 "Include Uint8Array Base64 and hex conversion methods" ON)
option(JAXCORE_JS_ATOMICS "Include the ECMAScript Atomics object on supported targets" ON)
option(JAXCORE_JS_ATOMICS_WAIT_ASYNC "Include waitAsync when Atomics is enabled" ON)
if(JAXCORE_JS_INTL_LOCALE)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE JAXCORE_JS_INTL_LOCALE)
endif()
if(JAXCORE_JS_INTL_PLURAL_RULES)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE JAXCORE_JS_INTL_PLURAL_RULES)
endif()
if(JAXCORE_JS_INTL_DURATION_FORMAT)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE JAXCORE_JS_INTL_DURATION_FORMAT)
endif()
if(JAXCORE_JS_INTL_LIST_FORMAT)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE JAXCORE_JS_INTL_LIST_FORMAT)
endif()
if(JAXCORE_JS_INTL_ISLAMIC_CIVIL)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE JAXCORE_JS_INTL_ISLAMIC_CIVIL)
endif()
if(JAXCORE_JS_INTL_LUNISOLAR)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE JAXCORE_JS_INTL_LUNISOLAR)
endif()
if(JAXCORE_JS_INTL_SEGMENTER)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE JAXCORE_JS_INTL_SEGMENTER)
    target_sources(${COMPONENT_LIB} PRIVATE
        ../../intl/libgrapheme/src/character.c
        ../../intl/libgrapheme/src/word.c
        ../../intl/libgrapheme/src/sentence.c
        ../../intl/libgrapheme/src/util.c
        ../../intl/libgrapheme/src/utf8.c
    )
endif()
if(JAXCORE_JS_INTL_RELATIVE_TIME_FORMAT)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE JAXCORE_JS_INTL_RELATIVE_TIME_FORMAT)
endif()
if(JAXCORE_JS_INTL_CANONICAL_LOCALES)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE JAXCORE_JS_INTL_CANONICAL_LOCALES)
endif()
if(JAXCORE_JS_SOURCE_PHASE_IMPORTS)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE JAXCORE_JS_SOURCE_PHASE_IMPORTS)
endif()
if(JAXCORE_JS_DEFERRED_IMPORTS)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE JAXCORE_JS_DEFERRED_IMPORTS)
endif()
if(JAXCORE_JS_TEMPORAL)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE JAXCORE_JS_TEMPORAL)
    if(JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS)
        target_compile_definitions(${COMPONENT_LIB} PRIVATE JAXCORE_JS_TEMPORAL_ARITHMETIC_CALENDARS)
    endif()
    if(JAXCORE_JS_TEMPORAL_HEBREW)
        target_compile_definitions(${COMPONENT_LIB} PRIVATE JAXCORE_JS_TEMPORAL_HEBREW)
    endif()
endif()
if(JAXCORE_JS_EXPLICIT_RESOURCE_MANAGEMENT)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE JAXCORE_JS_EXPLICIT_RESOURCE_MANAGEMENT)
endif()
if(JAXCORE_JS_SHADOW_REALM)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE JAXCORE_JS_SHADOW_REALM)
endif()
if(JAXCORE_JS_LEGACY_FUNCTION_REFLECTION)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE JAXCORE_JS_LEGACY_FUNCTION_REFLECTION)
endif()
if(JAXCORE_JS_PROMISE_KEYED)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE JAXCORE_JS_PROMISE_KEYED)
endif()
if(JAXCORE_JS_UINT8ARRAY_BASE64)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE JAXCORE_JS_UINT8ARRAY_BASE64)
endif()
if(NOT JAXCORE_JS_ATOMICS)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE JAXCORE_DISABLE_ATOMICS)
elseif(JAXCORE_JS_ATOMICS_WAIT_ASYNC)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE JAXCORE_ENABLE_WAIT_ASYNC)
endif()

target_compile_definitions(${COMPONENT_LIB} PRIVATE
    QUICKJS_NG_BUILD
    _GNU_SOURCE
)

# Third-party source files: suppress warnings that are noisy but harmless in upstream code.
set(_qjs_vendor_warnings
    -Wno-pointer-sign
    -Wno-incompatible-pointer-types
    -Wno-cast-function-type
    -Wno-unused-parameter
    -Wno-unused-variable
    -Wno-unused-but-set-variable
    -Wno-sign-compare
    -Wno-missing-field-initializers
    -Wno-type-limits
    -Wno-implicit-fallthrough
    -Wno-format
    -Wno-strict-aliasing
    -Wno-empty-body
)

# Apply vendor warnings only to upstream QuickJS files (not port/stub.c)
set_source_files_properties(
    "${CMAKE_CURRENT_SOURCE_DIR}/../../dtoa.c"
    PROPERTIES COMPILE_OPTIONS "${_qjs_vendor_warnings};-Wno-uninitialized;-Wno-maybe-uninitialized"
)
set_source_files_properties(
    "${CMAKE_CURRENT_SOURCE_DIR}/../../libregexp.c"
    PROPERTIES COMPILE_OPTIONS "${_qjs_vendor_warnings}"
)
set_source_files_properties(
    "${CMAKE_CURRENT_SOURCE_DIR}/../../libunicode.c"
    PROPERTIES COMPILE_OPTIONS "${_qjs_vendor_warnings}"
)
set_source_files_properties(
    "${CMAKE_CURRENT_SOURCE_DIR}/../../quickjs.c"
    PROPERTIES COMPILE_OPTIONS "${_qjs_vendor_warnings};-Wno-maybe-uninitialized"
)

# quickjs-libc.c: ESP_PLATFORM feature gates for unsupported host APIs; esp_libc_compat.h for lstat and newlib.
set(_qjs_libc "${CMAKE_CURRENT_SOURCE_DIR}/../../quickjs-libc.c")
set(_qjs_libc_compat "${CMAKE_CURRENT_SOURCE_DIR}/port/include/esp_libc_compat.h")
set_source_files_properties(${_qjs_libc}
    PROPERTIES
        COMPILE_OPTIONS "-include;${_qjs_libc_compat};${_qjs_vendor_warnings}"
)

# newlib: poll and related declarations (quickjs-libc.c includes <poll.h> via port/include/poll.h).
idf_build_get_property(_qjs_idf_path IDF_PATH)
target_include_directories(${COMPONENT_LIB} SYSTEM PRIVATE
    "${_qjs_idf_path}/components/newlib/platform_include"
)

set(JAXCORE_INTL_PROFILE "en-fr" CACHE STRING "Built-in format locale data: off, en or en-fr")
set(_intl_profiles off en en-fr)
list(FIND _intl_profiles "${JAXCORE_INTL_PROFILE}" _intl_level)
if(_intl_level LESS 0)
    message(FATAL_ERROR "Unknown JAXCORE_INTL_PROFILE: ${JAXCORE_INTL_PROFILE}")
endif()
option(JAXCORE_JS_LEGACY_REGEXP "Enable legacy RegExp match accessors and compile receiver checks" OFF)
if(JAXCORE_JS_LEGACY_REGEXP)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE JAXCORE_JS_LEGACY_REGEXP)
endif()

target_compile_definitions(${COMPONENT_LIB} PRIVATE JX_INTL_LEVEL=${_intl_level})
option(JAXCORE_INTL_FR "Expose the base French locale in the en-fr profile" ON)
option(JAXCORE_INTL_FR_CA "Expose the Canadian French locale in the en-fr profile" ON)
if(_intl_level EQUAL 2)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE
        JX_INTL_FR=$<BOOL:${JAXCORE_INTL_FR}>
        JX_INTL_FR_CA=$<BOOL:${JAXCORE_INTL_FR_CA}>)
endif()
if(_intl_level GREATER 0)
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/../../intl/LICENSE-UNICODE.txt"
                   "${CMAKE_BINARY_DIR}/licenses/Unicode-CLDR.txt" COPYONLY)
endif()
