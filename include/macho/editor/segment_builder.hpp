#pragma once

/// Mutable segment builder for the Mach-O editor.
///
/// A Mach-O segment is a load command (LC_SEGMENT / LC_SEGMENT_64) that
/// contains zero or more sections. The segment_builder owns section_entry
/// objects and provides the methods to populate them.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include <optional>
#include <string_view>
#include <macho/platform/schema.hpp>
#include <macho/platform/traits.hpp>
#include <macho/editor/section_entry.hpp>

namespace macho {

template <typename Traits>
class segment_builder {
    using address_type = typename Traits::address_type;

    std::string        segname_;        // max 16 characters
    address_type       vmaddr_    = 0;
    address_type       vmsize_    = 0;
    uint64_t           fileoff_   = 0;
    uint64_t           filesize_  = 0;
    int32_t            maxprot_   = VM_PROT_READ | VM_PROT_WRITE | VM_PROT_EXECUTE;
    int32_t            initprot_  = VM_PROT_NONE;
    uint32_t           flags_     = 0;

    std::vector<section_entry<Traits>> sections_;

    // Set during layout
    uint32_t           index_     = 0;

public:
    segment_builder() = default;

    explicit segment_builder(std::string segname)
        : segname_(std::move(segname)) {}

    // ── Accessors ───────────────────────────────────────────────
    [[nodiscard]] const std::string& segname()  const noexcept { return segname_; }
    [[nodiscard]] address_type       vmaddr()   const noexcept { return vmaddr_; }
    [[nodiscard]] address_type       vmsize()   const noexcept { return vmsize_; }
    [[nodiscard]] uint64_t           fileoff()  const noexcept { return fileoff_; }
    [[nodiscard]] uint64_t           filesize() const noexcept { return filesize_; }
    [[nodiscard]] int32_t            maxprot()  const noexcept { return maxprot_; }
    [[nodiscard]] int32_t            initprot() const noexcept { return initprot_; }
    [[nodiscard]] uint32_t           flags()    const noexcept { return flags_; }
    [[nodiscard]] uint32_t           index()    const noexcept { return index_; }

    [[nodiscard]] std::vector<section_entry<Traits>>& sections() noexcept {
        return sections_;
    }
    [[nodiscard]] const std::vector<section_entry<Traits>>& sections() const noexcept {
        return sections_;
    }
    [[nodiscard]] std::size_t section_count() const noexcept {
        return sections_.size();
    }

    // ── Mutators ────────────────────────────────────────────────
    void set_segname(std::string n)     { segname_ = std::move(n); }
    void set_vmaddr(address_type a)     { vmaddr_ = a; }
    void set_vmsize(address_type s)     { vmsize_ = s; }
    void set_fileoff(uint64_t o)        { fileoff_ = o; }
    void set_filesize(uint64_t s)       { filesize_ = s; }
    void set_maxprot(int32_t p)         { maxprot_ = p; }
    void set_initprot(int32_t p)        { initprot_ = p; }
    void set_flags(uint32_t f)          { flags_ = f; }

    /// Add a section to this segment and return a reference.
    section_entry<Traits>& add_section(std::string sectname,
                                        uint32_t sec_flags = S_REGULAR) {
        sections_.emplace_back(std::move(sectname), segname_, sec_flags);
        return sections_.back();
    }

    /// Find a section by name within this segment.
    [[nodiscard]] std::optional<std::size_t> find_section(
            std::string_view sectname) const noexcept {
        for (std::size_t i = 0; i < sections_.size(); ++i) {
            if (sections_[i].sectname() == sectname) return i;
        }
        return std::nullopt;
    }

    // ── Layout helpers ──────────────────────────────────────────

    /// Size of the segment load command including trailing section headers.
    [[nodiscard]] uint32_t command_size() const noexcept {
        using seg_cmd_t = typename Traits::segment_command_type;
        using sec_t     = typename Traits::section_type;
        return static_cast<uint32_t>(
            sizeof(seg_cmd_t) + sections_.size() * sizeof(sec_t));
    }

    void set_index(uint32_t i) { index_ = i; }
};

} // namespace macho
