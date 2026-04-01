#pragma once

/// Zero-copy relocation views for Mach-O.
///
///   relocation_ref   -- proxy to a single relocation_info entry
///   relocation_range -- iterable range over relocation entries

#include <cstddef>
#include <cstdint>
#include <macho/core/byte_view.hpp>
#include <macho/core/endian.hpp>
#include <macho/platform/schema.hpp>

namespace macho {

// ================================================================
//  relocation_ref -- proxy to one relocation_info
// ================================================================

class relocation_ref {
    byte_view               file_;
    std::size_t             offset_;
    const endian_convertor* conv_;

    [[nodiscard]] result<relocation_info> entry() const noexcept {
        return file_.read<relocation_info>(offset_);
    }

    template <typename T>
    [[nodiscard]] T cvt(T val) const noexcept {
        return conv_ ? (*conv_)(val) : val;
    }

public:
    relocation_ref(byte_view file, std::size_t offset,
                   const endian_convertor* conv) noexcept
        : file_(file), offset_(offset), conv_(conv) {}

    [[nodiscard]] int32_t  r_address()   const noexcept { auto e = entry(); return e ? cvt(e->r_address) : 0; }

    [[nodiscard]] uint32_t r_symbolnum() const noexcept {
        auto e = entry();
        return e ? reloc_symbolnum(cvt(e->r_symbolnum_and_flags)) : 0;
    }

    [[nodiscard]] bool r_pcrel() const noexcept {
        auto e = entry();
        return e ? reloc_pcrel(cvt(e->r_symbolnum_and_flags)) : false;
    }

    [[nodiscard]] uint32_t r_length() const noexcept {
        auto e = entry();
        return e ? reloc_length(cvt(e->r_symbolnum_and_flags)) : 0;
    }

    [[nodiscard]] bool r_extern() const noexcept {
        auto e = entry();
        return e ? reloc_extern(cvt(e->r_symbolnum_and_flags)) : false;
    }

    [[nodiscard]] uint32_t r_type() const noexcept {
        auto e = entry();
        return e ? reloc_type(cvt(e->r_symbolnum_and_flags)) : 0;
    }
};

// ================================================================
//  relocation_range -- iterate over relocation entries
// ================================================================

class relocation_range {
    byte_view               file_;
    std::size_t             first_;   // file offset of first relocation_info
    std::size_t             count_;   // nreloc
    const endian_convertor* conv_;

public:
    class iterator {
        byte_view               data_;
        std::size_t             offset_;
        std::size_t             index_;
        const endian_convertor* conv_;

    public:
        using difference_type   = std::ptrdiff_t;
        using value_type        = relocation_ref;
        using pointer           = void;
        using reference         = value_type;
        using iterator_category = std::input_iterator_tag;

        iterator(byte_view d, std::size_t off, std::size_t idx,
                 const endian_convertor* c) noexcept
            : data_(d), offset_(off), index_(idx), conv_(c) {}

        value_type operator*() const { return {data_, offset_, conv_}; }
        iterator& operator++() {
            offset_ += sizeof(relocation_info);
            ++index_;
            return *this;
        }
        iterator operator++(int) { auto t = *this; ++(*this); return t; }
        bool operator==(const iterator& o) const noexcept { return index_ == o.index_; }
        bool operator!=(const iterator& o) const noexcept { return index_ != o.index_; }
    };

    relocation_range(byte_view data, std::size_t first, std::size_t count,
                     const endian_convertor* conv) noexcept
        : file_(data), first_(first), count_(count), conv_(conv) {}

    [[nodiscard]] iterator    begin() const { return {file_, first_, 0, conv_}; }
    [[nodiscard]] iterator    end()   const { return {file_, 0, count_, conv_}; }
    [[nodiscard]] std::size_t size()  const noexcept { return count_; }
    [[nodiscard]] bool        empty() const noexcept { return count_ == 0; }

    [[nodiscard]] relocation_ref operator[](std::size_t i) const noexcept {
        return {file_,
                first_ + i * sizeof(relocation_info),
                conv_};
    }
};

} // namespace macho
