#pragma once

/// Zero-copy symbol table views.
///
///   symbol_ref<Traits>   -- proxy to a single nlist/nlist_64 entry
///   symbol_range<Traits> -- iterable range over symbol table entries

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <macho/core/byte_view.hpp>
#include <macho/core/endian.hpp>
#include <macho/platform/schema.hpp>
#include <macho/platform/traits.hpp>
#include <macho/views/string_table.hpp>

namespace macho {

// ================================================================
//  symbol_ref<Traits> -- proxy to one nlist / nlist_64 entry
// ================================================================

template <typename Traits>
class symbol_ref {
    byte_view                file_;
    std::size_t              offset_;   // offset of this nlist entry in file
    const string_table_view* strtab_;
    const endian_convertor*  conv_;

    using nlist_t = typename Traits::nlist_type;

    [[nodiscard]] result<nlist_t> nl() const noexcept {
        return file_.read<nlist_t>(offset_);
    }

    template <typename T>
    [[nodiscard]] T cvt(T val) const noexcept {
        return conv_ ? (*conv_)(val) : val;
    }

public:
    symbol_ref(byte_view file, std::size_t offset,
               const string_table_view* strtab,
               const endian_convertor* conv) noexcept
        : file_(file), offset_(offset), strtab_(strtab), conv_(conv) {}

    [[nodiscard]] std::string_view name() const noexcept {
        auto s = nl();
        if (!s || !strtab_) return {};
        return strtab_->get(cvt(s->n_strx));
    }

    [[nodiscard]] uint8_t  n_type() const noexcept { auto s = nl(); return s ? s->n_type : 0; }
    [[nodiscard]] uint8_t  n_sect() const noexcept { auto s = nl(); return s ? s->n_sect : 0; }
    [[nodiscard]] uint16_t n_desc() const noexcept {
        auto s = nl();
        return s ? static_cast<uint16_t>(cvt(s->n_desc)) : uint16_t{0};
    }
    [[nodiscard]] uint64_t value()  const noexcept { auto s = nl(); return s ? cvt(s->n_value) : 0; }

    // ---- Convenience tests ----

    /// N_TYPE field (bits 1-3 of n_type).
    [[nodiscard]] uint8_t type_bits()    const noexcept { return static_cast<uint8_t>(n_type() & N_TYPE); }
    [[nodiscard]] bool is_external()     const noexcept { return (n_type() & N_EXT) != 0; }
    [[nodiscard]] bool is_undefined()    const noexcept { return type_bits() == N_UNDF; }
    [[nodiscard]] bool is_defined()      const noexcept { return type_bits() == N_SECT; }
    [[nodiscard]] bool is_debug()        const noexcept { return (n_type() & N_STAB) != 0; }
};

// ================================================================
//  symbol_range<Traits> -- iterate over symbol table entries
// ================================================================

template <typename Traits>
class symbol_range {
    byte_view                file_;
    std::size_t              first_;   // file offset of first nlist
    std::size_t              count_;   // nsyms
    const string_table_view* strtab_;
    const endian_convertor*  conv_;

public:
    class iterator {
        byte_view                data_;
        std::size_t              offset_;
        std::size_t              index_;
        const string_table_view* strtab_;
        const endian_convertor*  conv_;

    public:
        using difference_type   = std::ptrdiff_t;
        using value_type        = symbol_ref<Traits>;
        using pointer           = void;
        using reference         = value_type;
        using iterator_category = std::input_iterator_tag;

        iterator(byte_view d, std::size_t off, std::size_t idx,
                 const string_table_view* s, const endian_convertor* c) noexcept
            : data_(d), offset_(off), index_(idx), strtab_(s), conv_(c) {}

        value_type operator*() const { return {data_, offset_, strtab_, conv_}; }
        iterator& operator++() {
            offset_ += sizeof(typename Traits::nlist_type);
            ++index_;
            return *this;
        }
        iterator operator++(int) { auto t = *this; ++(*this); return t; }
        bool operator==(const iterator& o) const noexcept { return index_ == o.index_; }
        bool operator!=(const iterator& o) const noexcept { return index_ != o.index_; }
    };

    symbol_range(byte_view data, std::size_t first, std::size_t count,
                 const string_table_view* strtab,
                 const endian_convertor* conv) noexcept
        : file_(data), first_(first), count_(count),
          strtab_(strtab), conv_(conv) {}

    [[nodiscard]] iterator    begin() const { return {file_, first_, 0, strtab_, conv_}; }
    [[nodiscard]] iterator    end()   const { return {file_, 0, count_, strtab_, conv_}; }
    [[nodiscard]] std::size_t size()  const noexcept { return count_; }
    [[nodiscard]] bool        empty() const noexcept { return count_ == 0; }

    [[nodiscard]] symbol_ref<Traits> operator[](std::size_t i) const noexcept {
        return {file_,
                first_ + i * sizeof(typename Traits::nlist_type),
                strtab_, conv_};
    }
};

} // namespace macho
