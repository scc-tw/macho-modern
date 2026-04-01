#pragma once

/// Mutable string table builder for writing Mach-O files.
/// Accumulates NUL-terminated strings and produces a packed byte blob.
/// Returns uint32_t offsets suitable for nlist::n_strx.

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace macho {

class string_table_builder {
    std::vector<char> data_;

public:
    string_table_builder() {
        // Mach-O string tables start with a NUL byte (index 0 = empty string)
        data_.push_back('\0');
    }

    /// Add a string, return its offset in the table.
    /// Deduplicates exact matches via linear scan.
    [[nodiscard]] uint32_t add(std::string_view str) {
        if (str.empty()) return 0;

        // Simple dedup: search for exact match
        for (std::size_t i = 1; i < data_.size(); ) {
            std::string_view existing(&data_[i]);
            if (existing == str) return static_cast<uint32_t>(i);
            i += existing.size() + 1;
        }

        auto offset = static_cast<uint32_t>(data_.size());
        data_.insert(data_.end(), str.begin(), str.end());
        data_.push_back('\0');
        return offset;
    }

    [[nodiscard]] const std::vector<char>& data() const noexcept { return data_; }
    [[nodiscard]] std::size_t size()  const noexcept { return data_.size(); }
    [[nodiscard]] bool        empty() const noexcept { return data_.size() <= 1; }

    void clear() {
        data_.clear();
        data_.push_back('\0');
    }
};

} // namespace macho
