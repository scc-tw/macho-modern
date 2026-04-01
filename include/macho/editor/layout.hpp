#pragma once

/// Mach-O layout engine -- computes file offsets for all regions.
///
/// Layout order:
///   1. mach_header
///   2. All load commands (segments + symtab + dysymtab + dylibs + LC_MAIN + ...)
///   3. Section data (aligned per section's align field, which is a power-of-2 exponent)
///   4. Relocations
///   5. Symbol table
///   6. String table

#include <cstddef>
#include <cstdint>
#include <vector>
#include <macho/core/safe_math.hpp>
#include <macho/core/result.hpp>
#include <macho/platform/schema.hpp>
#include <macho/platform/traits.hpp>
#include <macho/editor/section_entry.hpp>
#include <macho/editor/segment_builder.hpp>

namespace macho {

template <typename Traits>
struct layout_result {
    uint64_t header_size       = 0;   // sizeof(header_type)
    uint64_t load_commands_off = 0;   // immediately after header
    uint64_t load_commands_size = 0;  // total sizeofcmds
    uint64_t section_data_off  = 0;   // start of section data region
    uint64_t reloc_off         = 0;   // start of relocations
    uint64_t symtab_off        = 0;   // symbol table offset
    uint64_t strtab_off        = 0;   // string table offset
    uint64_t total_size        = 0;   // total file size
};

/// Compute file layout for a Mach-O file.
///
/// Parameters:
///   segments          - mutable segment builders (sections within will be updated)
///   sizeofcmds        - total size of all load commands (pre-computed)
///   reloc_size        - total size of all relocation data
///   symtab_size       - total size of symbol table data
///   strtab_size       - total size of string table data
template <typename Traits>
[[nodiscard]] result<layout_result<Traits>> compute_layout(
        std::vector<segment_builder<Traits>>& segments,
        uint32_t sizeofcmds,
        uint32_t reloc_size,
        uint32_t symtab_size,
        uint32_t strtab_size) noexcept
{
    using header_t = typename Traits::header_type;
    layout_result<Traits> lr;

    uint64_t cursor = sizeof(header_t);

    // Region 1: header
    lr.header_size = cursor;

    // Region 2: load commands (immediately after header)
    lr.load_commands_off = cursor;
    lr.load_commands_size = sizeofcmds;

    auto lc_end = checked_add(cursor, static_cast<uint64_t>(sizeofcmds));
    if (!lc_end) return error_code::layout_overflow;
    cursor = *lc_end;

    // Region 3: section data (each aligned per section's align exponent)
    lr.section_data_off = cursor;
    uint32_t global_section_index = 0;

    for (auto& seg : segments) {
        uint64_t seg_data_start = cursor;

        for (auto& sec : seg.sections()) {
            sec.set_index(global_section_index);
            ++global_section_index;

            auto dsz = sec.data_size();
            if (dsz == 0) {
                sec.set_offset(0);
                continue;
            }

            // align is a power-of-2 exponent (e.g. 2 means 4-byte alignment)
            uint32_t align_exp = sec.align();
            if (align_exp > 0 && align_exp < 32) {
                auto alignment = static_cast<uint64_t>(1u) << align_exp;
                cursor = align_to(cursor, alignment);
            }

            sec.set_offset(static_cast<uint32_t>(cursor));
            cursor += dsz;
        }

        // Update segment file offset/size to span its sections
        seg.set_fileoff(seg_data_start);
        seg.set_filesize(cursor - seg_data_start);
    }

    // Region 4: relocations (4-byte aligned)
    if (reloc_size > 0) {
        cursor = align_to(cursor, static_cast<uint64_t>(4));
    }
    lr.reloc_off = cursor;
    cursor += reloc_size;

    // Region 5: symbol table (4-byte aligned)
    if (symtab_size > 0) {
        cursor = align_to(cursor, static_cast<uint64_t>(4));
    }
    lr.symtab_off = cursor;
    cursor += symtab_size;

    // Region 6: string table (immediately after symtab, no special alignment)
    lr.strtab_off = cursor;
    cursor += strtab_size;

    lr.total_size = cursor;
    return lr;
}

} // namespace macho
