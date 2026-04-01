#pragma once

/// Mutable symbol table builder for writing Mach-O files.
/// Accumulates nlist / nlist_64 entries and produces the binary symbol table
/// section data. Names are added to the provided string_table_builder.

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <macho/core/endian.hpp>
#include <macho/platform/schema.hpp>
#include <macho/platform/traits.hpp>
#include <macho/editor/string_table_builder.hpp>

namespace macho {

struct symbol_entry_data {
    std::string name;
    uint64_t    value  = 0;
    uint8_t     type   = 0;      // n_type
    uint8_t     sect   = 0;      // n_sect (1-based section ordinal, 0 = NO_SECT)
    uint16_t    desc   = 0;      // n_desc
};

template <typename Traits>
class symbol_builder {
    std::vector<symbol_entry_data> entries_;

public:
    /// Add a symbol and return its index.
    [[nodiscard]] std::size_t add(symbol_entry_data sym) {
        auto idx = entries_.size();
        entries_.push_back(std::move(sym));
        return idx;
    }

    /// Add a symbol by fields and return its index.
    [[nodiscard]] std::size_t add(std::string name, uint64_t value,
                                   uint8_t type, uint8_t sect,
                                   uint16_t desc) {
        symbol_entry_data sym;
        sym.name  = std::move(name);
        sym.value = value;
        sym.type  = type;
        sym.sect  = sect;
        sym.desc  = desc;
        return add(std::move(sym));
    }

    [[nodiscard]] std::size_t count() const noexcept { return entries_.size(); }
    [[nodiscard]] const std::vector<symbol_entry_data>& entries() const noexcept {
        return entries_;
    }

    /// Build the binary symbol table data and populate the string table.
    [[nodiscard]] std::vector<char> build(string_table_builder& strtab,
                                           const endian_convertor& conv) const {
        using nlist_t = typename Traits::nlist_type;
        std::vector<char> result(entries_.size() * sizeof(nlist_t), '\0');

        for (std::size_t i = 0; i < entries_.size(); ++i) {
            const auto& e = entries_[i];
            nlist_t sym{};

            uint32_t name_idx = e.name.empty() ? 0u : strtab.add(e.name);
            sym.n_strx = conv(name_idx);
            sym.n_type = e.type;
            sym.n_sect = e.sect;

            if constexpr (std::is_same_v<Traits, macho32_traits>) {
                sym.n_desc  = conv(static_cast<int16_t>(e.desc));
                sym.n_value = conv(static_cast<uint32_t>(e.value));
            } else {
                sym.n_desc  = conv(e.desc);
                sym.n_value = conv(e.value);
            }

            std::memcpy(result.data() + i * sizeof(nlist_t), &sym, sizeof(nlist_t));
        }

        return result;
    }

    void clear() { entries_.clear(); }
};

} // namespace macho
