#pragma once

/// Mutable section entry for the Mach-O editor.
/// Owns a copy of section data and all header fields.
///
/// Mach-O sections live inside segment load commands.
/// Each section has a 16-char sectname and a 16-char segname.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include <macho/platform/schema.hpp>

namespace macho {

template <typename Traits>
class section_entry {
    using address_type = typename Traits::address_type;

    std::string        sectname_;       // max 16 characters
    std::string        segname_;        // max 16 characters (parent segment)
    address_type       addr_       = 0;
    uint64_t           size_       = 0; // logical size (may differ from data)
    uint32_t           align_      = 0; // power-of-2 alignment exponent
    uint32_t           reloff_     = 0;
    uint32_t           nreloc_     = 0;
    uint32_t           flags_      = 0;
    uint32_t           reserved1_  = 0;
    uint32_t           reserved2_  = 0;
    uint32_t           reserved3_  = 0; // 64-bit only

    std::vector<char>  data_;

    // Set during layout
    uint32_t           offset_     = 0;
    uint32_t           index_      = 0;

public:
    section_entry() = default;

    section_entry(std::string sectname, std::string segname,
                  uint32_t flags = S_REGULAR)
        : sectname_(std::move(sectname))
        , segname_(std::move(segname))
        , flags_(flags) {}

    // ── Accessors ───────────────────────────────────────────────
    [[nodiscard]] const std::string& sectname()  const noexcept { return sectname_; }
    [[nodiscard]] const std::string& segname()   const noexcept { return segname_; }
    [[nodiscard]] address_type       addr()      const noexcept { return addr_; }
    [[nodiscard]] uint64_t           size()      const noexcept {
        return size_ > 0 ? size_ : data_.size();
    }
    [[nodiscard]] uint32_t           align()     const noexcept { return align_; }
    [[nodiscard]] uint32_t           reloff()    const noexcept { return reloff_; }
    [[nodiscard]] uint32_t           nreloc()    const noexcept { return nreloc_; }
    [[nodiscard]] uint32_t           flags()     const noexcept { return flags_; }
    [[nodiscard]] uint32_t           reserved1() const noexcept { return reserved1_; }
    [[nodiscard]] uint32_t           reserved2() const noexcept { return reserved2_; }
    [[nodiscard]] uint32_t           reserved3() const noexcept { return reserved3_; }
    [[nodiscard]] uint32_t           offset()    const noexcept { return offset_; }
    [[nodiscard]] uint32_t           index()     const noexcept { return index_; }

    [[nodiscard]] const std::vector<char>& data() const noexcept { return data_; }

    /// Data size on disk (zerofill sections have no file data).
    [[nodiscard]] std::size_t data_size() const noexcept {
        auto sec_type = flags_ & SECTION_TYPE;
        if (sec_type == S_ZEROFILL || sec_type == S_GB_ZEROFILL ||
            sec_type == S_THREAD_LOCAL_ZEROFILL) {
            return 0;
        }
        return data_.size();
    }

    // ── Mutators ────────────────────────────────────────────────
    void set_sectname(std::string n)    { sectname_ = std::move(n); }
    void set_segname(std::string n)     { segname_ = std::move(n); }
    void set_addr(address_type a)       { addr_ = a; }
    void set_size(uint64_t s)           { size_ = s; }
    void set_align(uint32_t a)          { align_ = a; }
    void set_reloff(uint32_t r)         { reloff_ = r; }
    void set_nreloc(uint32_t n)         { nreloc_ = n; }
    void set_flags(uint32_t f)          { flags_ = f; }
    void set_reserved1(uint32_t r)      { reserved1_ = r; }
    void set_reserved2(uint32_t r)      { reserved2_ = r; }
    void set_reserved3(uint32_t r)      { reserved3_ = r; }

    void set_data(const char* d, std::size_t sz) {
        data_.assign(d, d + sz);
    }
    void set_data(const std::vector<char>& d) { data_ = d; }
    void set_data(std::vector<char>&& d)      { data_ = std::move(d); }
    void append_data(const char* d, std::size_t sz) {
        data_.insert(data_.end(), d, d + sz);
    }

    // ── Layout helpers (called by layout engine) ────────────────
    void set_offset(uint32_t o) { offset_ = o; }
    void set_index(uint32_t i)  { index_ = i; }
};

} // namespace macho
