#pragma once

/// macho_editor<Traits> -- the mutable write API.
///
/// Usage:
///   macho_editor<macho64_traits> ed;
///   ed.create(CPU_TYPE_X86_64, CPU_SUBTYPE_X86_64_ALL, MH_EXECUTE);
///   auto& text_seg = ed.add_segment("__TEXT");
///   text_seg.set_initprot(VM_PROT_READ | VM_PROT_EXECUTE);
///   auto& text_sec = text_seg.add_section("__text");
///   text_sec.set_flags(S_ATTR_PURE_INSTRUCTIONS | S_ATTR_SOME_INSTRUCTIONS);
///   text_sec.set_data(code, sizeof(code));
///   ed.set_entry(entry_offset);
///   auto result = ed.save();

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include <macho/core/endian.hpp>
#include <macho/core/result.hpp>
#include <macho/core/safe_math.hpp>
#include <macho/platform/schema.hpp>
#include <macho/platform/traits.hpp>
#include <macho/editor/string_table_builder.hpp>
#include <macho/editor/section_entry.hpp>
#include <macho/editor/segment_builder.hpp>
#include <macho/editor/symbol_builder.hpp>
#include <macho/editor/relocation_builder.hpp>
#include <macho/editor/dylib_builder.hpp>
#include <macho/editor/layout.hpp>

namespace macho {

template <typename Traits>
class macho_editor {
    using header_type  = typename Traits::header_type;
    using seg_cmd_type = typename Traits::segment_command_type;
    using sec_type     = typename Traits::section_type;
    using address_type = typename Traits::address_type;

    endian_convertor conv_;

    // Header fields
    int32_t   cputype_    = 0;
    int32_t   cpusubtype_ = 0;
    uint32_t  filetype_   = MH_OBJECT;
    uint32_t  flags_      = 0;
    uint32_t  reserved_   = 0;   // 64-bit only

    // Entry point (LC_MAIN)
    std::optional<uint64_t> entryoff_;
    uint64_t                stacksize_ = 0;

    // Builders
    std::vector<segment_builder<Traits>> segments_;
    symbol_builder<Traits>               symtab_;
    string_table_builder                 strtab_;
    relocation_builder                   relocs_;
    dylib_builder                        dylibs_;

    // Extra raw load commands (opaque blobs the user can inject)
    std::vector<std::vector<char>>       extra_load_commands_;

public:
    using traits_type = Traits;

    macho_editor() {
        // Default to native byte order
        conv_.setup(native_byte_order);
    }

    /// Initialize a new Mach-O file from scratch.
    void create(int32_t cputype, int32_t cpusubtype, uint32_t filetype,
                byte_order order = native_byte_order) {
        cputype_    = cputype;
        cpusubtype_ = cpusubtype;
        filetype_   = filetype;
        conv_.setup(order);
    }

    // ── Header setters ──────────────────────────────────────────
    void set_cputype(int32_t v)       { cputype_ = v; }
    void set_cpusubtype(int32_t v)    { cpusubtype_ = v; }
    void set_filetype(uint32_t v)     { filetype_ = v; }
    void set_flags(uint32_t f)        { flags_ = f; }
    void set_reserved(uint32_t r)     { reserved_ = r; }
    void set_byte_order(byte_order o) { conv_.setup(o); }

    // ── Header getters ──────────────────────────────────────────
    [[nodiscard]] int32_t   cputype()    const noexcept { return cputype_; }
    [[nodiscard]] int32_t   cpusubtype() const noexcept { return cpusubtype_; }
    [[nodiscard]] uint32_t  filetype()   const noexcept { return filetype_; }
    [[nodiscard]] uint32_t  flags()      const noexcept { return flags_; }
    [[nodiscard]] uint32_t  reserved()   const noexcept { return reserved_; }

    [[nodiscard]] const endian_convertor& convertor() const noexcept {
        return conv_;
    }

    // ── Entry point (LC_MAIN) ───────────────────────────────────
    void set_entry(uint64_t offset, uint64_t stack = 0) {
        entryoff_  = offset;
        stacksize_ = stack;
    }
    void clear_entry()                                     { entryoff_.reset(); }
    [[nodiscard]] std::optional<uint64_t> entryoff() const noexcept {
        return entryoff_;
    }
    [[nodiscard]] uint64_t stacksize() const noexcept { return stacksize_; }

