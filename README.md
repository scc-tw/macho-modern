# macho-modern

A modern C++17 header-only library for parsing and editing Mach-O binary files.

Zero-copy parsing, compile-time polymorphism via traits, lazy evaluation, monadic error handling — no virtual functions, no exceptions, no external dependencies.

## Features

- **Header-only** — add `include/` to your include path, done
- **C++17, standard library only** — no platform-specific APIs, no Boost
- **Zero-copy parsing** — `byte_view` reads directly from the file buffer via `memcpy`, no intermediate allocations
- **Compile-time polymorphism** — `macho_file<macho32_traits>` / `macho_file<macho64_traits>` with zero virtual dispatch
- **No exceptions** — `result<T, E>` with monadic `map()` / `and_then()` for composable error handling
- **Lazy evaluation** — load commands, segments, sections, symbols iterated on demand, never materialized into vectors
- **Pipe syntax** — `file.segments() | filter(...) | transform(...)` in C++17
- **Overflow-safe** — all offset arithmetic through `checked_add` / `checked_mul`, safe against malicious inputs
- **Read/write split** — `macho_file<T>` for zero-copy reading, `macho_editor<T>` for mutation and serialization
- **Fat/universal binary** support — detect and extract architectures from fat binaries

### Supported Formats

| Format | Traits | Description |
|--------|--------|-------------|
| Mach-O 32 | `macho32_traits` | 32-bit (ARM, x86) |
| Mach-O 64 | `macho64_traits` | 64-bit (ARM64, x86-64) |
| Fat/Universal | `fat_arch_ref` / `fat_arch_range` | Multi-architecture containers |

### Feature Coverage

| Feature | Read | Write |
|---------|------|-------|
| Mach-O header | `macho_file<T>` | `macho_editor<T>` |
| Load commands (generic) | `load_command_ref` / `load_command_range` | `add_load_command()` |
| Segments | `segment_ref<T>` / `segment_range<T>` | `segment_builder<T>` |
| Sections | `section_ref<T>` / `section_range<T>` | `section_entry<T>` |
| Symbol tables | `symbol_ref<T>` / `symbol_range<T>` | `symbol_builder<T>` |
| Relocations | `relocation_ref` / `relocation_range` | `relocation_builder` |
| Dylibs | `dylib_ref` | `dylib_builder` |
| Fat binaries | `fat_arch_ref` / `fat_arch_range` / `fat_find_arch()` | — |
| String tables | `string_table_view` | `string_table_builder` |
| LC_UUID | `read_as<uuid_command>()` | `build_uuid_command()` |
| LC_BUILD_VERSION | `read_as<build_version_command>()` | `build_build_version_command()` |
| LC_VERSION_MIN_* | `read_as<version_min_command>()` | `build_version_min_command()` |
| LC_SOURCE_VERSION | `read_as<source_version_command>()` | `build_source_version_command()` |
| LC_MAIN | `read_as<entry_point_command>()` | `build_main_command()` |
| LC_RPATH | `read_as<rpath_command>()` | `build_rpath_command()` |
| LC_LOAD_DYLINKER | `read_as<dylinker_command>()` | `build_dylinker_command()` |
| LC_CODE_SIGNATURE | `read_as<linkedit_data_command>()` | `build_linkedit_data_command()` |
| LC_FUNCTION_STARTS | `read_as<linkedit_data_command>()` | `build_linkedit_data_command()` |
| LC_DATA_IN_CODE | `read_as<linkedit_data_command>()` | `build_linkedit_data_command()` |
| LC_ENCRYPTION_INFO* | `read_as<encryption_info_command*>()` | `build_encryption_info_command*()` |
| Dump/formatting | `str_filetype()`, `str_cputype()`, etc. | — |

## Requirements

- C++17 compiler (GCC 7+, Clang 5+, MSVC 2017+)
- CMake 3.20+
- Google Test (for tests only — auto-fetched or system-installed)

## Getting Started

### Option 1: Add as a subdirectory

```cmake
add_subdirectory(macho-modern)
target_link_libraries(your_target PRIVATE macho::macho-modern)
```

### Option 2: CMake FetchContent

```cmake
include(FetchContent)
FetchContent_Declare(
    macho-modern
    GIT_REPOSITORY https://github.com/scc-tw/macho-modern.git
    GIT_TAG        v1.0.0
)
FetchContent_MakeAvailable(macho-modern)
target_link_libraries(your_target PRIVATE macho::macho-modern)
```

### Option 3: Copy the headers

Copy `include/macho/` into your project and add the parent directory to your include path.

## Building Tests & Examples

```bash
cmake -B build
cmake --build build
ctest --test-dir build
```

If Google Test is not installed system-wide:

```bash
cmake -B build -DMACHO_FETCH_GTEST=ON
cmake --build build
```

| Option | Default | Description |
|--------|---------|-------------|
| `MACHO_BUILD_TESTS` | `ON` | Build test suite |
| `MACHO_BUILD_EXAMPLES` | `ON` | Build example programs |
| `MACHO_FETCH_GTEST` | `OFF` | Auto-download Google Test if not found |

