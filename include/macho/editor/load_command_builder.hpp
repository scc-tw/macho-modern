#pragma once

/// Builders for common Mach-O load commands.
/// Each build function returns a complete serialized load command blob.

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <macho/core/endian.hpp>
#include <macho/core/safe_math.hpp>
#include <macho/platform/schema.hpp>

namespace macho {

/// Build a LC_UUID command.
[[nodiscard]] inline std::vector<char> build_uuid_command(
        const uint8_t uuid[16], const endian_convertor& conv) {
    uuid_command cmd{};
    cmd.cmd     = conv(LC_UUID);
    cmd.cmdsize = conv(static_cast<uint32_t>(sizeof(uuid_command)));
    std::memcpy(cmd.uuid, uuid, 16);

    std::vector<char> out(sizeof(uuid_command));
    std::memcpy(out.data(), &cmd, sizeof(uuid_command));
    return out;
}

/// Build a LC_BUILD_VERSION command with optional tool entries.
[[nodiscard]] inline std::vector<char> build_build_version_command(
        uint32_t platform, uint32_t minos, uint32_t sdk,
        const std::vector<build_tool_version>& tools,
        const endian_convertor& conv) {
    auto ntools = static_cast<uint32_t>(tools.size());
    auto cmdsize = static_cast<uint32_t>(
        sizeof(build_version_command) + ntools * sizeof(build_tool_version));

    build_version_command cmd{};
    cmd.cmd      = conv(LC_BUILD_VERSION);
    cmd.cmdsize  = conv(cmdsize);
    cmd.platform = conv(platform);
    cmd.minos    = conv(minos);
    cmd.sdk      = conv(sdk);
    cmd.ntools   = conv(ntools);

    std::vector<char> out(cmdsize);
    std::memcpy(out.data(), &cmd, sizeof(build_version_command));

    for (std::size_t i = 0; i < tools.size(); ++i) {
        build_tool_version tv{};
        tv.tool    = conv(tools[i].tool);
        tv.version = conv(tools[i].version);
        std::memcpy(out.data() + sizeof(build_version_command) + i * sizeof(build_tool_version),
                     &tv, sizeof(build_tool_version));
    }
    return out;
}

/// Build a LC_VERSION_MIN_* command.
[[nodiscard]] inline std::vector<char> build_version_min_command(
        uint32_t lc_type, uint32_t version, uint32_t sdk,
        const endian_convertor& conv) {
    version_min_command cmd{};
    cmd.cmd     = conv(lc_type);
    cmd.cmdsize = conv(static_cast<uint32_t>(sizeof(version_min_command)));
    cmd.version = conv(version);
    cmd.sdk     = conv(sdk);

    std::vector<char> out(sizeof(version_min_command));
    std::memcpy(out.data(), &cmd, sizeof(version_min_command));
    return out;
}

/// Build a LC_SOURCE_VERSION command.
[[nodiscard]] inline std::vector<char> build_source_version_command(
        uint64_t version, const endian_convertor& conv) {
    source_version_command cmd{};
    cmd.cmd     = conv(LC_SOURCE_VERSION);
    cmd.cmdsize = conv(static_cast<uint32_t>(sizeof(source_version_command)));
    cmd.version = conv(version);

    std::vector<char> out(sizeof(source_version_command));
    std::memcpy(out.data(), &cmd, sizeof(source_version_command));
    return out;
}

/// Build a LC_RPATH command.
[[nodiscard]] inline std::vector<char> build_rpath_command(
        const std::string& path, const endian_convertor& conv) {
    auto name_off = static_cast<uint32_t>(sizeof(rpath_command));
    auto total = align_to(
        static_cast<uint32_t>(name_off + path.size() + 1),
        static_cast<uint32_t>(sizeof(uint32_t)));  // 4-byte align

    rpath_command cmd{};
    cmd.cmd         = conv(LC_RPATH);
    cmd.cmdsize     = conv(total);
    cmd.path_offset = conv(name_off);

    std::vector<char> out(total, '\0');
    std::memcpy(out.data(), &cmd, sizeof(rpath_command));
    std::memcpy(out.data() + name_off, path.c_str(), path.size() + 1);
    return out;
}

/// Build a LC_LOAD_DYLINKER or LC_ID_DYLINKER command.
[[nodiscard]] inline std::vector<char> build_dylinker_command(
        uint32_t lc_type, const std::string& name,
        const endian_convertor& conv) {
    auto name_off = static_cast<uint32_t>(sizeof(dylinker_command));
    auto total = align_to(
        static_cast<uint32_t>(name_off + name.size() + 1),
        static_cast<uint32_t>(sizeof(uint32_t)));

    dylinker_command cmd{};
    cmd.cmd         = conv(lc_type);
    cmd.cmdsize     = conv(total);
    cmd.name_offset = conv(name_off);

    std::vector<char> out(total, '\0');
    std::memcpy(out.data(), &cmd, sizeof(dylinker_command));
    std::memcpy(out.data() + name_off, name.c_str(), name.size() + 1);
    return out;
}

/// Build a LC_MAIN (entry_point_command).
[[nodiscard]] inline std::vector<char> build_main_command(
        uint64_t entryoff, uint64_t stacksize,
        const endian_convertor& conv) {
    entry_point_command cmd{};
    cmd.cmd       = conv(static_cast<uint32_t>(LC_MAIN));
    cmd.cmdsize   = conv(static_cast<uint32_t>(sizeof(entry_point_command)));
    cmd.entryoff  = conv(entryoff);
    cmd.stacksize = conv(stacksize);

    std::vector<char> out(sizeof(entry_point_command));
    std::memcpy(out.data(), &cmd, sizeof(entry_point_command));
    return out;
}

/// Build a linkedit data command (LC_CODE_SIGNATURE, LC_FUNCTION_STARTS,
/// LC_DATA_IN_CODE, LC_SEGMENT_SPLIT_INFO, etc.).
[[nodiscard]] inline std::vector<char> build_linkedit_data_command(
        uint32_t lc_type, uint32_t dataoff, uint32_t datasize,
        const endian_convertor& conv) {
    linkedit_data_command cmd{};
    cmd.cmd      = conv(lc_type);
    cmd.cmdsize  = conv(static_cast<uint32_t>(sizeof(linkedit_data_command)));
    cmd.dataoff  = conv(dataoff);
    cmd.datasize = conv(datasize);

    std::vector<char> out(sizeof(linkedit_data_command));
    std::memcpy(out.data(), &cmd, sizeof(linkedit_data_command));
    return out;
}

/// Build a LC_ENCRYPTION_INFO_64 command.
[[nodiscard]] inline std::vector<char> build_encryption_info_command_64(
        uint32_t cryptoff, uint32_t cryptsize, uint32_t cryptid,
        const endian_convertor& conv) {
    encryption_info_command_64 cmd{};
    cmd.cmd       = conv(LC_ENCRYPTION_INFO_64);
    cmd.cmdsize   = conv(static_cast<uint32_t>(sizeof(encryption_info_command_64)));
    cmd.cryptoff  = conv(cryptoff);
    cmd.cryptsize = conv(cryptsize);
    cmd.cryptid   = conv(cryptid);
    cmd.pad       = 0;

    std::vector<char> out(sizeof(encryption_info_command_64));
    std::memcpy(out.data(), &cmd, sizeof(encryption_info_command_64));
    return out;
}

/// Build a LC_ENCRYPTION_INFO command (32-bit).
[[nodiscard]] inline std::vector<char> build_encryption_info_command(
        uint32_t cryptoff, uint32_t cryptsize, uint32_t cryptid,
        const endian_convertor& conv) {
    encryption_info_command cmd{};
    cmd.cmd       = conv(LC_ENCRYPTION_INFO);
    cmd.cmdsize   = conv(static_cast<uint32_t>(sizeof(encryption_info_command)));
    cmd.cryptoff  = conv(cryptoff);
    cmd.cryptsize = conv(cryptsize);
    cmd.cryptid   = conv(cryptid);

    std::vector<char> out(sizeof(encryption_info_command));
    std::memcpy(out.data(), &cmd, sizeof(encryption_info_command));
    return out;
}

} // namespace macho
