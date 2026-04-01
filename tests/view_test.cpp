#include <gtest/gtest.h>
#include <macho/macho.hpp>

#include <string>
#include <vector>

using namespace macho;

// Helper: build a minimal valid Mach-O 64 LE file in memory
static std::vector<char> build_minimal_macho64() {
    macho_editor<macho64_traits> ed;
    ed.create(CPU_TYPE_X86_64, CPU_SUBTYPE_X86_64_ALL, MH_EXECUTE);
    ed.set_flags(MH_PIE);

    auto& text_seg = ed.add_segment("__TEXT");
    text_seg.set_vmaddr(0x100000000);
    text_seg.set_maxprot(VM_PROT_READ | VM_PROT_EXECUTE);
    text_seg.set_initprot(VM_PROT_READ | VM_PROT_EXECUTE);

    unsigned char code[] = { 0x55, 0x48, 0x89, 0xe5, 0xc3 };
    auto& text_sec = text_seg.add_section("__text");
    text_sec.set_flags(S_REGULAR | S_ATTR_PURE_INSTRUCTIONS | S_ATTR_SOME_INSTRUCTIONS);
    text_sec.set_data(reinterpret_cast<const char*>(code), sizeof(code));
    text_sec.set_align(4);

    auto result = ed.save();
    if (!result) return {};
    return std::move(*result);
}

TEST(ViewTest, ParseMinimalMacho64) {
    auto buf = build_minimal_macho64();
    ASSERT_FALSE(buf.empty());

    byte_view view{buf.data(), buf.size()};
    auto file = macho_file<macho64_traits>::from_view(view);
    ASSERT_TRUE(file.has_value());

    EXPECT_EQ(file->cputype(), CPU_TYPE_X86_64);
    EXPECT_EQ(file->filetype(), MH_EXECUTE);
    EXPECT_GT(file->ncmds(), 0u);
}

TEST(ViewTest, LoadCommandIteration) {
    auto buf = build_minimal_macho64();
    ASSERT_FALSE(buf.empty());

    byte_view view{buf.data(), buf.size()};
    auto file = macho_file<macho64_traits>::from_view(view);
    ASSERT_TRUE(file.has_value());

    bool found_segment = false;
    for (auto lc : file->load_commands()) {
        if (lc.is_segment()) found_segment = true;
    }
    EXPECT_TRUE(found_segment);
}

TEST(ViewTest, SegmentIteration) {
    auto buf = build_minimal_macho64();
    ASSERT_FALSE(buf.empty());

    byte_view view{buf.data(), buf.size()};
    auto file = macho_file<macho64_traits>::from_view(view);
    ASSERT_TRUE(file.has_value());

    bool found_text = false;
    for (auto seg : file->segments()) {
        if (seg.name() == "__TEXT") {
            found_text = true;
            EXPECT_GT(seg.filesize(), 0u);
        }
    }
    EXPECT_TRUE(found_text);
}

TEST(ViewTest, SectionWithinSegment) {
    auto buf = build_minimal_macho64();
    ASSERT_FALSE(buf.empty());

    byte_view view{buf.data(), buf.size()};
    auto file = macho_file<macho64_traits>::from_view(view);
    ASSERT_TRUE(file.has_value());

    auto text_seg = file->find_segment("__TEXT");
    ASSERT_TRUE(text_seg.has_value());

    auto secs = file->sections(*text_seg);
    bool found_text_sec = false;
    for (auto sec : secs) {
        if (sec.sectname() == "__text") {
            found_text_sec = true;
            EXPECT_EQ(sec.segname(), "__TEXT");
            EXPECT_GT(sec.size(), 0u);
        }
    }
    EXPECT_TRUE(found_text_sec);
}

TEST(ViewTest, AutoLoadDetects64) {
    auto buf = build_minimal_macho64();
    ASSERT_FALSE(buf.empty());

    byte_view view{buf.data(), buf.size()};
    auto result = auto_load(view);
    ASSERT_TRUE(result.has_value());
    EXPECT_TRUE(std::holds_alternative<macho_file<macho64_traits>>(*result));
}

TEST(ViewTest, DetectArch) {
    auto buf = build_minimal_macho64();
    ASSERT_FALSE(buf.empty());

    byte_view view{buf.data(), buf.size()};
    auto arch = detect_macho_arch(view);
    ASSERT_TRUE(arch.has_value());
    EXPECT_EQ(*arch, detected_arch::macho64_native);
}

TEST(ViewTest, InvalidMagicRejected) {
    char bad[64] = {};
    byte_view view{bad, sizeof(bad)};
    auto file = macho_file<macho64_traits>::from_view(view);
    EXPECT_FALSE(file.has_value());
    EXPECT_EQ(file.error(), error_code::invalid_magic);
}

TEST(ViewTest, TooSmallRejected) {
    char tiny[4] = {};
    byte_view view{tiny, sizeof(tiny)};
    auto file = macho_file<macho64_traits>::from_view(view);
    EXPECT_FALSE(file.has_value());
}

TEST(ViewTest, SegmentFilterWithPipes) {
    auto buf = build_minimal_macho64();
    ASSERT_FALSE(buf.empty());

    byte_view view{buf.data(), buf.size()};
    auto file = macho_file<macho64_traits>::from_view(view);
    ASSERT_TRUE(file.has_value());

    std::vector<std::string> names;
    for (auto seg : file->segments()
                    | filter([](auto s) { return s.is_text(); })) {
        names.emplace_back(seg.name());
    }
    EXPECT_GE(names.size(), 1u);
}