    // ── Segment management ──────────────────────────────────────
    [[nodiscard]] std::vector<segment_builder<Traits>>& segments() noexcept {
        return segments_;
    }
    [[nodiscard]] const std::vector<segment_builder<Traits>>& segments() const noexcept {
        return segments_;
    }

    segment_builder<Traits>& add_segment(std::string name) {
        segments_.emplace_back(std::move(name));
        return segments_.back();
    }

    [[nodiscard]] std::optional<std::size_t> find_segment(
            std::string_view name) const noexcept {
        for (std::size_t i = 0; i < segments_.size(); ++i) {
            if (segments_[i].segname() == name) return i;
        }
        return std::nullopt;
    }

    // ── Symbol table ────────────────────────────────────────────
    [[nodiscard]] symbol_builder<Traits>& symbols() noexcept { return symtab_; }
    [[nodiscard]] const symbol_builder<Traits>& symbols() const noexcept {
        return symtab_;
    }

    // ── Relocations ─────────────────────────────────────────────
    [[nodiscard]] relocation_builder& relocations() noexcept { return relocs_; }
    [[nodiscard]] const relocation_builder& relocations() const noexcept {
        return relocs_;
    }

    // ── Dylibs ──────────────────────────────────────────────────
    [[nodiscard]] dylib_builder& dylibs() noexcept { return dylibs_; }
    [[nodiscard]] const dylib_builder& dylibs() const noexcept { return dylibs_; }

    void add_dylib(std::string name, uint32_t current_version,
                   uint32_t compat_version,
                   uint32_t cmd = LC_LOAD_DYLIB) {
        dylibs_.add(std::move(name), current_version, compat_version, cmd);
    }

    // ── Extra load commands ─────────────────────────────────────
    void add_load_command(std::vector<char> blob) {
        extra_load_commands_.push_back(std::move(blob));
    }

    // ── String table (for manual control) ───────────────────────
    [[nodiscard]] string_table_builder& string_table() noexcept { return strtab_; }

    // ── Save to binary ──────────────────────────────────────────
    [[nodiscard]] result<std::vector<char>> save() {
        // ── Step 1: Build all load command blobs ────────────────

        // 1a. Segment commands (each includes inline section headers)
        // We'll serialize these after layout, but need sizes now.
        uint32_t ncmds = 0;
        uint32_t sizeofcmds = 0;

        // Segment commands
        for (const auto& seg : segments_) {
            sizeofcmds += seg.command_size();
            ++ncmds;
        }

        // LC_SYMTAB (always emitted if we have symbols)
        bool has_symtab = (symtab_.count() > 0);
        if (has_symtab) {
            sizeofcmds += static_cast<uint32_t>(sizeof(symtab_command));
            ++ncmds;
        }

        // LC_DYSYMTAB (emitted alongside symtab for linked binaries)
        bool has_dysymtab = has_symtab && (filetype_ != MH_OBJECT);
        if (has_dysymtab) {
            sizeofcmds += static_cast<uint32_t>(sizeof(dysymtab_command));
            ++ncmds;
        }

        // Dylib commands
        auto dylib_blobs = dylibs_.build(conv_);
        for (const auto& blob : dylib_blobs) {
            sizeofcmds += static_cast<uint32_t>(blob.size());
            ++ncmds;
        }

        // LC_MAIN
        if (entryoff_.has_value()) {
            sizeofcmds += static_cast<uint32_t>(sizeof(entry_point_command));
            ++ncmds;
        }

        // Extra load commands
        for (const auto& lc : extra_load_commands_) {
            sizeofcmds += static_cast<uint32_t>(lc.size());
            ++ncmds;
        }

        // ── Step 2: Build symtab/strtab binary data ────────────
        strtab_.clear();
        auto symtab_data = symtab_.build(strtab_, conv_);
        auto symtab_size = static_cast<uint32_t>(symtab_data.size());
        auto strtab_size = static_cast<uint32_t>(strtab_.size());

        // ── Step 3: Build relocation data ──────────────────────
        auto reloc_data = relocs_.build(conv_);
        auto reloc_size = static_cast<uint32_t>(reloc_data.size());

        // ── Step 4: Compute layout ─────────────────────────────
        auto lr = compute_layout<Traits>(
            segments_, sizeofcmds, reloc_size, symtab_size, strtab_size);
        if (!lr) return lr.error();

        // ── Step 5: Allocate output buffer ─────────────────────
        std::vector<char> buf(static_cast<std::size_t>(lr->total_size), '\0');

        // ── Step 6: Write header ───────────────────────────────
        write_header(buf, *lr, ncmds, sizeofcmds);

        // ── Step 7: Write load commands ────────────────────────
        auto lc_cursor = static_cast<std::size_t>(lr->load_commands_off);

        // 7a. Segment commands + section headers
        for (const auto& seg : segments_) {
            lc_cursor += write_segment_command(buf, lc_cursor, seg, *lr);
        }

        // 7b. LC_SYMTAB
        if (has_symtab) {
            lc_cursor += write_symtab_command(buf, lc_cursor, *lr,
                                               symtab_size, strtab_size);
        }

        // 7c. LC_DYSYMTAB
        if (has_dysymtab) {
            lc_cursor += write_dysymtab_command(buf, lc_cursor);
        }

        // 7d. Dylib commands
        for (const auto& blob : dylib_blobs) {
            std::memcpy(buf.data() + lc_cursor, blob.data(), blob.size());
            lc_cursor += blob.size();
        }

        // 7e. LC_MAIN
        if (entryoff_.has_value()) {
            lc_cursor += write_entry_command(buf, lc_cursor);
        }

        // 7f. Extra load commands
        for (const auto& lc : extra_load_commands_) {
            std::memcpy(buf.data() + lc_cursor, lc.data(), lc.size());
            lc_cursor += lc.size();
        }

        // ── Step 8: Write section data ─────────────────────────
        for (const auto& seg : segments_) {
            for (const auto& sec : seg.sections()) {
                if (sec.data_size() > 0 && sec.offset() > 0) {
                    std::memcpy(buf.data() + sec.offset(),
                                sec.data().data(), sec.data_size());
                }
            }
        }

        // ── Step 9: Write relocations ──────────────────────────
        if (!reloc_data.empty()) {
            std::memcpy(buf.data() + lr->reloc_off,
                        reloc_data.data(), reloc_data.size());
        }

        // ── Step 10: Write symbol table ────────────────────────
        if (!symtab_data.empty()) {
            std::memcpy(buf.data() + lr->symtab_off,
                        symtab_data.data(), symtab_data.size());
        }

        // ── Step 11: Write string table ────────────────────────
        if (strtab_.size() > 0) {
            std::memcpy(buf.data() + lr->strtab_off,
                        strtab_.data().data(), strtab_.size());
        }

        return buf;
    }

private:
    // ── Write helpers ───────────────────────────────────────────

