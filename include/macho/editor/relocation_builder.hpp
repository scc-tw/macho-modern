#pragma once

/// Mutable relocation table builder for writing Mach-O files.
/// Accumulates relocation_info entries and produces the binary blob.
/// Uses reloc_pack() from schema.hpp for the packed bitfield.

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
#include <macho/core/endian.hpp>
#include <macho/platform/schema.hpp>

namespace macho {

class relocation_builder {
public:
    struct entry {
        int32_t  r_address   = 0;
        uint32_t symbolnum   = 0;    // 24 bits
        bool     pcrel       = false;
        uint32_t length      = 0;    // 0=byte, 1=word, 2=long, 3=quad
        bool     is_extern   = false;
        uint32_t type        = 0;    // 4 bits
    };

    void add(int32_t address, uint32_t symbolnum, bool pcrel,
             uint32_t length, bool is_extern, uint32_t type) {
        entries_.push_back({address, symbolnum, pcrel, length, is_extern, type});
    }

    void add(entry e) {
        entries_.push_back(e);
    }

    [[nodiscard]] std::size_t count() const noexcept { return entries_.size(); }
    [[nodiscard]] const std::vector<entry>& entries() const noexcept {
        return entries_;
    }

    /// Build the binary relocation data.
    [[nodiscard]] std::vector<char> build(const endian_convertor& conv) const {
        std::vector<char> out(entries_.size() * sizeof(relocation_info), '\0');

        for (std::size_t i = 0; i < entries_.size(); ++i) {
            const auto& e = entries_[i];
            relocation_info ri{};
            ri.r_address = conv(e.r_address);
            ri.r_symbolnum_and_flags = conv(
                reloc_pack(e.symbolnum, e.pcrel, e.length,
                           e.is_extern, e.type));

            std::memcpy(out.data() + i * sizeof(relocation_info),
                        &ri, sizeof(relocation_info));
        }

        return out;
    }

    void clear() { entries_.clear(); }

private:
    std::vector<entry> entries_;
};

} // namespace macho
