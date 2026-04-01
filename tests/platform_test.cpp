#include <gtest/gtest.h>
#include <macho/platform/schema.hpp>
#include <macho/platform/traits.hpp>

using namespace macho;

// ── Struct size verification ────────────────────────────────────

TEST(SchemaTest, MachHeaderSize)   { EXPECT_EQ(sizeof(mach_header),    28u); }
TEST(SchemaTest, MachHeader64Size) { EXPECT_EQ(sizeof(mach_header_64), 32u); }
TEST(SchemaTest, LoadCommandSize)  { EXPECT_EQ(sizeof(load_command),    8u); }

TEST(SchemaTest, SegmentCommandSize)   { EXPECT_EQ(sizeof(segment_command),    56u); }
TEST(SchemaTest, SegmentCommand64Size) { EXPECT_EQ(sizeof(segment_command_64), 72u); }

TEST(SchemaTest, SectionSize)   { EXPECT_EQ(sizeof(section),    68u); }
TEST(SchemaTest, Section64Size) { EXPECT_EQ(sizeof(section_64), 80u); }

TEST(SchemaTest, NlistSize)   { EXPECT_EQ(sizeof(nlist),    12u); }
TEST(SchemaTest, Nlist64Size) { EXPECT_EQ(sizeof(nlist_64), 16u); }

TEST(SchemaTest, RelocationInfoSize) { EXPECT_EQ(sizeof(relocation_info), 8u); }
TEST(SchemaTest, SymtabCommandSize)  { EXPECT_EQ(sizeof(symtab_command), 24u); }
TEST(SchemaTest, DysymtabCommandSize) { EXPECT_EQ(sizeof(dysymtab_command), 80u); }
TEST(SchemaTest, DylibCommandSize)   { EXPECT_EQ(sizeof(dylib_command), 24u); }
TEST(SchemaTest, UuidCommandSize)    { EXPECT_EQ(sizeof(uuid_command), 24u); }
TEST(SchemaTest, EntryPointCommandSize) { EXPECT_EQ(sizeof(entry_point_command), 24u); }
TEST(SchemaTest, BuildVersionCommandSize) { EXPECT_EQ(sizeof(build_version_command), 24u); }

TEST(SchemaTest, FatHeaderSize)   { EXPECT_EQ(sizeof(fat_header),   8u); }
TEST(SchemaTest, FatArchSize)     { EXPECT_EQ(sizeof(fat_arch),    20u); }
TEST(SchemaTest, FatArch64Size)   { EXPECT_EQ(sizeof(fat_arch_64), 32u); }

// ── Magic constants ─────────────────────────────────────────────

TEST(SchemaTest, MagicNumbers) {
    EXPECT_EQ(MH_MAGIC,    0xFEEDFACEu);
    EXPECT_EQ(MH_MAGIC_64, 0xFEEDFACFu);
    EXPECT_EQ(MH_CIGAM,    0xCEFAEDFEu);
    EXPECT_EQ(MH_CIGAM_64, 0xCFFAEDFEu);
    EXPECT_EQ(FAT_MAGIC,   0xCAFEBABEu);
}

// ── Relocation packing ──────────────────────────────────────────

TEST(SchemaTest, RelocationPack) {
    auto packed = reloc_pack(100, true, 2, true, X86_64_RELOC_BRANCH);
    EXPECT_EQ(reloc_symbolnum(packed), 100u);
    EXPECT_TRUE(reloc_pcrel(packed));
    EXPECT_EQ(reloc_length(packed), 2u);
    EXPECT_TRUE(reloc_extern(packed));
    EXPECT_EQ(reloc_type(packed), X86_64_RELOC_BRANCH);
}

// ── Traits ──────────────────────────────────────────────────────

TEST(TraitsTest, Macho32) {
    EXPECT_EQ(macho32_traits::magic, MH_MAGIC);
    EXPECT_EQ(macho32_traits::lc_segment, LC_SEGMENT);
    EXPECT_EQ(macho32_traits::addr_size, 4u);
    EXPECT_EQ(sizeof(macho32_traits::header_type), 28u);
}

TEST(TraitsTest, Macho64) {
    EXPECT_EQ(macho64_traits::magic, MH_MAGIC_64);
    EXPECT_EQ(macho64_traits::lc_segment, LC_SEGMENT_64);
    EXPECT_EQ(macho64_traits::addr_size, 8u);
    EXPECT_EQ(sizeof(macho64_traits::header_type), 32u);
}

// ── CPU types ───────────────────────────────────────────────────

TEST(SchemaTest, CpuTypes) {
    EXPECT_EQ(CPU_TYPE_X86_64, CPU_TYPE_X86 | CPU_ARCH_ABI64);
    EXPECT_EQ(CPU_TYPE_ARM64,  CPU_TYPE_ARM | CPU_ARCH_ABI64);
}

// ── Load command types ──────────────────────────────────────────

TEST(SchemaTest, LoadCommands) {
    EXPECT_EQ(LC_SEGMENT,    0x1u);
    EXPECT_EQ(LC_SYMTAB,     0x2u);
    EXPECT_EQ(LC_DYSYMTAB,   0xBu);
    EXPECT_EQ(LC_LOAD_DYLIB, 0xCu);
    EXPECT_EQ(LC_SEGMENT_64, 0x19u);
    EXPECT_EQ(LC_UUID,       0x1Bu);
    EXPECT_EQ(LC_BUILD_VERSION, 0x32u);
    // LC_REQ_DYLD flag
    EXPECT_NE(LC_MAIN & LC_REQ_DYLD, 0u);
    EXPECT_NE(LC_RPATH & LC_REQ_DYLD, 0u);
}