    void write_header(std::vector<char>& buf,
                      const layout_result<Traits>& /*lr*/,
                      uint32_t ncmds,
                      uint32_t sizeofcmds) {
        header_type hdr{};

        hdr.magic      = conv_(Traits::magic);
        hdr.cputype    = conv_(cputype_);
        hdr.cpusubtype = conv_(cpusubtype_);
        hdr.filetype   = conv_(filetype_);
        hdr.ncmds      = conv_(ncmds);
        hdr.sizeofcmds = conv_(sizeofcmds);
        hdr.flags      = conv_(flags_);

        if constexpr (std::is_same_v<Traits, macho64_traits>) {
            hdr.reserved = conv_(reserved_);
        }

        std::memcpy(buf.data(), &hdr, sizeof(header_type));
    }

    /// Write a segment command and its section headers. Returns bytes written.
    [[nodiscard]] std::size_t write_segment_command(
            std::vector<char>& buf,
            std::size_t offset,
            const segment_builder<Traits>& seg,
            const layout_result<Traits>& /*lr*/) const {

        seg_cmd_type sc{};
        sc.cmd     = conv_(Traits::lc_segment);
        sc.cmdsize = conv_(seg.command_size());

        // Copy segment name (zero-padded char[16])
        write_name16(sc.segname, seg.segname());

        if constexpr (std::is_same_v<Traits, macho32_traits>) {
            sc.vmaddr   = conv_(static_cast<uint32_t>(seg.vmaddr()));
            sc.vmsize   = conv_(static_cast<uint32_t>(seg.vmsize()));
            sc.fileoff  = conv_(static_cast<uint32_t>(seg.fileoff()));
            sc.filesize = conv_(static_cast<uint32_t>(seg.filesize()));
        } else {
            sc.vmaddr   = conv_(static_cast<uint64_t>(seg.vmaddr()));
            sc.vmsize   = conv_(static_cast<uint64_t>(seg.vmsize()));
            sc.fileoff  = conv_(static_cast<uint64_t>(seg.fileoff()));
            sc.filesize = conv_(static_cast<uint64_t>(seg.filesize()));
        }

        sc.maxprot  = conv_(seg.maxprot());
        sc.initprot = conv_(seg.initprot());
        sc.nsects   = conv_(static_cast<uint32_t>(seg.section_count()));
        sc.flags    = conv_(seg.flags());

        std::memcpy(buf.data() + offset, &sc, sizeof(seg_cmd_type));
        std::size_t cursor = sizeof(seg_cmd_type);

        // Write section headers
        for (const auto& sec : seg.sections()) {
            cursor += write_section_header(buf, offset + cursor, sec);
        }

        return cursor;
    }

