#include <gtest/gtest.h>
#include <macho/core/error.hpp>
#include <macho/core/result.hpp>
#include <macho/core/safe_math.hpp>
#include <macho/core/byte_view.hpp>
#include <macho/core/endian.hpp>
#include <macho/core/lazy.hpp>

#include <vector>

using namespace macho;

TEST(ErrorTest, ToStringCoversAllCodes) {
    EXPECT_EQ(to_string(error_code::success), "success");
    EXPECT_EQ(to_string(error_code::out_of_bounds), "access out of bounds");
    EXPECT_EQ(to_string(error_code::invalid_magic), "invalid Mach-O magic number");
    EXPECT_EQ(to_string(error_code::overflow), "integer overflow");
    EXPECT_EQ(to_string(error_code::fat_invalid_magic), "invalid fat/universal magic");
}

TEST(ResultTest, ValueConstruction) {
    result<int> r(42);
    EXPECT_TRUE(r.has_value());
    EXPECT_EQ(*r, 42);
}

TEST(ResultTest, ErrorConstruction) {
    result<int> r(error_code::overflow);
    EXPECT_FALSE(r.has_value());
    EXPECT_EQ(r.error(), error_code::overflow);
}

TEST(ResultTest, Map) {
    result<int> r(5);
    auto doubled = r.map([](int v) { return v * 2; });
    EXPECT_TRUE(doubled.has_value());
    EXPECT_EQ(*doubled, 10);
}

TEST(ResultTest, ValueOr) {
    result<int> ok(42);
    result<int> err(error_code::overflow);
    EXPECT_EQ(ok.value_or(0), 42);
    EXPECT_EQ(err.value_or(0), 0);
}

TEST(SafeMathTest, CheckedAdd) {
    auto r = checked_add<uint32_t>(10, 20);
    ASSERT_TRUE(r);
    EXPECT_EQ(*r, 30u);
    EXPECT_FALSE(checked_add<uint32_t>(UINT32_MAX, 1).has_value());
}

TEST(SafeMathTest, CheckedMul) {
    auto r = checked_mul<uint32_t>(100, 200);
    ASSERT_TRUE(r);
    EXPECT_EQ(*r, 20000u);
}

TEST(SafeMathTest, AlignTo) {
    EXPECT_EQ(align_to<uint32_t>(0, 4), 0u);
    EXPECT_EQ(align_to<uint32_t>(1, 4), 4u);
    EXPECT_EQ(align_to<uint32_t>(4, 4), 4u);
    EXPECT_EQ(align_to<uint32_t>(7, 0), 7u);
}

TEST(ByteViewTest, Read) {
    uint32_t val = 0x12345678;
    byte_view bv{&val, sizeof(val)};
    auto r = bv.read<uint32_t>(0);
    ASSERT_TRUE(r);
    EXPECT_EQ(*r, 0x12345678u);
}

TEST(ByteViewTest, OutOfBounds) {
    uint32_t val = 0;
    byte_view bv{&val, sizeof(val)};
    EXPECT_FALSE(bv.read<uint32_t>(1).has_value());
}

TEST(ByteViewTest, ReadCstring) {
    char data[] = "foo\0bar";
    byte_view bv{data, 7};
    EXPECT_EQ(bv.read_cstring(0), "foo");
    EXPECT_EQ(bv.read_cstring(4), "bar");
}

TEST(EndianTest, ByteSwap) {
    EXPECT_EQ(byte_swap(uint32_t(0x12345678)), uint32_t(0x78563412));
}

TEST(EndianTest, Convertor) {
    endian_convertor conv(native_byte_order);
    EXPECT_FALSE(conv.needs_swap());
    EXPECT_EQ(conv(uint32_t(42)), 42u);
}

TEST(LazyTest, FilterTransformPipe) {
    std::vector<int> v = {1, 2, 3, 4, 5};
    std::vector<int> out;
    for (auto x : v | filter([](int i) { return i > 2; })
                    | transform([](int i) { return i * 100; }))
        out.push_back(x);
    EXPECT_EQ(out, (std::vector<int>{300, 400, 500}));
}

TEST(LazyTest, FindFirst) {
    std::vector<int> v = {10, 20, 30};
    auto found = find_first(v, [](int i) { return i > 15; });
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(*found, 20);
}
