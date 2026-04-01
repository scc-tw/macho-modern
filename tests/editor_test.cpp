#include <gtest/gtest.h>
#include <macho/macho.hpp>

#include <cstring>
#include <string>

using namespace macho;

TEST(EditorTest, CreateAndSaveEmpty) {
    macho_editor<macho64_traits> ed;
    ed.create(CPU_TYPE_X86_64, CPU_SUBTYPE_X86_64_ALL, MH_OBJECT);

    auto result = ed.save();
    ASSERT_TRUE(result.has_value());
    EXPECT_GT(result->size(), sizeof(mach_header_64));

    byte_view view{result->data(), result->size()};
    auto file = macho_file<macho64_traits>::from_view(view);
    ASSERT_TRUE(file.has_value());
    EXPECT_EQ(file->filetype(), MH_OBJECT);
    EXPECT_EQ(file->cputype(), CPU_TYPE_X86_64);
}

TEST(EditorTest, AddSegmentAndSection) {
    macho_editor<macho64_traits> ed;
    ed.create(CPU_TYPE_X86_64, CPU_SUBTYPE_X86_64_ALL, MH_EXECUTE);

    auto& seg = ed.add_segment("__TEXT");
    seg.set_vmaddr(0x100000000);
    seg.set_maxprot(VM_PROT_READ | VM_PROT_EXECUTE);
    seg.set_initprot(VM_PROT_READ | VM_PROT_EXECUTE);

    unsigned char code[] = { 0x55, 0x48, 0x89, 0xe5, 0xc3 };
    auto& sec = seg.add_section("__text");
    sec.set_flags(S_REGULAR | S_ATTR_PURE_INSTRUCTIONS);
    sec.set_data(reinterpret_cast<const char*>(code), sizeof(code));
    sec.set_align(4);

    auto result = ed.save();
    ASSERT_TRUE(result.has_value());

    byte_view view{result->data(), result->size()};
    auto file = macho_file<macho64_traits>::from_view(view);
    ASSERT_TRUE(file.has_value());

    auto text_seg = file->find_segment("__TEXT");
    ASSERT_TRUE(text_seg.has_value());
    EXPECT_GT(text_seg->nsects(), 0u);
}

TEST(EditorTest, Roundtrip32Bit) {
    macho_editor<macho32_traits> ed;
    ed.create(CPU_TYPE_ARM, CPU_SUBTYPE_ARM_V7, MH_OBJECT);

    auto& seg = ed.add_segment("__DATA");
    seg.set_maxprot(VM_PROT_READ | VM_PROT_WRITE);

    const char data[] = "hello world";
    auto& sec = seg.add_section("__data");
    sec.set_data(data, sizeof(data));
    sec.set_align(2);

    auto result = ed.save();
    ASSERT_TRUE(result.has_value());

    byte_view view{result->data(), result->size()};
    auto file = macho_file<macho32_traits>::from_view(view);
    ASSERT_TRUE(file.has_value());
    EXPECT_EQ(file->cputype(), CPU_TYPE_ARM);
    EXPECT_EQ(file->filetype(), MH_OBJECT);
}

TEST(EditorTest, DylibBuilder) {
    dylib_builder db;
    db.add("/usr/lib/libSystem.B.dylib", 0x010000, 0x010000);
    db.add("/usr/lib/libstdc++.dylib", 0x010000, 0x010000);
    EXPECT_EQ(db.count(), 2u);
    EXPECT_GT(db.total_size(), 0u);

    endian_convertor conv(byte_order::little);
    auto cmds = db.build(conv);
    EXPECT_EQ(cmds.size(), 2u);
    for (const auto& cmd : cmds) {
        EXPECT_GT(cmd.size(), sizeof(dylib_command));
    }
}

TEST(EditorTest, RelocationBuilder) {
    relocation_builder rb;
    rb.add(0x10, 5, true, 2, true, X86_64_RELOC_BRANCH);
    rb.add(0x20, 10, false, 3, true, X86_64_RELOC_UNSIGNED);
    EXPECT_EQ(rb.count(), 2u);

    endian_convertor conv(byte_order::little);
    auto data = rb.build(conv);
    EXPECT_EQ(data.size(), 2u * sizeof(relocation_info));
}

