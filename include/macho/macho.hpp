#ifndef MACHO_MODERN_MACHO_HPP
#define MACHO_MODERN_MACHO_HPP

// ── core layer ──────────────────────────────────────────────────
#include "core/error.hpp"
#include "core/result.hpp"
#include "core/safe_math.hpp"
#include "core/byte_view.hpp"
#include "core/endian.hpp"
#include "core/lazy.hpp"
#include "core/hash.hpp"

// ── platform layer ──────────────────────────────────────────────
#include "platform/schema.hpp"
#include "platform/traits.hpp"

// ── views layer (read-only, zero-copy) ──────────────────────────
#include "views/string_table.hpp"
#include "views/load_command_view.hpp"
#include "views/segment_view.hpp"
#include "views/section_view.hpp"
#include "views/symbol_view.hpp"
#include "views/dylib_view.hpp"
#include "views/relocation_view.hpp"
#include "views/fat_view.hpp"
#include "views/dump.hpp"
#include "views/macho_file.hpp"

// ── editor layer (mutable, owned data) ──────────────────────────
#include "editor/string_table_builder.hpp"
#include "editor/section_entry.hpp"
#include "editor/segment_builder.hpp"
#include "editor/symbol_builder.hpp"
#include "editor/relocation_builder.hpp"
#include "editor/dylib_builder.hpp"
#include "editor/load_command_builder.hpp"
#include "editor/layout.hpp"
#include "editor/macho_editor.hpp"

#endif // MACHO_MODERN_MACHO_HPP