## Usage

### Parse a Mach-O file

```cpp
#include <macho/macho.hpp>
#include <fstream>
#include <iostream>
#include <vector>

std::vector<char> read_file(const char* path) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) return {};
    auto size = f.tellg();
    f.seekg(0);
    std::vector<char> buf(static_cast<std::size_t>(size));
    f.read(buf.data(), size);
    return buf;
}

int main() {
    auto buf = read_file("/usr/bin/ls");
    macho::byte_view view{buf.data(), buf.size()};

    auto file = macho::macho_file<macho::macho64_traits>::from_view(view);
    if (!file) {
        std::cerr << macho::to_string(file.error()) << "\n";
        return 1;
    }

    std::cout << "CPU: " << macho::str_cputype(file->cputype()) << "\n";
    std::cout << "Type: " << macho::str_filetype(file->filetype()) << "\n";

    for (auto seg : file->segments()) {
        std::cout << seg.name() << "  vmaddr=0x" << std::hex << seg.vmaddr()
                  << "  nsects=" << std::dec << seg.nsects() << "\n";
        for (auto sec : file->sections(seg)) {
            std::cout << "  " << sec.sectname() << "  size=" << sec.size() << "\n";
        }
    }
}
```

### Auto-detect architecture

```cpp
auto file = macho::auto_load(view);  // returns result<variant<macho32, macho64>>
if (!file) { /* handle error */ }

std::visit([](auto& f) {
    for (auto seg : f.segments())
        std::cout << seg.name() << "\n";
}, *file);
```

### Filter and transform with pipes

```cpp
auto text_sections = file->segments()
    | macho::filter([](auto s) { return s.is_text(); })
    | macho::transform([](auto s) { return s.name(); });

for (auto name : text_sections)
    std::cout << name << "\n";
```

### Read symbols

```cpp
auto [sym_range, strtab] = file->symbols();
for (auto sym : sym_range) {
    if (sym.name().empty()) continue;
    std::cout << sym.name() << "  value=0x" << std::hex << sym.value()
              << (sym.is_external() ? "  EXTERNAL" : "") << "\n";
}
```

### Read dylib dependencies

```cpp
for (auto lc : file->load_commands()) {
    if (!lc.is_dylib()) continue;
    macho::dylib_ref dlib{lc};
    std::cout << dlib.name() << "  version=" << dlib.current_version_string() << "\n";
}
```

### Read any load command by type

```cpp
for (auto lc : file->load_commands()) {
    if (lc.is_uuid()) {
        auto cmd = lc.read_as<macho::uuid_command>();
        // use cmd->uuid[16]
    }
    if (lc.is_build_version()) {
        auto cmd = lc.read_as<macho::build_version_command>();
        std::cout << "Platform: " << macho::str_platform(cmd->platform) << "\n";
    }
}
```

### Read fat/universal binaries

```cpp
auto arch = macho::detect_macho_arch(view);
if (arch && (*arch == macho::detected_arch::fat_native ||
             *arch == macho::detected_arch::fat_swapped)) {
    // Extract the x86_64 slice
    auto slice = macho::fat_find_arch(view, macho::CPU_TYPE_X86_64,
                                       macho::CPU_SUBTYPE_X86_64_ALL);
    if (slice) {
        auto file = macho::macho_file<macho::macho64_traits>::from_view(*slice);
        // use file...
    }
}
```

### Create a Mach-O object file

```cpp
macho::macho_editor<macho::macho64_traits> ed;
ed.create(macho::CPU_TYPE_X86_64, macho::CPU_SUBTYPE_X86_64_ALL, macho::MH_OBJECT);

// __TEXT segment with __text section
auto& text_seg = ed.add_segment("__TEXT");
text_seg.set_vmaddr(0);
text_seg.set_maxprot(macho::VM_PROT_READ | macho::VM_PROT_EXECUTE);
text_seg.set_initprot(macho::VM_PROT_READ | macho::VM_PROT_EXECUTE);

unsigned char code[] = { 0x55, 0x48, 0x89, 0xe5, 0x5d, 0xc3 };
auto& text_sec = text_seg.add_section("__text");
text_sec.set_flags(macho::S_REGULAR | macho::S_ATTR_PURE_INSTRUCTIONS);
text_sec.set_data(reinterpret_cast<const char*>(code), sizeof(code));
text_sec.set_align(4);

auto result = ed.save();
// write result->data() to file
```

### Build common load commands

