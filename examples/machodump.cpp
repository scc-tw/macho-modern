/// Example: dump Mach-O file information using macho-modern read API.

#include <macho/macho.hpp>

#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

static std::vector<char> read_file(const char* path) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) return {};
    auto size = f.tellg();
    f.seekg(0);
    std::vector<char> buf(static_cast<std::size_t>(size));
    f.read(buf.data(), size);
    return buf;
}

template <typename Traits>
static void dump(const macho::macho_file<Traits>& file) {
    std::printf("  CPU Type:    %s\n", std::string(macho::str_cputype(file.cputype())).c_str());
    std::printf("  File Type:   %s\n", std::string(macho::str_filetype(file.filetype())).c_str());
    std::printf("  Load Cmds:   %u\n", static_cast<unsigned>(file.ncmds()));
    std::printf("  Flags:       0x%08x\n", static_cast<unsigned>(file.flags()));

    std::printf("\nLoad Commands:\n");
    unsigned idx = 0;
    for (auto lc : file.load_commands()) {
        std::printf("  [%2u] %-20s size=%u\n",
                    idx++,
                    std::string(macho::str_load_command(lc.cmd())).c_str(),
                    static_cast<unsigned>(lc.cmdsize()));
    }

    std::printf("\nSegments:\n");
    for (auto seg : file.segments()) {
        std::printf("  %-16s vmaddr=0x%llx vmsize=0x%llx fileoff=0x%llx nsects=%u\n",
                    std::string(seg.name()).c_str(),
                    static_cast<unsigned long long>(seg.vmaddr()),
                    static_cast<unsigned long long>(seg.vmsize()),
                    static_cast<unsigned long long>(seg.fileoff()),
                    static_cast<unsigned>(seg.nsects()));

        for (auto sec : file.sections(seg)) {
            std::printf("    %-16s %-16s addr=0x%llx size=0x%llx\n",
                        std::string(sec.sectname()).c_str(),
                        std::string(sec.segname()).c_str(),
                        static_cast<unsigned long long>(sec.addr()),
                        static_cast<unsigned long long>(sec.size()));
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::fprintf(stderr, "Usage: %s <mach-o-file>\n", argv[0]);
        return 1;
    }

    auto buf = read_file(argv[1]);
    if (buf.empty()) {
        std::fprintf(stderr, "Failed to read '%s'\n", argv[1]);
        return 1;
    }

    macho::byte_view view{buf.data(), buf.size()};
    auto file = macho::auto_load(view);
    if (!file) {
        std::fprintf(stderr, "Failed to parse Mach-O: %s\n",
                     std::string(macho::to_string(file.error())).c_str());
        return 1;
    }

    std::printf("Mach-O Header:\n");
    std::visit([](const auto& f) { dump(f); }, *file);

    return 0;
}
