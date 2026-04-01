#pragma once

/// Packed binary structures and constants for the Mach-O format.
/// All structs are trivially copyable and read via memcpy (no alignment UB).

#include <cstdint>

#pragma pack(push, 1)

namespace macho {

// ── Magic numbers ───────────────────────────────────────────────
constexpr uint32_t MH_MAGIC      = 0xFEEDFACE;    // 32-bit, native endian
constexpr uint32_t MH_CIGAM      = 0xCEFAEDFE;    // 32-bit, swapped endian
constexpr uint32_t MH_MAGIC_64   = 0xFEEDFACF;    // 64-bit, native endian
constexpr uint32_t MH_CIGAM_64   = 0xCFFAEDFE;    // 64-bit, swapped endian

// Fat/universal binary magic
constexpr uint32_t FAT_MAGIC     = 0xCAFEBABE;    // big-endian
constexpr uint32_t FAT_CIGAM     = 0xBEBAFECA;    // little-endian
constexpr uint32_t FAT_MAGIC_64  = 0xCAFEBABF;    // 64-bit fat, big-endian
constexpr uint32_t FAT_CIGAM_64  = 0xBFBAFECA;    // 64-bit fat, little-endian

// ── File types (filetype) ───────────────────────────────────────
constexpr uint32_t MH_OBJECT      = 0x1;
constexpr uint32_t MH_EXECUTE     = 0x2;
constexpr uint32_t MH_FVMLIB      = 0x3;
constexpr uint32_t MH_CORE        = 0x4;
constexpr uint32_t MH_PRELOAD     = 0x5;
constexpr uint32_t MH_DYLIB       = 0x6;
constexpr uint32_t MH_DYLINKER    = 0x7;
constexpr uint32_t MH_BUNDLE      = 0x8;
constexpr uint32_t MH_DYLIB_STUB  = 0x9;
constexpr uint32_t MH_DSYM        = 0xA;
constexpr uint32_t MH_KEXT_BUNDLE = 0xB;
constexpr uint32_t MH_FILESET     = 0xC;

// ── Header flags ────────────────────────────────────────────────
constexpr uint32_t MH_NOUNDEFS                = 0x00000001;
constexpr uint32_t MH_INCRLINK                = 0x00000002;
constexpr uint32_t MH_DYLDLINK                = 0x00000004;
constexpr uint32_t MH_BINDATLOAD              = 0x00000008;
constexpr uint32_t MH_PREBOUND                = 0x00000010;
constexpr uint32_t MH_SPLIT_SEGS              = 0x00000020;
constexpr uint32_t MH_TWOLEVEL                = 0x00000080;
constexpr uint32_t MH_FORCE_FLAT              = 0x00000100;
constexpr uint32_t MH_SUBSECTIONS_VIA_SYMBOLS = 0x00002000;
constexpr uint32_t MH_PIE                     = 0x00200000;
constexpr uint32_t MH_HAS_TLV_DESCRIPTORS     = 0x00800000;
constexpr uint32_t MH_NO_HEAP_EXECUTION       = 0x01000000;

// ── CPU types ───────────────────────────────────────────────────
constexpr int32_t CPU_TYPE_ANY       = -1;
constexpr int32_t CPU_TYPE_X86       = 7;
constexpr int32_t CPU_TYPE_X86_64    = 7 | 0x01000000;
constexpr int32_t CPU_TYPE_ARM       = 12;
constexpr int32_t CPU_TYPE_ARM64     = 12 | 0x01000000;
constexpr int32_t CPU_TYPE_ARM64_32  = 12 | 0x02000000;
constexpr int32_t CPU_TYPE_POWERPC   = 18;
constexpr int32_t CPU_TYPE_POWERPC64 = 18 | 0x01000000;

constexpr int32_t CPU_ARCH_ABI64     = 0x01000000;
constexpr int32_t CPU_ARCH_ABI64_32  = 0x02000000;

// ── CPU subtypes ────────────────────────────────────────────────
constexpr int32_t CPU_SUBTYPE_ALL           = 0;
constexpr int32_t CPU_SUBTYPE_X86_ALL       = 3;
constexpr int32_t CPU_SUBTYPE_X86_64_ALL    = 3;
constexpr int32_t CPU_SUBTYPE_X86_64_H      = 8;
constexpr int32_t CPU_SUBTYPE_ARM_ALL       = 0;
constexpr int32_t CPU_SUBTYPE_ARM_V7        = 9;
constexpr int32_t CPU_SUBTYPE_ARM_V7S       = 11;
constexpr int32_t CPU_SUBTYPE_ARM64_ALL     = 0;
constexpr int32_t CPU_SUBTYPE_ARM64E        = 2;

// ── Load command types ──────────────────────────────────────────
constexpr uint32_t LC_REQ_DYLD           = 0x80000000;

constexpr uint32_t LC_SEGMENT            = 0x1;
constexpr uint32_t LC_SYMTAB             = 0x2;
constexpr uint32_t LC_SYMSEG             = 0x3;
constexpr uint32_t LC_THREAD             = 0x4;
constexpr uint32_t LC_UNIXTHREAD         = 0x5;
constexpr uint32_t LC_LOADFVMLIB         = 0x6;
constexpr uint32_t LC_IDFVMLIB           = 0x7;
constexpr uint32_t LC_IDENT              = 0x8;
constexpr uint32_t LC_FVMFILE            = 0x9;
constexpr uint32_t LC_PREPAGE            = 0xA;
constexpr uint32_t LC_DYSYMTAB           = 0xB;
constexpr uint32_t LC_LOAD_DYLIB         = 0xC;
constexpr uint32_t LC_ID_DYLIB           = 0xD;
constexpr uint32_t LC_LOAD_DYLINKER      = 0xE;
constexpr uint32_t LC_ID_DYLINKER        = 0xF;
constexpr uint32_t LC_PREBOUND_DYLIB     = 0x10;
constexpr uint32_t LC_ROUTINES           = 0x11;
constexpr uint32_t LC_SUB_FRAMEWORK      = 0x12;
constexpr uint32_t LC_SUB_UMBRELLA       = 0x13;
constexpr uint32_t LC_SUB_CLIENT         = 0x14;
constexpr uint32_t LC_SUB_LIBRARY        = 0x15;
constexpr uint32_t LC_TWOLEVEL_HINTS     = 0x16;
constexpr uint32_t LC_PREBIND_CKSUM      = 0x17;
constexpr uint32_t LC_LOAD_WEAK_DYLIB    = 0x18 | LC_REQ_DYLD;
constexpr uint32_t LC_SEGMENT_64         = 0x19;
constexpr uint32_t LC_ROUTINES_64        = 0x1A;
constexpr uint32_t LC_UUID               = 0x1B;
constexpr uint32_t LC_RPATH              = 0x1C | LC_REQ_DYLD;
constexpr uint32_t LC_CODE_SIGNATURE     = 0x1D;
constexpr uint32_t LC_SEGMENT_SPLIT_INFO = 0x1E;
constexpr uint32_t LC_REEXPORT_DYLIB     = 0x1F | LC_REQ_DYLD;
constexpr uint32_t LC_LAZY_LOAD_DYLIB    = 0x20;
constexpr uint32_t LC_ENCRYPTION_INFO    = 0x21;
constexpr uint32_t LC_DYLD_INFO          = 0x22;
constexpr uint32_t LC_DYLD_INFO_ONLY     = 0x22 | LC_REQ_DYLD;
constexpr uint32_t LC_LOAD_UPWARD_DYLIB  = 0x23 | LC_REQ_DYLD;
constexpr uint32_t LC_VERSION_MIN_MACOSX = 0x24;
constexpr uint32_t LC_VERSION_MIN_IPHONEOS = 0x25;
constexpr uint32_t LC_FUNCTION_STARTS    = 0x26;
constexpr uint32_t LC_DYLD_ENVIRONMENT   = 0x27;
constexpr uint32_t LC_MAIN               = 0x28 | LC_REQ_DYLD;
constexpr uint32_t LC_DATA_IN_CODE       = 0x29;
constexpr uint32_t LC_SOURCE_VERSION     = 0x2A;
constexpr uint32_t LC_DYLIB_CODE_SIGN_DRS = 0x2B;
constexpr uint32_t LC_ENCRYPTION_INFO_64 = 0x2C;
constexpr uint32_t LC_LINKER_OPTION      = 0x2D;
constexpr uint32_t LC_LINKER_OPTIMIZATION_HINT = 0x2E;
constexpr uint32_t LC_VERSION_MIN_TVOS   = 0x2F;
constexpr uint32_t LC_VERSION_MIN_WATCHOS = 0x30;
constexpr uint32_t LC_NOTE               = 0x31;
constexpr uint32_t LC_BUILD_VERSION      = 0x32;
constexpr uint32_t LC_DYLD_EXPORTS_TRIE  = 0x33 | LC_REQ_DYLD;
constexpr uint32_t LC_DYLD_CHAINED_FIXUPS = 0x34 | LC_REQ_DYLD;
constexpr uint32_t LC_FILESET_ENTRY      = 0x35 | LC_REQ_DYLD;

// ── Segment / section flags ─────────────────────────────────────

// Segment VM protection
constexpr int32_t VM_PROT_NONE    = 0x0;
constexpr int32_t VM_PROT_READ    = 0x1;
constexpr int32_t VM_PROT_WRITE   = 0x2;
constexpr int32_t VM_PROT_EXECUTE = 0x4;

// Section types (low 8 bits of flags)
constexpr uint32_t S_REGULAR                    = 0x0;
constexpr uint32_t S_ZEROFILL                   = 0x1;
constexpr uint32_t S_CSTRING_LITERALS           = 0x2;
constexpr uint32_t S_4BYTE_LITERALS             = 0x3;
constexpr uint32_t S_8BYTE_LITERALS             = 0x4;
constexpr uint32_t S_LITERAL_POINTERS           = 0x5;
constexpr uint32_t S_NON_LAZY_SYMBOL_POINTERS   = 0x6;
constexpr uint32_t S_LAZY_SYMBOL_POINTERS       = 0x7;
constexpr uint32_t S_SYMBOL_STUBS               = 0x8;
constexpr uint32_t S_MOD_INIT_FUNC_POINTERS     = 0x9;
constexpr uint32_t S_MOD_TERM_FUNC_POINTERS     = 0xA;
constexpr uint32_t S_COALESCED                  = 0xB;
constexpr uint32_t S_GB_ZEROFILL                = 0xC;
constexpr uint32_t S_INTERPOSING                = 0xD;
constexpr uint32_t S_16BYTE_LITERALS            = 0xE;
constexpr uint32_t S_DTRACE_DOF                 = 0xF;
constexpr uint32_t S_LAZY_DYLIB_SYMBOL_POINTERS = 0x10;
constexpr uint32_t S_THREAD_LOCAL_REGULAR       = 0x11;
constexpr uint32_t S_THREAD_LOCAL_ZEROFILL      = 0x12;
constexpr uint32_t S_THREAD_LOCAL_VARIABLES     = 0x13;
constexpr uint32_t S_THREAD_LOCAL_VARIABLE_POINTERS = 0x14;
constexpr uint32_t S_THREAD_LOCAL_INIT_FUNCTION_POINTERS = 0x15;

constexpr uint32_t SECTION_TYPE       = 0x000000FF;
constexpr uint32_t SECTION_ATTRIBUTES = 0xFFFFFF00;

// Section attributes
constexpr uint32_t S_ATTR_PURE_INSTRUCTIONS   = 0x80000000;
constexpr uint32_t S_ATTR_NO_TOC              = 0x40000000;
constexpr uint32_t S_ATTR_STRIP_STATIC_SYMS   = 0x20000000;
constexpr uint32_t S_ATTR_NO_DEAD_STRIP       = 0x10000000;
constexpr uint32_t S_ATTR_LIVE_SUPPORT        = 0x08000000;
constexpr uint32_t S_ATTR_SELF_MODIFYING_CODE = 0x04000000;
constexpr uint32_t S_ATTR_DEBUG               = 0x02000000;
constexpr uint32_t S_ATTR_SOME_INSTRUCTIONS   = 0x00000400;
constexpr uint32_t S_ATTR_EXT_RELOC           = 0x00000200;
constexpr uint32_t S_ATTR_LOC_RELOC           = 0x00000100;

// ── Symbol types (n_type field) ─────────────────────────────────
constexpr uint8_t N_STAB  = 0xE0;
constexpr uint8_t N_PEXT  = 0x10;
constexpr uint8_t N_TYPE  = 0x0E;
constexpr uint8_t N_EXT   = 0x01;

// N_TYPE values
constexpr uint8_t N_UNDF  = 0x0;
constexpr uint8_t N_ABS   = 0x2;
constexpr uint8_t N_SECT  = 0xE;
constexpr uint8_t N_PBUD  = 0xC;
constexpr uint8_t N_INDR  = 0xA;

// Symbol reference types (n_desc)
constexpr uint16_t REFERENCE_TYPE                         = 0x7;
constexpr uint16_t REFERENCE_FLAG_UNDEFINED_NON_LAZY      = 0x0;
constexpr uint16_t REFERENCE_FLAG_UNDEFINED_LAZY          = 0x1;
constexpr uint16_t REFERENCE_FLAG_DEFINED                 = 0x2;
constexpr uint16_t REFERENCE_FLAG_PRIVATE_DEFINED         = 0x3;
constexpr uint16_t REFERENCE_FLAG_PRIVATE_UNDEFINED_NON_LAZY = 0x4;
constexpr uint16_t REFERENCE_FLAG_PRIVATE_UNDEFINED_LAZY  = 0x5;

// ── Relocation types ────────────────────────────────────────────
// Generic
constexpr uint32_t GENERIC_RELOC_VANILLA        = 0;
constexpr uint32_t GENERIC_RELOC_PAIR           = 1;
constexpr uint32_t GENERIC_RELOC_SECTDIFF       = 2;
constexpr uint32_t GENERIC_RELOC_PB_LA_PTR      = 3;
constexpr uint32_t GENERIC_RELOC_LOCAL_SECTDIFF = 4;
constexpr uint32_t GENERIC_RELOC_TLV            = 5;

// X86_64
constexpr uint32_t X86_64_RELOC_UNSIGNED   = 0;
constexpr uint32_t X86_64_RELOC_SIGNED     = 1;
constexpr uint32_t X86_64_RELOC_BRANCH     = 2;
constexpr uint32_t X86_64_RELOC_GOT_LOAD   = 3;
constexpr uint32_t X86_64_RELOC_GOT        = 4;
constexpr uint32_t X86_64_RELOC_SUBTRACTOR = 5;
constexpr uint32_t X86_64_RELOC_SIGNED_1   = 6;
constexpr uint32_t X86_64_RELOC_SIGNED_2   = 7;
constexpr uint32_t X86_64_RELOC_SIGNED_4   = 8;
constexpr uint32_t X86_64_RELOC_TLV        = 9;

// ARM64
constexpr uint32_t ARM64_RELOC_UNSIGNED      = 0;
constexpr uint32_t ARM64_RELOC_SUBTRACTOR    = 1;
constexpr uint32_t ARM64_RELOC_BRANCH26      = 2;
constexpr uint32_t ARM64_RELOC_PAGE21        = 3;
constexpr uint32_t ARM64_RELOC_PAGEOFF12     = 4;
constexpr uint32_t ARM64_RELOC_GOT_LOAD_PAGE21 = 5;
constexpr uint32_t ARM64_RELOC_GOT_LOAD_PAGEOFF12 = 6;
constexpr uint32_t ARM64_RELOC_POINTER_TO_GOT = 7;
constexpr uint32_t ARM64_RELOC_TLVP_LOAD_PAGE21 = 8;
constexpr uint32_t ARM64_RELOC_TLVP_LOAD_PAGEOFF12 = 9;
constexpr uint32_t ARM64_RELOC_ADDEND        = 10;

// ── Build version platforms ─────────────────────────────────────
constexpr uint32_t PLATFORM_MACOS   = 1;
constexpr uint32_t PLATFORM_IOS     = 2;
constexpr uint32_t PLATFORM_TVOS    = 3;
constexpr uint32_t PLATFORM_WATCHOS = 4;
constexpr uint32_t PLATFORM_BRIDGEOS = 5;
constexpr uint32_t PLATFORM_MACCATALYST = 6;
constexpr uint32_t PLATFORM_IOSSIMULATOR = 7;
constexpr uint32_t PLATFORM_TVOSSIMULATOR = 8;
constexpr uint32_t PLATFORM_WATCHOSSIMULATOR = 9;
constexpr uint32_t PLATFORM_DRIVERKIT = 10;

// ── Build version tools ─────────────────────────────────────────
constexpr uint32_t TOOL_CLANG = 1;
constexpr uint32_t TOOL_SWIFT = 2;
constexpr uint32_t TOOL_LD    = 3;

// ── Segment name constants ──────────────────────────────────────
// (char[16] in structs, but useful string constants)
constexpr char SEG_PAGEZERO[]  = "__PAGEZERO";
constexpr char SEG_TEXT[]      = "__TEXT";
constexpr char SEG_DATA[]      = "__DATA";
constexpr char SEG_DATA_CONST[] = "__DATA_CONST";
constexpr char SEG_LINKEDIT[]  = "__LINKEDIT";

// ════════════════════════════════════════════════════════════════
//  Binary structures (packed, trivially copyable)
// ════════════════════════════════════════════════════════════════

// ── Mach-O header ───────────────────────────────────────────────

struct mach_header {
    uint32_t magic;
    int32_t  cputype;
    int32_t  cpusubtype;
    uint32_t filetype;
    uint32_t ncmds;
    uint32_t sizeofcmds;
    uint32_t flags;
};

struct mach_header_64 {
    uint32_t magic;
    int32_t  cputype;
    int32_t  cpusubtype;
    uint32_t filetype;
    uint32_t ncmds;
    uint32_t sizeofcmds;
    uint32_t flags;
    uint32_t reserved;
};

// ── Load command (base) ─────────────────────────────────────────

struct load_command {
    uint32_t cmd;
    uint32_t cmdsize;
};

// ── Segment commands ────────────────────────────────────────────

struct segment_command {
    uint32_t cmd;           // LC_SEGMENT
    uint32_t cmdsize;
    char     segname[16];
    uint32_t vmaddr;
    uint32_t vmsize;
    uint32_t fileoff;
    uint32_t filesize;
    int32_t  maxprot;
    int32_t  initprot;
    uint32_t nsects;
    uint32_t flags;
};

struct segment_command_64 {
    uint32_t cmd;           // LC_SEGMENT_64
    uint32_t cmdsize;
    char     segname[16];
    uint64_t vmaddr;
    uint64_t vmsize;
    uint64_t fileoff;
    uint64_t filesize;
    int32_t  maxprot;
    int32_t  initprot;
    uint32_t nsects;
    uint32_t flags;
};

// ── Section headers (within segment commands) ───────────────────

struct section {
    char     sectname[16];
    char     segname[16];
    uint32_t addr;
    uint32_t size;
    uint32_t offset;
    uint32_t align;         // power-of-2 alignment
    uint32_t reloff;
    uint32_t nreloc;
    uint32_t flags;
    uint32_t reserved1;
    uint32_t reserved2;
};

struct section_64 {
    char     sectname[16];
    char     segname[16];
    uint64_t addr;
    uint64_t size;
    uint32_t offset;
    uint32_t align;         // power-of-2 alignment
    uint32_t reloff;
    uint32_t nreloc;
    uint32_t flags;
    uint32_t reserved1;
    uint32_t reserved2;
    uint32_t reserved3;
};

// ── Symbol table entry ──────────────────────────────────────────

struct nlist {
    uint32_t n_strx;
    uint8_t  n_type;
    uint8_t  n_sect;
    int16_t  n_desc;
    uint32_t n_value;
};

struct nlist_64 {
    uint32_t n_strx;
    uint8_t  n_type;
    uint8_t  n_sect;
    uint16_t n_desc;
    uint64_t n_value;
};

// ── Relocation entry ────────────────────────────────────────────

struct relocation_info {
    int32_t  r_address;
    uint32_t r_symbolnum_and_flags;  // packed: symbolnum(24) | pcrel(1) | length(2) | extern(1) | type(4)
};

// Relocation info field extraction helpers
constexpr uint32_t reloc_symbolnum(uint32_t packed) noexcept { return packed & 0x00FFFFFF; }
constexpr bool     reloc_pcrel(uint32_t packed)     noexcept { return (packed & 0x01000000) != 0; }
constexpr uint32_t reloc_length(uint32_t packed)    noexcept { return (packed >> 25) & 0x3; }
constexpr bool     reloc_extern(uint32_t packed)    noexcept { return (packed & 0x08000000) != 0; }
constexpr uint32_t reloc_type(uint32_t packed)      noexcept { return (packed >> 28) & 0xF; }

constexpr uint32_t reloc_pack(uint32_t symbolnum, bool pcrel, uint32_t length,
                              bool ext, uint32_t type) noexcept {
    return (symbolnum & 0x00FFFFFF)
         | (pcrel ? 0x01000000u : 0u)
         | ((length & 0x3) << 25)
         | (ext ? 0x08000000u : 0u)
         | ((type & 0xF) << 28);
}

// ── Symtab / Dysymtab commands ──────────────────────────────────

struct symtab_command {
    uint32_t cmd;           // LC_SYMTAB
    uint32_t cmdsize;
    uint32_t symoff;
    uint32_t nsyms;
    uint32_t stroff;
    uint32_t strsize;
};

struct dysymtab_command {
    uint32_t cmd;           // LC_DYSYMTAB
    uint32_t cmdsize;
    uint32_t ilocalsym;
    uint32_t nlocalsym;
    uint32_t iextdefsym;
    uint32_t nextdefsym;
    uint32_t iundefsym;
    uint32_t nundefsym;
    uint32_t tocoff;
    uint32_t ntoc;
    uint32_t modtaboff;
    uint32_t nmodtab;
    uint32_t extrefsymoff;
    uint32_t nextrefsyms;
    uint32_t indirectsymoff;
    uint32_t nindirectsyms;
    uint32_t extreloff;
    uint32_t nextrel;
    uint32_t locreloff;
    uint32_t nlocrel;
};

// ── Dylib command ───────────────────────────────────────────────

struct dylib {
    uint32_t name_offset;       // offset from start of load command
    uint32_t timestamp;
    uint32_t current_version;
    uint32_t compatibility_version;
};

struct dylib_command {
    uint32_t     cmd;           // LC_LOAD_DYLIB, LC_ID_DYLIB, etc.
    uint32_t     cmdsize;
    struct dylib dylib;
};

// ── UUID command ────────────────────────────────────────────────

struct uuid_command {
    uint32_t cmd;               // LC_UUID
    uint32_t cmdsize;
    uint8_t  uuid[16];
};

// ── Main entry point command ────────────────────────────────────

struct entry_point_command {
    uint32_t cmd;               // LC_MAIN
    uint32_t cmdsize;
    uint64_t entryoff;
    uint64_t stacksize;
};

// ── Version min commands ────────────────────────────────────────

struct version_min_command {
    uint32_t cmd;               // LC_VERSION_MIN_*
    uint32_t cmdsize;
    uint32_t version;
    uint32_t sdk;
};

// ── Build version command ───────────────────────────────────────

struct build_version_command {
    uint32_t cmd;               // LC_BUILD_VERSION
    uint32_t cmdsize;
    uint32_t platform;
    uint32_t minos;
    uint32_t sdk;
    uint32_t ntools;
};

struct build_tool_version {
    uint32_t tool;
    uint32_t version;
};

// ── Source version command ───────────────────────────────────────

struct source_version_command {
    uint32_t cmd;               // LC_SOURCE_VERSION
    uint32_t cmdsize;
    uint64_t version;
};

// ── Dyld info command ───────────────────────────────────────────

struct dyld_info_command {
    uint32_t cmd;               // LC_DYLD_INFO or LC_DYLD_INFO_ONLY
    uint32_t cmdsize;
    uint32_t rebase_off;
    uint32_t rebase_size;
    uint32_t bind_off;
    uint32_t bind_size;
    uint32_t weak_bind_off;
    uint32_t weak_bind_size;
    uint32_t lazy_bind_off;
    uint32_t lazy_bind_size;
    uint32_t export_off;
    uint32_t export_size;
};

// ── Linkedit data command ───────────────────────────────────────

struct linkedit_data_command {
    uint32_t cmd;               // LC_CODE_SIGNATURE, LC_FUNCTION_STARTS, etc.
    uint32_t cmdsize;
    uint32_t dataoff;
    uint32_t datasize;
};

// ── Rpath command ───────────────────────────────────────────────

struct rpath_command {
    uint32_t cmd;               // LC_RPATH
    uint32_t cmdsize;
    uint32_t path_offset;       // offset from start of command
};

// ── Dylinker command ────────────────────────────────────────────

struct dylinker_command {
    uint32_t cmd;               // LC_LOAD_DYLINKER, LC_ID_DYLINKER
    uint32_t cmdsize;
    uint32_t name_offset;       // offset from start of command
};

// ── Encryption info ─────────────────────────────────────────────

struct encryption_info_command {
    uint32_t cmd;               // LC_ENCRYPTION_INFO
    uint32_t cmdsize;
    uint32_t cryptoff;
    uint32_t cryptsize;
    uint32_t cryptid;
};

struct encryption_info_command_64 {
    uint32_t cmd;               // LC_ENCRYPTION_INFO_64
    uint32_t cmdsize;
    uint32_t cryptoff;
    uint32_t cryptsize;
    uint32_t cryptid;
    uint32_t pad;
};

// ── Fat (universal) binary ──────────────────────────────────────

struct fat_header {
    uint32_t magic;
    uint32_t nfat_arch;
};

struct fat_arch {
    int32_t  cputype;
    int32_t  cpusubtype;
    uint32_t offset;
    uint32_t size;
    uint32_t align;
};

struct fat_arch_64 {
    int32_t  cputype;
    int32_t  cpusubtype;
    uint64_t offset;
    uint64_t size;
    uint32_t align;
    uint32_t reserved;
};

// ── Chained fixups ──────────────────────────────────────────────

struct dyld_chained_fixups_header {
    uint32_t fixups_version;
    uint32_t starts_offset;
    uint32_t imports_offset;
    uint32_t symbols_offset;
    uint32_t imports_count;
    uint32_t imports_format;
    uint32_t symbols_format;
};

} // namespace macho

#pragma pack(pop)