TEST(EditorTest, SymbolBuilder) {
    string_table_builder strtab;
    symbol_builder<macho64_traits> syms;

    (void)syms.add("_main", 0x1000, N_SECT | N_EXT, 1, 0);
    (void)syms.add("_helper", 0x2000, N_SECT, 1, 0);
    EXPECT_EQ(syms.count(), 2u);

    endian_convertor conv(byte_order::little);
    auto data = syms.build(strtab, conv);
    EXPECT_EQ(data.size(), 2u * sizeof(nlist_64));
}

TEST(EditorTest, StringTableBuilderDedup) {
    string_table_builder stb;
    auto idx1 = stb.add("hello");
    auto idx2 = stb.add("world");
    auto idx3 = stb.add("hello");

    EXPECT_EQ(idx1, idx3);
    EXPECT_NE(idx1, idx2);
    EXPECT_EQ(stb.add(""), 0u);
}

TEST(EditorTest, MultipleSegments) {
    macho_editor<macho64_traits> ed;
    ed.create(CPU_TYPE_X86_64, CPU_SUBTYPE_X86_64_ALL, MH_EXECUTE);

    auto& text = ed.add_segment("__TEXT");
    text.set_vmaddr(0x100000000);
    text.set_maxprot(VM_PROT_READ | VM_PROT_EXECUTE);
    auto& code_sec = text.add_section("__text");
    unsigned char code[] = { 0xc3 };
    code_sec.set_data(reinterpret_cast<const char*>(code), sizeof(code));

    auto& data = ed.add_segment("__DATA");
    data.set_vmaddr(0x100001000);
    data.set_maxprot(VM_PROT_READ | VM_PROT_WRITE);
    auto& data_sec = data.add_section("__data");
    const char msg[] = "test";
    data_sec.set_data(msg, sizeof(msg));

    auto result = ed.save();
    ASSERT_TRUE(result.has_value());

    byte_view view{result->data(), result->size()};
    auto file = macho_file<macho64_traits>::from_view(view);
    ASSERT_TRUE(file.has_value());

    std::size_t seg_count = 0;
    for (auto seg : file->segments()) {
        (void)seg;
        ++seg_count;
    }
    EXPECT_GE(seg_count, 2u);
}

// ================================================================
//  Load command builder tests
// ================================================================

TEST(EditorTest, BuildUuidCommand) {
    uint8_t uuid[16] = {0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,
                         0x09,0x0A,0x0B,0x0C,0x0D,0x0E,0x0F,0x10};
    endian_convertor conv(byte_order::little);
    auto data = build_uuid_command(uuid, conv);
    EXPECT_EQ(data.size(), sizeof(uuid_command));

    byte_view bv{data.data(), data.size()};
    auto cmd = bv.read<uuid_command>(0);
    ASSERT_TRUE(cmd.has_value());
    EXPECT_EQ(conv(cmd->cmd), LC_UUID);
    EXPECT_EQ(cmd->uuid[0], 0x01);
    EXPECT_EQ(cmd->uuid[15], 0x10);
}

TEST(EditorTest, BuildBuildVersionCommand) {
    std::vector<build_tool_version> tools = {{TOOL_CLANG, 0x0E000000}, {TOOL_LD, 0x03000000}};
    endian_convertor conv(byte_order::little);
    auto data = build_build_version_command(PLATFORM_MACOS, 0x000D0000, 0x000E0000, tools, conv);

    EXPECT_EQ(data.size(), sizeof(build_version_command) + 2 * sizeof(build_tool_version));

    byte_view bv{data.data(), data.size()};
    auto cmd = bv.read<build_version_command>(0);
    ASSERT_TRUE(cmd.has_value());
    EXPECT_EQ(conv(cmd->cmd), LC_BUILD_VERSION);
    EXPECT_EQ(conv(cmd->platform), PLATFORM_MACOS);
    EXPECT_EQ(conv(cmd->ntools), 2u);
}

