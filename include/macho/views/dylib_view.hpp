#pragma once

/// Zero-copy dylib command view.
///
///   dylib_ref -- proxy to a dylib_command (LC_LOAD_DYLIB, LC_ID_DYLIB, etc.)

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <macho/core/byte_view.hpp>
#include <macho/core/endian.hpp>
#include <macho/platform/schema.hpp>
#include <macho/views/load_command_view.hpp>

namespace macho {

// ================================================================
//  dylib_ref -- proxy to one dylib_command
// ================================================================

class dylib_ref {
    byte_view               file_;
    std::size_t             offset_;  // offset of the dylib_command in file
    const endian_convertor* conv_;

    [[nodiscard]] result<dylib_command> dc() const noexcept {
        return file_.read<dylib_command>(offset_);
    }

    template <typename T>
    [[nodiscard]] T cvt(T val) const noexcept {
        return conv_ ? (*conv_)(val) : val;
    }

public:
    dylib_ref(byte_view file, std::size_t offset,
              const endian_convertor* conv) noexcept
        : file_(file), offset_(offset), conv_(conv) {}

    /// Construct from a load_command_ref (just reuses its offset/file/conv).
    explicit dylib_ref(const load_command_ref& lc) noexcept
        : file_(lc.raw_file()), offset_(lc.offset_in_file()), conv_(lc.convertor()) {}

    /// Dylib install name -- string at name_offset bytes from start of the command.
    [[nodiscard]] std::string_view name() const noexcept {
        auto d = dc();
        if (!d) return {};
        auto name_off = cvt(d->dylib.name_offset);
        auto cmd_size = cvt(d->cmdsize);
        if (name_off >= cmd_size) return {};
        // String is within the load command bounds
        return file_.read_cstring(offset_ + name_off,
                                  cmd_size - name_off);
    }

    [[nodiscard]] uint32_t timestamp()              const noexcept { auto d = dc(); return d ? cvt(d->dylib.timestamp)              : 0; }
    [[nodiscard]] uint32_t current_version()        const noexcept { auto d = dc(); return d ? cvt(d->dylib.current_version)        : 0; }
    [[nodiscard]] uint32_t compatibility_version()  const noexcept { auto d = dc(); return d ? cvt(d->dylib.compatibility_version)  : 0; }

    /// Format a Mach-O packed version (X.Y.Z) as a string.
    [[nodiscard]] std::string current_version_string() const noexcept {
        return format_version(current_version());
    }

    [[nodiscard]] std::string compatibility_version_string() const noexcept {
        return format_version(compatibility_version());
    }

private:
    [[nodiscard]] static std::string format_version(uint32_t v) noexcept {
        // Mach-O version encoding: major(16) . minor(8) . patch(8)
        auto major = (v >> 16) & 0xFFFFu;
        auto minor = (v >>  8) & 0xFFu;
        auto patch =  v        & 0xFFu;
        return std::to_string(major) + "." +
               std::to_string(minor) + "." +
               std::to_string(patch);
    }
};

} // namespace macho
