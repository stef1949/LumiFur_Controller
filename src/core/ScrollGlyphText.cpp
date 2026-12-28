#include "core/ScrollGlyphText.h"

#include <cstdint>

namespace scroll
{

namespace
{

constexpr std::uint32_t kInvalid = 0xFFFFFFFFu;
constexpr std::uint32_t kCapitalSharpS = 0x1E9E;

// Decodes one character and advances index by at least one byte. A malformed
// sequence stops at the first byte that does not belong to it, so an ASCII
// letter following a broken one is kept.
std::uint32_t decodeNext(const char *text, std::size_t length, std::size_t &index)
{
  const std::uint8_t lead = static_cast<std::uint8_t>(text[index++]);
  if (lead < 0x80)
  {
    return lead;
  }

  std::uint32_t codepoint = 0;
  std::uint32_t minimum = 0;
  unsigned continuationBytes = 0;
  if ((lead & 0xE0) == 0xC0)
  {
    codepoint = lead & 0x1F;
    minimum = 0x80;
    continuationBytes = 1;
  }
  else if ((lead & 0xF0) == 0xE0)
  {
    codepoint = lead & 0x0F;
    minimum = 0x800;
    continuationBytes = 2;
  }
  else if ((lead & 0xF8) == 0xF0)
  {
    codepoint = lead & 0x07;
    minimum = 0x10000;
    continuationBytes = 3;
  }
  else
  {
    return kInvalid; // Stray continuation byte, or 0xF8..0xFF.
  }

  for (; continuationBytes > 0; --continuationBytes)
  {
    if (index >= length || (static_cast<std::uint8_t>(text[index]) & 0xC0) != 0x80)
    {
      return kInvalid;
    }
    codepoint = (codepoint << 6) | (static_cast<std::uint8_t>(text[index++]) & 0x3F);
  }
  // Overlong forms must not reach the ASCII or accent mappings. Surrogates and
  // values above U+10FFFF have no glyph, so glyphFor() drops them.
  return codepoint >= minimum ? codepoint : kInvalid;
}

// Returns the font code for a character, or 0 when there is no glyph for it.
std::uint8_t glyphFor(std::uint32_t codepoint)
{
  if (codepoint < 0x7F)
  {
    return static_cast<std::uint8_t>(codepoint);
  }

  switch (codepoint)
  {
  // Outside Latin-1: use the Windows-1252 position.
  case 0x0152: return 0x8C; // OE ligature
  case 0x0153: return 0x9C; // oe ligature
  case 0x0178: return 0x9F; // Y diaeresis
  case 0x2013: return 0x96; // en dash
  case 0x2014: return 0x97; // em dash
  case 0x2018: return 0x91; // left single quotation mark
  case 0x2019: return 0x92; // right single quotation mark (apostrophe)
  case 0x201A: return 0x82; // low single quotation mark
  case 0x201C: return 0x93; // left double quotation mark
  case 0x201D: return 0x94; // right double quotation mark
  case 0x201E: return 0x84; // low double quotation mark
  case 0x2026: return 0x85; // ellipsis
  case 0x2039: return 0x8B; // left single guillemet
  case 0x203A: return 0x9B; // right single guillemet
  case 0x20AC: return 0x80; // euro sign

  // No-break spaces. The text never wraps, so a normal space is equivalent.
  case 0x00A0:
  case 0x202F:
    return ' ';

  // Latin-1: Windows-1252 uses the same value.
  case 0xAB: case 0xBB:                       // guillemets
  case 0xC0: case 0xC2: case 0xC4:            // A grave, circumflex, diaeresis
  case 0xC6: case 0xC7:                       // AE, C cedilla
  case 0xC8: case 0xC9: case 0xCA: case 0xCB: // E grave, acute, circumflex, diaeresis
  case 0xCE: case 0xCF:                       // I circumflex, diaeresis
  case 0xD4: case 0xD6:                       // O circumflex, diaeresis
  case 0xD9: case 0xDB: case 0xDC:            // U grave, circumflex, diaeresis
  case 0xDF:                                  // sharp s
  case 0xE0: case 0xE2: case 0xE4:            // the same letters in lower case
  case 0xE6: case 0xE7:
  case 0xE8: case 0xE9: case 0xEA: case 0xEB:
  case 0xEE: case 0xEF:
  case 0xF4: case 0xF6:
  case 0xF9: case 0xFB: case 0xFC:
  case 0xFF:                                  // y diaeresis
    return static_cast<std::uint8_t>(codepoint);

  default:
    return 0;
  }
}

} // namespace

std::size_t utf8ToGlyphText(const char *text, std::size_t textCapacity,
                            char *glyphs, std::size_t glyphCapacity)
{
  if (glyphs == nullptr || glyphCapacity == 0)
  {
    return 0;
  }

  std::size_t length = 0;
  while (text != nullptr && length < textCapacity && text[length] != '\0')
  {
    ++length;
  }

  std::size_t count = 0;
  std::size_t index = 0;
  while (index < length)
  {
    const std::uint32_t codepoint = decodeNext(text, length, index);
    const bool isCapitalSharpS = codepoint == kCapitalSharpS;
    const std::uint8_t glyph = isCapitalSharpS ? 'S' : glyphFor(codepoint);
    if (glyph == 0)
    {
      continue;
    }

    const std::size_t needed = isCapitalSharpS ? 2 : 1;
    if (needed > glyphCapacity - 1 - count)
    {
      break;
    }
    for (std::size_t i = 0; i < needed; ++i)
    {
      glyphs[count++] = static_cast<char>(glyph);
    }
  }
  glyphs[count] = '\0';
  return count;
}

} // namespace scroll