```cpp
macho::endian_convertor conv(macho::byte_order::little);

// UUID
uint8_t uuid[16] = { /* ... */ };
auto uuid_lc = macho::build_uuid_command(uuid, conv);

// Build version (macOS 13.0, SDK 14.0, with tools)
std::vector<macho::build_tool_version> tools = {
    {macho::TOOL_CLANG, 0x0E000000}, {macho::TOOL_LD, 0x03000000}
};
auto bv_lc = macho::build_build_version_command(
    macho::PLATFORM_MACOS, 0x000D0000, 0x000E0000, tools, conv);

// Rpath
auto rpath_lc = macho::build_rpath_command("/usr/local/lib", conv);

// Dynamic linker
auto dylinker_lc = macho::build_dylinker_command(
    macho::LC_LOAD_DYLINKER, "/usr/lib/dyld", conv);

// Entry point
auto main_lc = macho::build_main_command(0x1000, 0, conv);

// Code signature reference
auto codesig_lc = macho::build_linkedit_data_command(
    macho::LC_CODE_SIGNATURE, 0x4000, 0x200, conv);

// Inject into editor
ed.add_load_command(uuid_lc);
ed.add_load_command(bv_lc);
ed.add_load_command(rpath_lc);
```

### Zero-copy from mmap

```cpp
void* mapped = mmap(nullptr, file_size, PROT_READ, MAP_PRIVATE, fd, 0);
macho::byte_view data(mapped, file_size);
auto file = macho::macho_file<macho::macho64_traits>::from_view(data);
// All parsing reads directly from the mapped pages — zero allocations
```

## Architecture

```
macho.hpp                          <- single-include entry point
|
+-- core/
|   +-- error.hpp                  <- error_code enum + to_string()
|   +-- result.hpp                 <- result<T,E> with map/and_then
|   +-- safe_math.hpp              <- checked_add/mul, align_to
|   +-- endian.hpp                 <- byte_swap, endian_convertor
|   +-- byte_view.hpp              <- non-owning byte span, memcpy reads
|   +-- lazy.hpp                   <- filter | transform | take_while
|   +-- hash.hpp                   <- elf_hash, elf_gnu_hash
|
+-- platform/
|   +-- schema.hpp                 <- packed Mach-O binary structs + constants
|   +-- traits.hpp                 <- macho32_traits / macho64_traits
|
+-- views/                         (read-only, lazy, zero-copy)
|   +-- string_table.hpp           <- NUL-terminated string lookup
|   +-- load_command_view.hpp      <- load_command_ref + load_command_range
|   +-- segment_view.hpp           <- segment_ref + segment_range
|   +-- section_view.hpp           <- section_ref + section_range
|   +-- symbol_view.hpp            <- symbol_ref + symbol_range
|   +-- dylib_view.hpp             <- dylib_ref (from load command)
|   +-- relocation_view.hpp        <- relocation_ref + relocation_range
|   +-- fat_view.hpp               <- fat_arch_ref + fat_find_arch
|   +-- dump.hpp                   <- formatting/string utilities
|   +-- macho_file.hpp             <- macho_file<T>, auto_load(), detect_macho_arch()
|
+-- editor/                        (mutable, owned data)
    +-- macho_editor.hpp           <- create / modify / save
    +-- segment_builder.hpp        <- mutable segment with sections
    +-- section_entry.hpp          <- mutable section with data
    +-- symbol_builder.hpp         <- symbol table construction
    +-- relocation_builder.hpp     <- relocation table construction
    +-- dylib_builder.hpp          <- dylib load command construction
    +-- load_command_builder.hpp   <- UUID, build_version, rpath, dylinker,
    |                                 main, version_min, source_version,
    |                                 linkedit_data, encryption_info
    +-- string_table_builder.hpp   <- string table with deduplication
    +-- layout.hpp                 <- file offset computation
```

### Design Choices

| Concern | Approach |
|---------|----------|
| Polymorphism | Traits templates, `if constexpr`, zero vtables |
| Memory (read) | `byte_view` — zero-copy, reads via `memcpy` |
| Memory (write) | `macho_editor` owns all data via `std::vector` |
| Errors | `result<T, error_code>` — no exceptions, 33 distinct codes |
| Alignment | `std::memcpy` everywhere — no `reinterpret_cast` on structs, no UB |
| Overflow | `checked_add` / `checked_mul` on all offset arithmetic |
| Iteration | Lazy ranges with pipe syntax, never allocates |
| String access | `std::string_view` into file buffer (read path) |
| Endianness | Runtime `endian_convertor` (Mach-O can be either endianness) |
| Fat binaries | `fat_find_arch()` extracts architecture slices by CPU type |

## Examples

Two example programs are included in `examples/`:

| Program | Description |
|---------|-------------|
| `machodump` | Dump Mach-O headers, load commands, segments, and sections |
| `write_obj` | Create a minimal Mach-O object file |

```bash
./build/examples/machodump /usr/bin/ls      # on macOS
./build/examples/write_obj
```

## Tests

4 test suites covering core, platform, views, and editor:

| Suite | Covers |
|-------|--------|
| `core_test` | result, byte_view, safe_math, endian, lazy ranges |
| `platform_test` | struct sizes, magic numbers, relocation packing, traits, constants |
| `view_test` | load commands, segments, sections, auto_load, detect, pipes |
| `editor_test` | create/save roundtrip (32/64-bit), all builders, load command builders |

## License

MIT License. See [LICENSE](LICENSE) for details.
