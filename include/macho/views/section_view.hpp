#pragma once

/// Zero-copy section views for Mach-O.
///
///   section_ref<Traits>   -- proxy to a single section/section_64
///   section_range<Traits> -- iterates sections within a specific segment

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <macho/core/byte_view.hpp>
#include <macho/core/endian.hpp>
#include <macho/platform/schema.hpp>
#include <macho/platform/traits.hpp>

namespace macho {

// ================================================================
//  section_ref<Traits> -- proxy to one section header
// ================================================================

template <typename Traits>
class section_ref {
    byte_view               file_;
    std::size_t             offset_;  // offset of this section struct in file
    const endian_convertor* conv_;

    using sect_t = typename Traits::section_type;

    [[nodiscard]] result<sect_t> sec() const noexcept {
        return file_.read<sect_t>(offset_);
    }

    template <typename T>
    [[nodiscard]] T cvt(T val) const noexcept {
        return conv_ ? (*conv_)(val) : val;
    }

public:
    section_ref(byte_view file, std::size_t offset,
                const endian_convertor* conv) noexcept
        : file_(file), offset_(offset), conv_(conv) {}

    [[nodiscard]] std::size_t offset_in_file() const noexcept { return offset_; }

    /// Section name from the char[16] sectname field.
    [[nodiscard]] std::string_view sectname() const noexcept {
        constexpr auto name_off = offsetof(sect_t, sectname);
        return file_.read_fixed_string(offset_ + name_off, 16);
    }

    /// Segment name from the char[16] segname field.
    [[nodiscard]] std::string_view segname() const noexcept {
        constexpr auto name_off = offsetof(sect_t, segname);
        return file_.read_fixed_string(offset_ + name_off, 16);
    }

    [[nodiscard]] uint64_t addr()    const noexcept { auto s = sec(); return s ? cvt(s->addr)    : 0; }
    [[nodiscard]] uint64_t size()    const noexcept { auto s = sec(); return s ? cvt(s->size)    : 0; }
    [[nodiscard]] uint32_t offset()  const noexcept { auto s = sec(); return s ? cvt(s->offset)  : 0; }
    [[nodiscard]] uint32_t align()   const noexcept { auto s = sec(); return s ? cvt(s->align)   : 0; }
    [[nodiscard]] uint32_t reloff()  const noexcept { auto s = sec(); return s ? cvt(s->reloff)  : 0; }
    [[nodiscard]] uint32_t nreloc()  const noexcept { auto s = sec(); return s ? cvt(s->nreloc)  : 0; }
    [[nodiscard]] uint32_t flags()   const noexcept { auto s = sec(); return s ? cvt(s->flags)   : 0; }

    /// Section type: low 8 bits of flags.
    [[nodiscard]] uint32_t section_type() const noexcept { return flags() & SECTION_TYPE; }

    /// Zero-copy view of this section's file data.
    [[nodiscard]] byte_view data() const noexcept {
        auto off = offset();
        auto sz  = size();
        if (sz == 0 || section_type() == S_ZEROFILL || section_type() == S_GB_ZEROFILL) return {};
        auto v = file_.subview(static_cast<std::size_t>(off),
                               static_cast<std::size_t>(sz));
        return v ? *v : byte_view{};
    }

    // ---- Convenience tests ----
    [[nodiscard]] bool is_text()            const noexcept { return sectname() == "__text"; }
    [[nodiscard]] bool is_zerofill()        const noexcept {
        auto t = section_type();
        return t == S_ZEROFILL || t == S_GB_ZEROFILL;
    }
    [[nodiscard]] bool is_code()            const noexcept {
        return (flags() & S_ATTR_PURE_INSTRUCTIONS) != 0 ||
               (flags() & S_ATTR_SOME_INSTRUCTIONS) != 0;
    }
    [[nodiscard]] bool has_relocations()    const noexcept { return nreloc() > 0; }
};

// ================================================================
//  section_range<Traits> -- iterate sections within a segment
// ================================================================

template <typename Traits>
class section_range {
    byte_view               file_;
    std::size_t             first_;   // offset of first section struct
    uint32_t                count_;   // nsects
    const endian_convertor* conv_;

public:
    class iterator {
        byte_view               data_;
        std::size_t             offset_;
        uint32_t                index_;
        const endian_convertor* conv_;

    public:
        using difference_type   = std::ptrdiff_t;
        using value_type        = section_ref<Traits>;
        using pointer           = void;
        using reference         = value_type;
        using iterator_category = std::input_iterator_tag;

        iterator(byte_view d, std::size_t off, uint32_t idx,
                 const endian_convertor* c) noexcept
            : data_(d), offset_(off), index_(idx), conv_(c) {}

        value_type operator*() const { return {data_, offset_, conv_}; }
        iterator& operator++() {
            offset_ += sizeof(typename Traits::section_type);
            ++index_;
            return *this;
        }
        iterator operator++(int) { auto t = *this; ++(*this); return t; }
        bool operator==(const iterator& o) const noexcept { return index_ == o.index_; }
        bool operator!=(const iterator& o) const noexcept { return index_ != o.index_; }
    };

    section_range(byte_view data, std::size_t first, uint32_t count,
                  const endian_convertor* conv) noexcept
        : file_(data), first_(first), count_(count), conv_(conv) {}

    [[nodiscard]] iterator    begin() const { return {file_, first_, 0, conv_}; }
    [[nodiscard]] iterator    end()   const { return {file_, 0, count_, conv_}; }
    [[nodiscard]] std::size_t size()  const noexcept { return count_; }
    [[nodiscard]] bool        empty() const noexcept { return count_ == 0; }

    [[nodiscard]] section_ref<Traits> operator[](uint32_t i) const noexcept {
        return {file_,
                first_ + static_cast<std::size_t>(i) * sizeof(typename Traits::section_type),
                conv_};
    }
};

} // namespace macho
