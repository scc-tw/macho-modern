#pragma once

/// Zero-copy load command views.
///
///   load_command_ref   -- proxy to a single load command
///   load_command_range -- iterable range over all load commands

#include <cstddef>
#include <cstdint>
#include <macho/core/byte_view.hpp>
#include <macho/core/endian.hpp>
#include <macho/platform/schema.hpp>

namespace macho {

// ================================================================
//  load_command_ref -- proxy to one load command
// ================================================================

class load_command_ref {
    byte_view               file_;
    std::size_t             offset_;
    const endian_convertor* conv_;

    [[nodiscard]] result<load_command> lc() const noexcept {
        return file_.read<load_command>(offset_);
    }

    template <typename T>
    [[nodiscard]] T cvt(T val) const noexcept {
        return conv_ ? (*conv_)(val) : val;
    }

public:
    load_command_ref(byte_view file, std::size_t offset,
                     const endian_convertor* conv) noexcept
        : file_(file), offset_(offset), conv_(conv) {}

    [[nodiscard]] std::size_t offset_in_file() const noexcept { return offset_; }

    [[nodiscard]] uint32_t cmd()     const noexcept { auto c = lc(); return c ? cvt(c->cmd)     : 0; }
    [[nodiscard]] uint32_t cmdsize() const noexcept { auto c = lc(); return c ? cvt(c->cmdsize) : 0; }

    /// Zero-copy view of the entire load command (including the base header).
    [[nodiscard]] byte_view data() const noexcept {
        auto sz = cmdsize();
        if (sz == 0) return {};
        auto v = file_.subview(offset_, sz);
        return v ? *v : byte_view{};
    }

    [[nodiscard]] const byte_view&        raw_file()  const noexcept { return file_; }
    [[nodiscard]] const endian_convertor*  convertor() const noexcept { return conv_; }

    // ---- Type tests ----
    [[nodiscard]] bool is_segment()         const noexcept { auto c = cmd(); return c == LC_SEGMENT || c == LC_SEGMENT_64; }
    [[nodiscard]] bool is_symtab()          const noexcept { return cmd() == LC_SYMTAB; }
    [[nodiscard]] bool is_dysymtab()        const noexcept { return cmd() == LC_DYSYMTAB; }
    [[nodiscard]] bool is_dylib()           const noexcept {
        auto c = cmd();
        return c == LC_LOAD_DYLIB || c == LC_ID_DYLIB ||
               c == LC_LOAD_WEAK_DYLIB || c == LC_REEXPORT_DYLIB ||
               c == LC_LAZY_LOAD_DYLIB || c == LC_LOAD_UPWARD_DYLIB;
    }
    [[nodiscard]] bool is_uuid()            const noexcept { return cmd() == LC_UUID; }
    [[nodiscard]] bool is_main()            const noexcept { return cmd() == LC_MAIN; }
    [[nodiscard]] bool is_build_version()   const noexcept { return cmd() == LC_BUILD_VERSION; }
    [[nodiscard]] bool is_rpath()           const noexcept { return cmd() == LC_RPATH; }
    [[nodiscard]] bool is_dyld_info()       const noexcept {
        auto c = cmd();
        return c == LC_DYLD_INFO || c == LC_DYLD_INFO_ONLY;
    }
    [[nodiscard]] bool is_code_signature()  const noexcept { return cmd() == LC_CODE_SIGNATURE; }
    [[nodiscard]] bool is_version_min()    const noexcept {
        auto c = cmd();
        return c == LC_VERSION_MIN_MACOSX || c == LC_VERSION_MIN_IPHONEOS ||
               c == LC_VERSION_MIN_TVOS   || c == LC_VERSION_MIN_WATCHOS;
    }
    [[nodiscard]] bool is_source_version() const noexcept { return cmd() == LC_SOURCE_VERSION; }
    [[nodiscard]] bool is_function_starts() const noexcept { return cmd() == LC_FUNCTION_STARTS; }
    [[nodiscard]] bool is_data_in_code()   const noexcept { return cmd() == LC_DATA_IN_CODE; }
    [[nodiscard]] bool is_encryption_info() const noexcept {
        auto c = cmd();
        return c == LC_ENCRYPTION_INFO || c == LC_ENCRYPTION_INFO_64;
    }
    [[nodiscard]] bool is_dylinker()       const noexcept {
        auto c = cmd();
        return c == LC_LOAD_DYLINKER || c == LC_ID_DYLINKER;
    }
    [[nodiscard]] bool is_thread()         const noexcept {
        auto c = cmd();
        return c == LC_THREAD || c == LC_UNIXTHREAD;
    }
    [[nodiscard]] bool is_exports_trie()   const noexcept { return cmd() == LC_DYLD_EXPORTS_TRIE; }
    [[nodiscard]] bool is_chained_fixups() const noexcept { return cmd() == LC_DYLD_CHAINED_FIXUPS; }
    [[nodiscard]] bool is_note()           const noexcept { return cmd() == LC_NOTE; }
    [[nodiscard]] bool is_linkedit_data()  const noexcept {
        auto c = cmd();
        return c == LC_CODE_SIGNATURE || c == LC_FUNCTION_STARTS ||
               c == LC_DATA_IN_CODE  || c == LC_SEGMENT_SPLIT_INFO ||
               c == LC_DYLIB_CODE_SIGN_DRS || c == LC_LINKER_OPTIMIZATION_HINT;
    }

    /// Read this load command as a specific type T (e.g., `read_as<uuid_command>()`).
    template <typename T>
    [[nodiscard]] result<T> read_as() const noexcept {
        return file_.read<T>(offset_);
    }
};

// ================================================================
//  load_command_range -- iterate through all load commands
// ================================================================

class load_command_range {
    byte_view               file_;
    std::size_t             start_;   // offset of first load command
    uint32_t                count_;   // ncmds
    const endian_convertor* conv_;

public:
    class iterator {
        byte_view               data_;
        std::size_t             offset_;
        uint32_t                index_;
        const endian_convertor* conv_;

    public:
        using difference_type   = std::ptrdiff_t;
        using value_type        = load_command_ref;
        using pointer           = void;
        using reference         = value_type;
        using iterator_category = std::input_iterator_tag;

        iterator(byte_view d, std::size_t off, uint32_t idx,
                 const endian_convertor* c) noexcept
            : data_(d), offset_(off), index_(idx), conv_(c) {}

        value_type operator*() const { return {data_, offset_, conv_}; }
        iterator& operator++() {
            // Read cmdsize to advance to the next load command
            load_command_ref ref{data_, offset_, conv_};
            auto sz = ref.cmdsize();
            offset_ += (sz >= sizeof(load_command)) ? sz : sizeof(load_command);
            ++index_;
            return *this;
        }
        iterator operator++(int) { auto t = *this; ++(*this); return t; }
        bool operator==(const iterator& o) const noexcept { return index_ == o.index_; }
        bool operator!=(const iterator& o) const noexcept { return index_ != o.index_; }
    };

    load_command_range(byte_view data, std::size_t start, uint32_t count,
                       const endian_convertor* conv) noexcept
        : file_(data), start_(start), count_(count), conv_(conv) {}

    [[nodiscard]] iterator    begin() const { return {file_, start_, 0, conv_}; }
    [[nodiscard]] iterator    end()   const { return {file_, 0, count_, conv_}; }
    [[nodiscard]] std::size_t size()  const noexcept { return count_; }
    [[nodiscard]] bool        empty() const noexcept { return count_ == 0; }
};

} // namespace macho
