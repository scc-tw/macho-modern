#pragma once

/// Dylib load command builder for writing Mach-O files.
/// Accumulates LC_LOAD_DYLIB entries. Each entry becomes a complete
/// load command blob (dylib_command + NUL-terminated name, padded to
/// pointer-size alignment).

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <macho/core/endian.hpp>
#include <macho/platform/schema.hpp>

namespace macho {

class dylib_builder {
public:
    struct entry {
        std::string name;
        uint32_t    current_version       = 0;
        uint32_t    compatibility_version = 0;
        uint32_t    timestamp             = 0;
        uint32_t    cmd                   = LC_LOAD_DYLIB;
    };

    void add(std::string name, uint32_t current_ver,
             uint32_t compat_ver, uint32_t cmd = LC_LOAD_DYLIB) {
        entries_.push_back({std::move(name), current_ver, compat_ver, 0, cmd});
    }

    void add(entry e) {
        entries_.push_back(std::move(e));
    }

    [[nodiscard]] std::size_t count() const noexcept { return entries_.size(); }
    [[nodiscard]] const std::vector<entry>& entries() const noexcept {
        return entries_;
    }

    /// Build all dylib load commands. Returns a vector of individual
    /// load command blobs (each is a complete LC_LOAD_DYLIB command).
    [[nodiscard]] std::vector<std::vector<char>> build(
            const endian_convertor& conv) const {
        std::vector<std::vector<char>> result;
        result.reserve(entries_.size());

        for (const auto& e : entries_) {
            // The name string starts immediately after the dylib_command header.
            // Total size = sizeof(dylib_command) + name + NUL, rounded up to 4.
            auto name_offset = static_cast<uint32_t>(sizeof(dylib_command));
            auto raw_size = name_offset + static_cast<uint32_t>(e.name.size()) + 1u;
            // Pad to 4-byte (pointer-size) alignment
            auto padded_size = (raw_size + 3u) & ~3u;

            std::vector<char> blob(padded_size, '\0');

            dylib_command dc{};
            dc.cmd                          = conv(e.cmd);
            dc.cmdsize                      = conv(padded_size);
            dc.dylib.name_offset            = conv(name_offset);
            dc.dylib.timestamp              = conv(e.timestamp);
            dc.dylib.current_version        = conv(e.current_version);
            dc.dylib.compatibility_version  = conv(e.compatibility_version);

            std::memcpy(blob.data(), &dc, sizeof(dylib_command));
            std::memcpy(blob.data() + name_offset,
                        e.name.data(), e.name.size());
            // NUL terminator + padding already zeroed by vector init

            result.push_back(std::move(blob));
        }

        return result;
    }

    /// Total size of all dylib load commands combined.
    [[nodiscard]] uint32_t total_size() const noexcept {
        uint32_t total = 0;
        for (const auto& e : entries_) {
            auto name_offset = static_cast<uint32_t>(sizeof(dylib_command));
            auto raw_size = name_offset + static_cast<uint32_t>(e.name.size()) + 1u;
            total += (raw_size + 3u) & ~3u;
        }
        return total;
    }

    void clear() { entries_.clear(); }

private:
    std::vector<entry> entries_;
};

} // namespace macho
