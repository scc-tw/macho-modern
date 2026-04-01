#pragma once

#include <cstdint>
#include <macho/platform/schema.hpp>

namespace macho {

/// Traits for 32-bit Mach-O files.
struct macho32_traits {
    using header_type          = mach_header;
    using segment_command_type = segment_command;
    using section_type         = section;
    using nlist_type           = nlist;
    using address_type         = uint32_t;

    static constexpr uint32_t    magic         = MH_MAGIC;
    static constexpr uint32_t    magic_swapped = MH_CIGAM;
    static constexpr uint32_t    lc_segment    = LC_SEGMENT;
    static constexpr std::size_t addr_size     = 4;
};

/// Traits for 64-bit Mach-O files.
struct macho64_traits {
    using header_type          = mach_header_64;
    using segment_command_type = segment_command_64;
    using section_type         = section_64;
    using nlist_type           = nlist_64;
    using address_type         = uint64_t;

    static constexpr uint32_t    magic         = MH_MAGIC_64;
    static constexpr uint32_t    magic_swapped = MH_CIGAM_64;
    static constexpr uint32_t    lc_segment    = LC_SEGMENT_64;
    static constexpr std::size_t addr_size     = 8;
};

/// Detected architecture after inspecting the magic number.
enum class detected_arch {
    unknown,
    macho32_native,     // MH_MAGIC
    macho32_swapped,    // MH_CIGAM
    macho64_native,     // MH_MAGIC_64
    macho64_swapped,    // MH_CIGAM_64
    fat_native,         // FAT_MAGIC
    fat_swapped,        // FAT_CIGAM
    fat64_native,       // FAT_MAGIC_64
    fat64_swapped,      // FAT_CIGAM_64
};

} // namespace macho
