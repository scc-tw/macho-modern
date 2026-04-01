/// Example: write a minimal Mach-O object file using macho-modern editor.

#include <macho/macho.hpp>

#include <cstdio>
#include <fstream>

int main() {
    using namespace macho;

    macho_editor<macho64_traits> ed;
    ed.create(CPU_TYPE_X86_64, CPU_SUBTYPE_X86_64_ALL, MH_OBJECT);

    // __TEXT segment with __text section
    auto& text_seg = ed.add_segment("__TEXT");
    text_seg.set_vmaddr(0);
    text_seg.set_maxprot(VM_PROT_READ | VM_PROT_EXECUTE);
    text_seg.set_initprot(VM_PROT_READ | VM_PROT_EXECUTE);

    unsigned char code[] = { 0x55, 0x48, 0x89, 0xe5, 0x5d, 0xc3 };  // push rbp; mov rbp,rsp; pop rbp; ret
    auto& text_sec = text_seg.add_section("__text");
    text_sec.set_flags(S_REGULAR | S_ATTR_PURE_INSTRUCTIONS | S_ATTR_SOME_INSTRUCTIONS);
    text_sec.set_data(reinterpret_cast<const char*>(code), sizeof(code));
    text_sec.set_align(4);

    // __DATA segment with __data section
    auto& data_seg = ed.add_segment("__DATA");
    data_seg.set_vmaddr(0x1000);
    data_seg.set_maxprot(VM_PROT_READ | VM_PROT_WRITE);
    data_seg.set_initprot(VM_PROT_READ | VM_PROT_WRITE);

    const char msg[] = "Hello, macho-modern!";
    auto& data_sec = data_seg.add_section("__cstring");
    data_sec.set_flags(S_CSTRING_LITERALS);
    data_sec.set_data(msg, sizeof(msg));
    data_sec.set_align(0);

    // Save
    auto result = ed.save();
    if (!result) {
        std::fprintf(stderr, "Failed to save: %s\n",
                     std::string(to_string(result.error())).c_str());
        return 1;
    }

    std::ofstream out("output.o", std::ios::binary);
    out.write(result->data(), static_cast<std::streamsize>(result->size()));
    std::printf("Wrote output.o (%zu bytes)\n", result->size());

    return 0;
}
