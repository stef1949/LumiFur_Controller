#pragma once

#include <cstddef>

namespace scroll
{

// Converts UTF-8 text to the one-byte-per-glyph text used by ScrollSans9pt8b.
// ASCII is copied unchanged. The supported German and French letters and
// typographic punctuation become their Windows-1252 code, no-break spaces become
// a normal space, and U+1E9E (capital sharp s) becomes "SS". Everything else,
// including malformed or cut-off UTF-8, is dropped.
//
// Reads up to the first NUL, and never more than textCapacity bytes. Always
// NUL-terminates glyphs when glyphCapacity > 0. Returns the glyph count.
// The result is never longer than the input, so equal capacities always fit.
std::size_t utf8ToGlyphText(const char *text, std::size_t textCapacity,
                            char *glyphs, std::size_t glyphCapacity);

} // namespace scroll