    /// Write a single section header. Returns bytes written.
    [[nodiscard]] std::size_t write_section_header(
            std::vector<char>& buf,
            std::size_t offset,
            const section_entry<Traits>& sec) const {

        sec_type sh{};

        write_name16(sh.sectname, sec.sectname());
        write_name16(sh.segname, sec.segname());

        if constexpr (std::is_same_v<Traits, macho32_traits>) {
            sh.addr = conv_(static_cast<uint32_t>(sec.addr()));
            sh.size = conv_(static_cast<uint32_t>(sec.size()));
        } else {
            sh.addr = conv_(static_cast<uint64_t>(sec.addr()));
            sh.size = conv_(static_cast<uint64_t>(sec.size()));
        }

        sh.offset    = conv_(sec.offset());
        sh.align     = conv_(sec.align());
        sh.reloff    = conv_(sec.reloff());
        sh.nreloc    = conv_(sec.nreloc());
        sh.flags     = conv_(sec.flags());
        sh.reserved1 = conv_(sec.reserved1());
        sh.reserved2 = conv_(sec.reserved2());

        if constexpr (std::is_same_v<Traits, macho64_traits>) {
            sh.reserved3 = conv_(sec.reserved3());
        }

        std::memcpy(buf.data() + offset, &sh, sizeof(sec_type));
        return sizeof(sec_type);
    }

    /// Write LC_SYMTAB command. Returns bytes written.
    [[nodiscard]] std::size_t write_symtab_command(
            std::vector<char>& buf,
            std::size_t offset,
            const layout_result<Traits>& lr,
            uint32_t symtab_size,
            uint32_t strtab_size) const {

        using nlist_t = typename Traits::nlist_type;
        symtab_command sc{};
        sc.cmd     = conv_(LC_SYMTAB);
        sc.cmdsize = conv_(static_cast<uint32_t>(sizeof(symtab_command)));
        sc.symoff  = conv_(static_cast<uint32_t>(lr.symtab_off));
        sc.nsyms   = conv_(static_cast<uint32_t>(
            symtab_size / static_cast<uint32_t>(sizeof(nlist_t))));
        sc.stroff  = conv_(static_cast<uint32_t>(lr.strtab_off));
        sc.strsize = conv_(strtab_size);

        std::memcpy(buf.data() + offset, &sc, sizeof(symtab_command));
        return sizeof(symtab_command);
    }

    /// Write LC_DYSYMTAB command (minimal). Returns bytes written.
    [[nodiscard]] std::size_t write_dysymtab_command(
            std::vector<char>& buf,
            std::size_t offset) const {

        dysymtab_command dc{};
        dc.cmd     = conv_(LC_DYSYMTAB);
        dc.cmdsize = conv_(static_cast<uint32_t>(sizeof(dysymtab_command)));
        // All other fields default to zero -- the user can populate via
        // add_load_command() for advanced dysymtab usage.

        std::memcpy(buf.data() + offset, &dc, sizeof(dysymtab_command));
        return sizeof(dysymtab_command);
    }

    /// Write LC_MAIN command. Returns bytes written.
    [[nodiscard]] std::size_t write_entry_command(
            std::vector<char>& buf,
            std::size_t offset) const {

        entry_point_command ec{};
        ec.cmd       = conv_(LC_MAIN);
        ec.cmdsize   = conv_(static_cast<uint32_t>(sizeof(entry_point_command)));
        ec.entryoff  = conv_(entryoff_.value_or(0));
        ec.stacksize = conv_(stacksize_);

        std::memcpy(buf.data() + offset, &ec, sizeof(entry_point_command));
        return sizeof(entry_point_command);
    }

    /// Copy a string into a char[16] field, zero-padding the remainder.
    static void write_name16(char (&dest)[16], const std::string& src) noexcept {
        std::memset(dest, 0, 16);
        auto len = (std::min)(src.size(), std::size_t{16});
        std::memcpy(dest, src.data(), len);
    }
};

} // namespace macho
