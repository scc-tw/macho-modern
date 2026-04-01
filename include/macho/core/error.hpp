#pragma once

#include <cstdint>
#include <string_view>

namespace macho {

/// All error codes returned by macho-modern APIs.
enum class error_code : uint32_t {
    success = 0,
    out_of_bounds,
    invalid_magic,
    invalid_cputype,
    truncated_header,
    truncated_load_command,
    overflow,
    invalid_alignment,
    invalid_section_index,
    invalid_segment_index,
    invalid_symbol_index,
    invalid_load_command,
    malformed_string_table,
    malformed_symbol_table,
    malformed_relocation,
    malformed_dylib,
    unsupported_format,
    division_by_zero,
    file_too_small,
    // Fat/universal binary errors
    fat_invalid_magic,
    fat_arch_not_found,
    // Editor errors
    name_too_long,
    not_found,
    layout_overflow,
    write_failed,
    empty_editor,
    invalid_state,
    duplicate_section,
    section_limit_exceeded,
    segment_limit_exceeded,
    load_command_limit_exceeded,
};

constexpr std::string_view to_string(error_code ec) noexcept {
    switch (ec) {
        case error_code::success:                    return "success";
        case error_code::out_of_bounds:              return "access out of bounds";
        case error_code::invalid_magic:              return "invalid Mach-O magic number";
        case error_code::invalid_cputype:            return "invalid CPU type";
        case error_code::truncated_header:           return "truncated header";
        case error_code::truncated_load_command:     return "truncated load command";
        case error_code::overflow:                   return "integer overflow";
        case error_code::invalid_alignment:          return "invalid alignment value";
        case error_code::invalid_section_index:      return "invalid section index";
        case error_code::invalid_segment_index:      return "invalid segment index";
        case error_code::invalid_symbol_index:       return "invalid symbol index";
        case error_code::invalid_load_command:       return "invalid load command";
        case error_code::malformed_string_table:     return "malformed string table";
        case error_code::malformed_symbol_table:     return "malformed symbol table";
        case error_code::malformed_relocation:       return "malformed relocation entry";
        case error_code::malformed_dylib:            return "malformed dylib command";
        case error_code::unsupported_format:         return "unsupported Mach-O format";
        case error_code::division_by_zero:           return "division by zero";
        case error_code::file_too_small:             return "file too small";
        case error_code::fat_invalid_magic:          return "invalid fat/universal magic";
        case error_code::fat_arch_not_found:         return "architecture not found in fat binary";
        case error_code::name_too_long:              return "name too long";
        case error_code::not_found:                  return "not found";
        case error_code::layout_overflow:            return "layout overflow";
        case error_code::write_failed:               return "write failed";
        case error_code::empty_editor:               return "empty editor";
        case error_code::invalid_state:              return "invalid state";
        case error_code::duplicate_section:          return "duplicate section name";
        case error_code::section_limit_exceeded:     return "section limit exceeded";
        case error_code::segment_limit_exceeded:     return "segment limit exceeded";
        case error_code::load_command_limit_exceeded: return "load command limit exceeded";
        default: break;
    }
    return "unknown error";
}

} // namespace macho
