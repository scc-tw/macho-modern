#pragma once

/// Zero-copy segment views.
///
///   segment_ref<Traits>   -- proxy to a segment_command / segment_command_64
///   segment_range<Traits> -- filters load_command_range for segment commands

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>
#include <macho/core/byte_view.hpp>
#include <macho/core/endian.hpp>
#include <macho/platform/schema.hpp>
#include <macho/platform/traits.hpp>
#include <macho/views/load_command_view.hpp>

namespace macho {

// ================================================================
//  segment_ref<Traits> -- proxy to one segment command
// ================================================================

template <typename Traits>
class segment_ref {
    byte_view               file_;
    std::size_t             offset_;  // offset of the segment_command in file
    const endian_convertor* conv_;

    using seg_t = typename Traits::segment_command_type;

    [[nodiscard]] result<seg_t> seg() const noexcept {
        return file_.read<seg_t>(offset_);
    }

    template <typename T>
    [[nodiscard]] T cvt(T val) const noexcept {
        return conv_ ? (*conv_)(val) : val;
    }

public:
    segment_ref(byte_view file, std::size_t offset,
                const endian_convertor* conv) noexcept
        : file_(file), offset_(offset), conv_(conv) {}

    [[nodiscard]] std::size_t offset_in_file() const noexcept { return offset_; }

    /// Segment name from the char[16] field (NUL-padded).
    [[nodiscard]] std::string_view name() const noexcept {
        // segname is at a fixed offset within the struct (after cmd + cmdsize)
        constexpr auto name_off = offsetof(seg_t, segname);
        return file_.read_fixed_string(offset_ + name_off, 16);
    }

    [[nodiscard]] uint64_t vmaddr()   const noexcept { auto s = seg(); return s ? cvt(s->vmaddr)   : 0; }
    [[nodiscard]] uint64_t vmsize()   const noexcept { auto s = seg(); return s ? cvt(s->vmsize)   : 0; }
    [[nodiscard]] uint64_t fileoff()  const noexcept { auto s = seg(); return s ? cvt(s->fileoff)  : 0; }
    [[nodiscard]] uint64_t filesize() const noexcept { auto s = seg(); return s ? cvt(s->filesize) : 0; }
    [[nodiscard]] int32_t  maxprot()  const noexcept { auto s = seg(); return s ? cvt(s->maxprot)  : 0; }
    [[nodiscard]] int32_t  initprot() const noexcept { auto s = seg(); return s ? cvt(s->initprot) : 0; }
    [[nodiscard]] uint32_t nsects()   const noexcept { auto s = seg(); return s ? cvt(s->nsects)   : 0; }
    [[nodiscard]] uint32_t flags()    const noexcept { auto s = seg(); return s ? cvt(s->flags)    : 0; }

    /// Zero-copy view of the segment's file data.
    [[nodiscard]] byte_view data() const noexcept {
        auto off = fileoff();
        auto sz  = filesize();
        if (sz == 0) return {};
        auto v = file_.subview(static_cast<std::size_t>(off),
                               static_cast<std::size_t>(sz));
        return v ? *v : byte_view{};
    }

    /// The file offset where sections begin (right after the segment_command struct).
    [[nodiscard]] std::size_t sections_offset() const noexcept {
        return offset_ + sizeof(seg_t);
    }

    [[nodiscard]] const byte_view&        raw_file()  const noexcept { return file_; }
    [[nodiscard]] const endian_convertor*  convertor() const noexcept { return conv_; }

    // ---- Convenience name tests ----
    [[nodiscard]] bool is_text()     const noexcept { return name() == SEG_TEXT; }
    [[nodiscard]] bool is_data()     const noexcept { return name() == SEG_DATA; }
    [[nodiscard]] bool is_linkedit() const noexcept { return name() == SEG_LINKEDIT; }
};

// ================================================================
//  segment_range<Traits> -- filters load commands for segments
// ================================================================

template <typename Traits>
class segment_range {
    byte_view               file_;
    std::size_t             lc_start_;   // offset of first load command
    uint32_t                lc_count_;   // ncmds
    const endian_convertor* conv_;

public:
    class iterator {
        byte_view               data_;
        std::size_t             offset_;     // current LC offset
        uint32_t                lc_index_;   // index in load commands
        uint32_t                lc_count_;   // total load commands
        const endian_convertor* conv_;

        void advance_to_segment() noexcept {
            while (lc_index_ < lc_count_) {
                load_command_ref ref{data_, offset_, conv_};
                auto c = ref.cmd();
                if (c == Traits::lc_segment) return;
                auto sz = ref.cmdsize();
                offset_ += (sz >= sizeof(load_command)) ? sz : sizeof(load_command);
                ++lc_index_;
            }
        }

    public:
        using difference_type   = std::ptrdiff_t;
        using value_type        = segment_ref<Traits>;
        using pointer           = void;
        using reference         = value_type;
        using iterator_category = std::input_iterator_tag;

        iterator(byte_view d, std::size_t off, uint32_t idx, uint32_t count,
                 const endian_convertor* c) noexcept
            : data_(d), offset_(off), lc_index_(idx), lc_count_(count), conv_(c)
        {
            advance_to_segment();
        }

        value_type operator*() const { return {data_, offset_, conv_}; }
        iterator& operator++() {
            load_command_ref ref{data_, offset_, conv_};
            auto sz = ref.cmdsize();
            offset_ += (sz >= sizeof(load_command)) ? sz : sizeof(load_command);
            ++lc_index_;
            advance_to_segment();
            return *this;
        }
        iterator operator++(int) { auto t = *this; ++(*this); return t; }
        bool operator==(const iterator& o) const noexcept { return lc_index_ == o.lc_index_; }
        bool operator!=(const iterator& o) const noexcept { return lc_index_ != o.lc_index_; }
    };

    segment_range(byte_view data, std::size_t lc_start, uint32_t lc_count,
                  const endian_convertor* conv) noexcept
        : file_(data), lc_start_(lc_start), lc_count_(lc_count), conv_(conv) {}

    [[nodiscard]] iterator begin() const {
        return {file_, lc_start_, 0, lc_count_, conv_};
    }
    [[nodiscard]] iterator end() const {
        return {file_, 0, lc_count_, lc_count_, conv_};
    }
    [[nodiscard]] bool empty() const noexcept {
        // Quick check: scan for at least one segment
        auto it = begin();
        auto e  = end();
        return it == e;
    }
};

} // namespace macho
