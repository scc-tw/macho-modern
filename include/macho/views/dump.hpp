#pragma once

/// Mach-O dump/formatting utilities.
/// Converts Mach-O constants to human-readable strings.

#include <cstdint>
#include <string_view>
#include <macho/platform/schema.hpp>

namespace macho {

// ── File type ───────────────────────────────────────────────────

[[nodiscard]] inline std::string_view str_filetype(uint32_t filetype) noexcept {
    switch (filetype) {
        case MH_OBJECT:      return "MH_OBJECT";
        case MH_EXECUTE:     return "MH_EXECUTE";
        case MH_FVMLIB:      return "MH_FVMLIB";
        case MH_CORE:        return "MH_CORE";
        case MH_PRELOAD:     return "MH_PRELOAD";
        case MH_DYLIB:       return "MH_DYLIB";
        case MH_DYLINKER:    return "MH_DYLINKER";
        case MH_BUNDLE:      return "MH_BUNDLE";
        case MH_DYLIB_STUB:  return "MH_DYLIB_STUB";
        case MH_DSYM:        return "MH_DSYM";
        case MH_KEXT_BUNDLE: return "MH_KEXT_BUNDLE";
        case MH_FILESET:     return "MH_FILESET";
        default:             return "UNKNOWN";
    }
}

// ── CPU type ────────────────────────────────────────────────────

[[nodiscard]] inline std::string_view str_cputype(int32_t cputype) noexcept {
    switch (cputype) {
        case CPU_TYPE_X86:       return "X86";
        case CPU_TYPE_X86_64:    return "X86_64";
        case CPU_TYPE_ARM:       return "ARM";
        case CPU_TYPE_ARM64:     return "ARM64";
        case CPU_TYPE_ARM64_32:  return "ARM64_32";
        case CPU_TYPE_POWERPC:   return "POWERPC";
        case CPU_TYPE_POWERPC64: return "POWERPC64";
        case CPU_TYPE_ANY:       return "ANY";
        default:                 return "UNKNOWN";
    }
}

// ── Load command type ───────────────────────────────────────────

[[nodiscard]] inline std::string_view str_load_command(uint32_t cmd) noexcept {
    switch (cmd) {
        case LC_SEGMENT:            return "LC_SEGMENT";
        case LC_SYMTAB:             return "LC_SYMTAB";
        case LC_SYMSEG:             return "LC_SYMSEG";
        case LC_THREAD:             return "LC_THREAD";
        case LC_UNIXTHREAD:         return "LC_UNIXTHREAD";
        case LC_LOADFVMLIB:         return "LC_LOADFVMLIB";
        case LC_IDFVMLIB:           return "LC_IDFVMLIB";
        case LC_IDENT:              return "LC_IDENT";
        case LC_FVMFILE:            return "LC_FVMFILE";
        case LC_PREPAGE:            return "LC_PREPAGE";
        case LC_DYSYMTAB:           return "LC_DYSYMTAB";
        case LC_LOAD_DYLIB:         return "LC_LOAD_DYLIB";
        case LC_ID_DYLIB:           return "LC_ID_DYLIB";
        case LC_LOAD_DYLINKER:      return "LC_LOAD_DYLINKER";
        case LC_ID_DYLINKER:        return "LC_ID_DYLINKER";
        case LC_PREBOUND_DYLIB:     return "LC_PREBOUND_DYLIB";
        case LC_ROUTINES:           return "LC_ROUTINES";
        case LC_SUB_FRAMEWORK:      return "LC_SUB_FRAMEWORK";
        case LC_SUB_UMBRELLA:       return "LC_SUB_UMBRELLA";
        case LC_SUB_CLIENT:         return "LC_SUB_CLIENT";
        case LC_SUB_LIBRARY:        return "LC_SUB_LIBRARY";
        case LC_TWOLEVEL_HINTS:     return "LC_TWOLEVEL_HINTS";
        case LC_PREBIND_CKSUM:      return "LC_PREBIND_CKSUM";
        case LC_LOAD_WEAK_DYLIB:    return "LC_LOAD_WEAK_DYLIB";
        case LC_SEGMENT_64:         return "LC_SEGMENT_64";
        case LC_ROUTINES_64:        return "LC_ROUTINES_64";
        case LC_UUID:               return "LC_UUID";
        case LC_RPATH:              return "LC_RPATH";
        case LC_CODE_SIGNATURE:     return "LC_CODE_SIGNATURE";
        case LC_SEGMENT_SPLIT_INFO: return "LC_SEGMENT_SPLIT_INFO";
        case LC_REEXPORT_DYLIB:     return "LC_REEXPORT_DYLIB";
        case LC_LAZY_LOAD_DYLIB:    return "LC_LAZY_LOAD_DYLIB";
        case LC_ENCRYPTION_INFO:    return "LC_ENCRYPTION_INFO";
        case LC_DYLD_INFO:          return "LC_DYLD_INFO";
        case LC_DYLD_INFO_ONLY:     return "LC_DYLD_INFO_ONLY";
        case LC_LOAD_UPWARD_DYLIB:  return "LC_LOAD_UPWARD_DYLIB";
        case LC_VERSION_MIN_MACOSX: return "LC_VERSION_MIN_MACOSX";
        case LC_VERSION_MIN_IPHONEOS: return "LC_VERSION_MIN_IPHONEOS";
        case LC_FUNCTION_STARTS:    return "LC_FUNCTION_STARTS";
        case LC_DYLD_ENVIRONMENT:   return "LC_DYLD_ENVIRONMENT";
        case LC_MAIN:               return "LC_MAIN";
        case LC_DATA_IN_CODE:       return "LC_DATA_IN_CODE";
        case LC_SOURCE_VERSION:     return "LC_SOURCE_VERSION";
        case LC_DYLIB_CODE_SIGN_DRS: return "LC_DYLIB_CODE_SIGN_DRS";
        case LC_ENCRYPTION_INFO_64: return "LC_ENCRYPTION_INFO_64";
        case LC_LINKER_OPTION:      return "LC_LINKER_OPTION";
        case LC_LINKER_OPTIMIZATION_HINT: return "LC_LINKER_OPTIMIZATION_HINT";
        case LC_VERSION_MIN_TVOS:   return "LC_VERSION_MIN_TVOS";
        case LC_VERSION_MIN_WATCHOS: return "LC_VERSION_MIN_WATCHOS";
        case LC_NOTE:               return "LC_NOTE";
        case LC_BUILD_VERSION:      return "LC_BUILD_VERSION";
        case LC_DYLD_EXPORTS_TRIE:  return "LC_DYLD_EXPORTS_TRIE";
        case LC_DYLD_CHAINED_FIXUPS: return "LC_DYLD_CHAINED_FIXUPS";
        case LC_FILESET_ENTRY:      return "LC_FILESET_ENTRY";
        default:                    return "UNKNOWN";
    }
}

// ── Section type (low 8 bits of section flags) ──────────────────

[[nodiscard]] inline std::string_view str_section_type(uint32_t type) noexcept {
    switch (type & SECTION_TYPE) {
        case S_REGULAR:                          return "S_REGULAR";
        case S_ZEROFILL:                         return "S_ZEROFILL";
        case S_CSTRING_LITERALS:                 return "S_CSTRING_LITERALS";
        case S_4BYTE_LITERALS:                   return "S_4BYTE_LITERALS";
        case S_8BYTE_LITERALS:                   return "S_8BYTE_LITERALS";
        case S_LITERAL_POINTERS:                 return "S_LITERAL_POINTERS";
        case S_NON_LAZY_SYMBOL_POINTERS:         return "S_NON_LAZY_SYMBOL_POINTERS";
        case S_LAZY_SYMBOL_POINTERS:             return "S_LAZY_SYMBOL_POINTERS";
        case S_SYMBOL_STUBS:                     return "S_SYMBOL_STUBS";
        case S_MOD_INIT_FUNC_POINTERS:           return "S_MOD_INIT_FUNC_POINTERS";
        case S_MOD_TERM_FUNC_POINTERS:           return "S_MOD_TERM_FUNC_POINTERS";
        case S_COALESCED:                        return "S_COALESCED";
        case S_GB_ZEROFILL:                      return "S_GB_ZEROFILL";
        case S_INTERPOSING:                      return "S_INTERPOSING";
        case S_16BYTE_LITERALS:                  return "S_16BYTE_LITERALS";
        case S_DTRACE_DOF:                       return "S_DTRACE_DOF";
        case S_LAZY_DYLIB_SYMBOL_POINTERS:       return "S_LAZY_DYLIB_SYMBOL_POINTERS";
        case S_THREAD_LOCAL_REGULAR:             return "S_THREAD_LOCAL_REGULAR";
        case S_THREAD_LOCAL_ZEROFILL:            return "S_THREAD_LOCAL_ZEROFILL";
        case S_THREAD_LOCAL_VARIABLES:           return "S_THREAD_LOCAL_VARIABLES";
        case S_THREAD_LOCAL_VARIABLE_POINTERS:   return "S_THREAD_LOCAL_VARIABLE_POINTERS";
        case S_THREAD_LOCAL_INIT_FUNCTION_POINTERS: return "S_THREAD_LOCAL_INIT_FUNCTION_POINTERS";
        default:                                 return "UNKNOWN";
    }
}

// ── Platform (from build_version_command) ───────────────────────

[[nodiscard]] inline std::string_view str_platform(uint32_t platform) noexcept {
    switch (platform) {
        case PLATFORM_MACOS:              return "macOS";
        case PLATFORM_IOS:                return "iOS";
        case PLATFORM_TVOS:               return "tvOS";
        case PLATFORM_WATCHOS:            return "watchOS";
        case PLATFORM_BRIDGEOS:           return "bridgeOS";
        case PLATFORM_MACCATALYST:        return "Mac Catalyst";
        case PLATFORM_IOSSIMULATOR:       return "iOS Simulator";
        case PLATFORM_TVOSSIMULATOR:      return "tvOS Simulator";
        case PLATFORM_WATCHOSSIMULATOR:   return "watchOS Simulator";
        case PLATFORM_DRIVERKIT:          return "DriverKit";
        default:                          return "UNKNOWN";
    }
}

} // namespace macho
