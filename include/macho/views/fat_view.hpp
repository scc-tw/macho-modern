#pragma once

/// Zero-copy fat (universal) binary views.
///
///   fat_arch_ref       -- proxy to a single fat_arch entry
///   fat_arch_range     -- iterable range over fat_arch entries
///   fat_find_arch()    -- locate a specific architecture slice

#include <cstddef>
#include <cstdint>
#include <macho/core/byte_view.hpp>
#include <macho/core/endian.hpp>
#include <macho/core/result.hpp>
#include <macho/platform/schema.hpp>

namespace macho {

// ================================================================
//  fat_arch_ref -- proxy to one fat_arch entry
// ================================================================

class fat_arch_ref {
    byte_view               file_;
    std::size_t             offset_;
    const endian_convertor* conv_;

    [[nodiscard]] result<fat_arch> entry() const noexcept {
        return file_.read<fat_arch>(offset_);
    }

    template <typename T>
    [[nodiscard]] T cvt(T val) const noexcept {
        return conv_ ? (*conv_)(val) : val;
    }

public:
    fat_arch_ref(byte_view file, std::size_t offset,
                 const endian_convertor* conv) noexcept
        : file_(file), offset_(offset), conv_(conv) {}

    [[nodiscard]] int32_t  cputype()    const noexcept { auto e = entry(); return e ? cvt(e->cputype)    : 0; }
    [[nodiscard]] int32_t  cpusubtype() const noexcept { auto e = entry(); return e ? cvt(e->cpusubtype) : 0; }
    [[nodiscard]] uint32_t offset_val() const noexcept { auto e = entry(); return e ? cvt(e->offset)     : 0; }
    [[nodiscard]] uint32_t size()       const noexcept { auto e = entry(); return e ? cvt(e->size)       : 0; }
    [[nodiscard]] uint32_t align()      const noexcept { auto e = entry(); return e ? cvt(e->align)      : 0; }

    /// Zero-copy view of the architecture slice data.
    [[nodiscard]] byte_view data() const noexcept {
        auto off = offset_val();
        auto sz  = size();
        if (sz == 0) return {};
        auto v = file_.subview(off, sz);
        return v ? *v : byte_view{};
    }
};

// ================================================================
//  fat_arch_range -- iterate over fat_arch entries
// ================================================================

class fat_arch_range {
    byte_view               file_;
    std::size_t             first_;   // offset of first fat_arch
    uint32_t                count_;   // nfat_arch
    const endian_convertor* conv_;

public:
    class iterator {
        byte_view               data_;
        std::size_t             offset_;
        uint32_t                index_;
        const endian_convertor* conv_;

    public:
        using difference_type   = std::ptrdiff_t;
        using value_type        = fat_arch_ref;
        using pointer           = void;
        using reference         = value_type;
        using iterator_category = std::input_iterator_tag;

        iterator(byte_view d, std::size_t off, uint32_t idx,
                 const endian_convertor* c) noexcept
            : data_(d), offset_(off), index_(idx), conv_(c) {}

        value_type operator*() const { return {data_, offset_, conv_}; }
        iterator& operator++() {
            offset_ += sizeof(fat_arch);
            ++index_;
            return *this;
        }
        iterator operator++(int) { auto t = *this; ++(*this); return t; }
        bool operator==(const iterator& o) const noexcept { return index_ == o.index_; }
        bool operator!=(const iterator& o) const noexcept { return index_ != o.index_; }
    };

    fat_arch_range(byte_view data, std::size_t first, uint32_t count,
                   const endian_convertor* conv) noexcept
        : file_(data), first_(first), count_(count), conv_(conv) {}

    [[nodiscard]] iterator    begin() const { return {file_, first_, 0, conv_}; }
    [[nodiscard]] iterator    end()   const { return {file_, 0, count_, conv_}; }
    [[nodiscard]] std::size_t size()  const noexcept { return count_; }
    [[nodiscard]] bool        empty() const noexcept { return count_ == 0; }

    [[nodiscard]] fat_arch_ref operator[](uint32_t i) const noexcept {
        return {file_,
                first_ + static_cast<std::size_t>(i) * sizeof(fat_arch),
                conv_};
    }
};

// ================================================================
//  fat_find_arch -- locate a specific architecture in a fat binary
// ================================================================

/// Parse a fat binary and return a byte_view of the matching architecture
/// slice. Fat headers are always big-endian.
[[nodiscard]] inline result<byte_view> fat_find_arch(byte_view data,
                                                     int32_t target_cputype,
                                                     int32_t target_cpusubtype) noexcept {
    if (data.size() < sizeof(fat_header))
        return error_code::file_too_small;

    auto hdr = data.read<fat_header>(0);
    if (!hdr) return hdr.error();

    auto magic = hdr->magic;
    // Fat headers are big-endian by convention
    endian_convertor conv(byte_order::big);

    // Handle swapped fat magic (file is little-endian host reading)
    if (magic == FAT_CIGAM) {
        conv.setup(byte_order::big);  // Still big-endian wire format
    } else if (magic != FAT_MAGIC) {
        return error_code::fat_invalid_magic;
    }

    auto nfat = conv(hdr->nfat_arch);
    fat_arch_range range{data, sizeof(fat_header), nfat, &conv};

    for (auto arch : range) {
        if (arch.cputype() == target_cputype &&
            (target_cpusubtype == CPU_SUBTYPE_ALL || arch.cpusubtype() == target_cpusubtype)) {
            auto slice = data.subview(arch.offset_val(), arch.size());
            if (!slice) return error_code::out_of_bounds;
            return *slice;
        }
    }

    return error_code::fat_arch_not_found;
}

} // namespace macho