TEST(EditorTest, BuildRpathCommand) {
    endian_convertor conv(byte_order::little);
    auto data = build_rpath_command("/usr/local/lib", conv);
    EXPECT_GT(data.size(), sizeof(rpath_command));
    EXPECT_EQ(data.size() % 4, 0u);  // 4-byte aligned

    byte_view bv{data.data(), data.size()};
    auto cmd = bv.read<rpath_command>(0);
    ASSERT_TRUE(cmd.has_value());
    EXPECT_EQ(conv(cmd->cmd), static_cast<uint32_t>(LC_RPATH));
    auto path = bv.read_cstring(conv(cmd->path_offset));
    EXPECT_EQ(path, "/usr/local/lib");
}

TEST(EditorTest, BuildDylinkerCommand) {
    endian_convertor conv(byte_order::little);
    auto data = build_dylinker_command(LC_LOAD_DYLINKER, "/usr/lib/dyld", conv);
    EXPECT_GT(data.size(), sizeof(dylinker_command));

    byte_view bv{data.data(), data.size()};
    auto cmd = bv.read<dylinker_command>(0);
    ASSERT_TRUE(cmd.has_value());
    EXPECT_EQ(conv(cmd->cmd), LC_LOAD_DYLINKER);
    auto name = bv.read_cstring(conv(cmd->name_offset));
    EXPECT_EQ(name, "/usr/lib/dyld");
}

TEST(EditorTest, BuildMainCommand) {
    endian_convertor conv(byte_order::little);
    auto data = build_main_command(0x1000, 0x100000, conv);
    EXPECT_EQ(data.size(), sizeof(entry_point_command));

    byte_view bv{data.data(), data.size()};
    auto cmd = bv.read<entry_point_command>(0);
    ASSERT_TRUE(cmd.has_value());
    EXPECT_EQ(conv(cmd->cmd), static_cast<uint32_t>(LC_MAIN));
    EXPECT_EQ(conv(cmd->entryoff), 0x1000u);
    EXPECT_EQ(conv(cmd->stacksize), 0x100000u);
}

TEST(EditorTest, BuildVersionMinCommand) {
    endian_convertor conv(byte_order::little);
    auto data = build_version_min_command(LC_VERSION_MIN_MACOSX, 0x000A0F00, 0x000B0000, conv);
    EXPECT_EQ(data.size(), sizeof(version_min_command));

    byte_view bv{data.data(), data.size()};
    auto cmd = bv.read<version_min_command>(0);
    ASSERT_TRUE(cmd.has_value());
    EXPECT_EQ(conv(cmd->cmd), LC_VERSION_MIN_MACOSX);
}

TEST(EditorTest, BuildSourceVersionCommand) {
    endian_convertor conv(byte_order::little);
    auto data = build_source_version_command(0x0001000200030004ULL, conv);
    EXPECT_EQ(data.size(), sizeof(source_version_command));
}

TEST(EditorTest, BuildLinkeditDataCommand) {
    endian_convertor conv(byte_order::little);
    auto data = build_linkedit_data_command(LC_CODE_SIGNATURE, 0x4000, 0x200, conv);
    EXPECT_EQ(data.size(), sizeof(linkedit_data_command));

    byte_view bv{data.data(), data.size()};
    auto cmd = bv.read<linkedit_data_command>(0);
    ASSERT_TRUE(cmd.has_value());
    EXPECT_EQ(conv(cmd->cmd), LC_CODE_SIGNATURE);
    EXPECT_EQ(conv(cmd->dataoff), 0x4000u);
    EXPECT_EQ(conv(cmd->datasize), 0x200u);
}

TEST(EditorTest, BuildEncryptionInfoCommand) {
    endian_convertor conv(byte_order::little);
    auto data = build_encryption_info_command_64(0x1000, 0x2000, 1, conv);
    EXPECT_EQ(data.size(), sizeof(encryption_info_command_64));
}

TEST(EditorTest, LoadCommandReadAs) {
    // Build a UUID command, then use read_as<> to read it back
    uint8_t uuid[16] = {};
    uuid[0] = 0xAB;
    endian_convertor conv(byte_order::little);
    auto data = build_uuid_command(uuid, conv);

    byte_view bv{data.data(), data.size()};
    load_command_ref lc{bv, 0, &conv};
    EXPECT_TRUE(lc.is_uuid());

    auto cmd = lc.read_as<uuid_command>();
    ASSERT_TRUE(cmd.has_value());
    EXPECT_EQ(cmd->uuid[0], 0xAB);
}
