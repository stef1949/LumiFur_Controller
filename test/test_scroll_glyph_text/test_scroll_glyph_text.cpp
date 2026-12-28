#include <unity.h>

#include <cstdint>
#include <cstring>
#include <string>

#include "core/ScrollGlyphText.h"

// The font headers expect Adafruit GFX. Native tests only need its data layout.
#define PROGMEM
struct GFXglyph
{
  uint16_t bitmapOffset;
  uint8_t width;
  uint8_t height;
  uint8_t xAdvance;
  int8_t xOffset;
  int8_t yOffset;
};
struct GFXfont
{
  uint8_t *bitmap;
  GFXglyph *glyph;
  uint16_t first;
  uint16_t last;
  uint8_t yAdvance;
};
#include "rendering/fonts/ScrollSans9pt8b.h"
#include "FreeSans9pt7b_reference.h"

namespace
{

constexpr std::size_t kScrollTextSize = 64; // Same as txt[] in ScrollRenderer.cpp.
constexpr int kPanelHeight = 32;

struct Mapping
{
  const char *utf8;
  const char *glyphs;
};

// Every non-ASCII character the scrolling text must draw with its own glyph.
const Mapping kMappings[] = {
    {"ä", "\xE4"}, {"Ä", "\xC4"}, {"ö", "\xF6"}, {"Ö", "\xD6"},
    {"ü", "\xFC"}, {"Ü", "\xDC"}, {"ß", "\xDF"},
    {"à", "\xE0"}, {"À", "\xC0"}, {"â", "\xE2"}, {"Â", "\xC2"},
    {"æ", "\xE6"}, {"Æ", "\xC6"}, {"ç", "\xE7"}, {"Ç", "\xC7"},
    {"é", "\xE9"}, {"É", "\xC9"}, {"è", "\xE8"}, {"È", "\xC8"},
    {"ê", "\xEA"}, {"Ê", "\xCA"}, {"ë", "\xEB"}, {"Ë", "\xCB"},
    {"î", "\xEE"}, {"Î", "\xCE"}, {"ï", "\xEF"}, {"Ï", "\xCF"},
    {"ô", "\xF4"}, {"Ô", "\xD4"}, {"œ", "\x9C"}, {"Œ", "\x8C"},
    {"ù", "\xF9"}, {"Ù", "\xD9"}, {"û", "\xFB"}, {"Û", "\xDB"},
    {"ÿ", "\xFF"}, {"Ÿ", "\x9F"},
    {"«", "\xAB"}, {"»", "\xBB"}, {"\u2019", "\x92"},
    {"“", "\x93"}, {"”", "\x94"}, {"„", "\x84"}, {"‘", "\x91"}, {"‚", "\x82"},
    {"–", "\x96"}, {"—", "\x97"}, {"…", "\x85"}, {"€", "\x80"},
    {"‹", "\x8B"}, {"›", "\x9B"},
};

std::string convert(const std::string &text)
{
  char output[kScrollTextSize];
  std::memset(output, '#', sizeof(output));
  const std::size_t count =
      scroll::utf8ToGlyphText(text.c_str(), text.size() + 1, output, sizeof(output));
  TEST_ASSERT_LESS_THAN_size_t(sizeof(output), count);
  TEST_ASSERT_EQUAL_size_t(std::strlen(output), count);
  return output;
}

void expectConversion(const std::string &text, const std::string &expected)
{
  TEST_ASSERT_EQUAL_STRING(expected.c_str(), convert(text).c_str());
}

const GFXglyph &glyph(const GFXfont &font, unsigned code)
{
  return font.glyph[code - font.first];
}

std::size_t bitmapBytes(const GFXglyph &g)
{
  return (static_cast<std::size_t>(g.width) * g.height + 7) / 8;
}

} // namespace

void setUp(void) {}
void tearDown(void) {}

void test_every_required_character_is_mapped(void)
{
  TEST_ASSERT_EQUAL_size_t(51, sizeof(kMappings) / sizeof(kMappings[0]));
  for (const Mapping &mapping : kMappings)
  {
    expectConversion(mapping.utf8, mapping.glyphs);
    expectConversion(std::string("a") + mapping.utf8 + "b",
                     std::string("a") + mapping.glyphs + "b");
  }
}

void test_capital_sharp_s_becomes_ss(void)
{
  expectConversion("ẞ", "SS");
  expectConversion("STRAẞE", "STRASSE");
}

void test_sample_messages(void)
{
  expectConversion("Grüße", "Gr\xFC\xDF" "e");
  expectConversion("C’est l’été", "C\x92" "est l\x92\xE9t\xE9");
  expectConversion("«Ça va ?»", "\xAB\xC7" "a va ?\xBB");
  expectConversion("„Grüße“ – schön…", "\x84Gr\xFC\xDF" "e\x93 \x96 sch\xF6n\x85");
  expectConversion("“It’s me” — 5 €", "\x93It\x92s me\x94 \x97 5 \x80");
}

void test_no_break_spaces_become_spaces(void)
{
  expectConversion("a\u00A0b", "a b");
  expectConversion("a\u202Fb", "a b");
  expectConversion("«\u00A0Ça va\u202F?\u00A0»", "\xAB \xC7" "a va ? \xBB");
}

void test_ascii_is_unchanged(void)
{
  // 0x7F has never had a glyph. Control characters keep their old meaning.
  for (int c = 1; c < 0x7F; ++c)
  {
    const std::string text(1, static_cast<char>(c));
    expectConversion(text, text);
  }
  expectConversion("a\x7F" "b", "ab");
  expectConversion("LumiFur Controller - FW v5.1.0", "LumiFur Controller - FW v5.1.0");
}

void test_empty_text(void)
{
  expectConversion("", "");
  char output[4] = "abc";
  TEST_ASSERT_EQUAL_size_t(0, scroll::utf8ToGlyphText(nullptr, 64, output, sizeof(output)));
  TEST_ASSERT_EQUAL_STRING("", output);
}

void test_full_63_byte_messages(void)
{
  const std::string ascii(63, 'W');
  expectConversion(ascii, ascii);

  std::string umlauts, sharpS;
  for (int i = 0; i < 31; ++i)
    umlauts += "ü";
  umlauts += "!";
  TEST_ASSERT_EQUAL_size_t(63, umlauts.size());
  expectConversion(umlauts, std::string(31, '\xFC') + "!");

  for (int i = 0; i < 21; ++i)
    sharpS += "ẞ";
  TEST_ASSERT_EQUAL_size_t(63, sharpS.size());
  expectConversion(sharpS, std::string(42, 'S'));
}

void test_message_cut_inside_a_letter(void)
{
  std::string text(62, 'a');
  text += "\xC3";
  expectConversion(text, std::string(62, 'a'));

  text = std::string(61, 'a') + "\xE2\x80";
  expectConversion(text, std::string(61, 'a'));
  expectConversion("a\xE2", "a");
  expectConversion("a\xF0\x9F\x98", "a");
}

// Every supported character, cut after each of its bytes but the last.
void test_every_supported_character_can_be_cut(void)
{
  std::string characters[sizeof(kMappings) / sizeof(kMappings[0]) + 3] = {
      "ẞ", "\u00A0", "\u202F"};
  std::size_t count = 3;
  for (const Mapping &mapping : kMappings)
    characters[count++] = mapping.utf8;
  for (const std::string &character : characters)
  {
    TEST_ASSERT_GREATER_THAN_size_t(1, character.size());
    for (std::size_t kept = 1; kept < character.size(); ++kept)
    {
      expectConversion("a" + character.substr(0, kept), "a");
      expectConversion("a" + character.substr(0, kept) + "b", "ab");
      const std::string filler(63 - kept, 'a');
      expectConversion(filler + character.substr(0, kept), filler);
    }
  }
}

void test_stray_continuation_bytes_are_dropped(void)
{
  expectConversion("\x80", "");
  expectConversion("a\xBC\xBF\x92z", "az");
  expectConversion("ü" "\x80" "x", "\xFC" "x");
}

void test_broken_letter_does_not_swallow_the_next_one(void)
{
  expectConversion("\xC3" "A", "A");
  expectConversion("\xE2\x80" "B", "B");
  expectConversion("\xF0\x9F\x98" "C", "C");
  expectConversion("\xC3" "ü", "\xFC");
}

void test_overlong_and_invalid_sequences_are_dropped(void)
{
  expectConversion("a\xC1\x81" "b", "ab");         // overlong 'A'
  expectConversion("a\xC0\x80" "b", "ab");         // overlong NUL
  expectConversion("a\xE0\x83\xBC" "b", "ab");     // overlong u diaeresis
  expectConversion("a\xF0\x80\x83\xBC" "b", "ab"); // overlong u diaeresis
  expectConversion("a\xED\xA0\x80" "b", "ab");     // surrogate
  expectConversion("a\xF4\x90\x80\x80" "b", "ab"); // above U+10FFFF
  expectConversion("a\xF8\x88\x80\x80\x80" "b", "ab");
  expectConversion("a\xFE\xFF" "b", "ab");
}

void test_unsupported_characters_are_dropped(void)
{
  expectConversion("a😀b", "ab");
  expectConversion("a™ñЖ中b", "ab");
  expectConversion("a\u0080\u009F\u00ADb", "ab");
  expectConversion("a\u200B\u2009\u2010b", "ab"); // neighbours of the supported ones
  // Decomposed accent: the plain letter stays, as before.
  expectConversion("e\u0301", "e");
}

void test_output_is_bounded(void)
{
  const char *text = "aẞüb"; // Converts to 5 glyphs.
  for (std::size_t capacity = 0; capacity <= 8; ++capacity)
  {
    char buffer[10];
    std::memset(buffer, '#', sizeof(buffer));
    const std::size_t count = scroll::utf8ToGlyphText(text, 64, buffer, capacity);
    if (capacity == 0)
    {
      TEST_ASSERT_EQUAL_size_t(0, count);
    }
    else
    {
      TEST_ASSERT_LESS_THAN_size_t(capacity, count);
      TEST_ASSERT_EQUAL_CHAR('\0', buffer[count]);
    }
    for (std::size_t i = capacity; i < sizeof(buffer); ++i)
      TEST_ASSERT_EQUAL_CHAR('#', buffer[i]);
  }
}

void test_input_without_terminator_is_bounded(void)
{
  const char text[] = {'a', 'b', '\xC3', '\xBC'};
  char output[8];
  TEST_ASSERT_EQUAL_size_t(2, scroll::utf8ToGlyphText(text, 3, output, sizeof(output)));
  TEST_ASSERT_EQUAL_STRING("ab", output);
}

// Any input, valid or not: stop, stay in bounds and emit only drawable codes.
void test_arbitrary_bytes_only_give_drawable_glyphs(void)
{
  std::uint32_t random = 1;
  for (int round = 0; round < 200000; ++round)
  {
    char text[kScrollTextSize];
    char output[kScrollTextSize + 1];
    output[kScrollTextSize] = '#';
    for (char &c : text)
    {
      random = random * 1664525u + 1013904223u;
      const std::uint8_t value = static_cast<std::uint8_t>(random >> 24);
      // Mostly high bytes, so that sequences form often.
      c = static_cast<char>((random >> 16 & 3) ? (value | 0x80) : value);
    }
    text[kScrollTextSize - 1] = '\0';
    const std::size_t count =
        scroll::utf8ToGlyphText(text, sizeof(text), output, kScrollTextSize);
    if (count > std::strlen(text) || output[count] != '\0' || output[kScrollTextSize] != '#')
      TEST_FAIL_MESSAGE("output out of bounds");
    for (std::size_t i = 0; i < count; ++i)
    {
      const std::uint8_t code = static_cast<std::uint8_t>(output[i]);
      if (code == 0x7F || (code >= 0x80 && glyph(ScrollSans9pt8b, code).width == 0))
        TEST_FAIL_MESSAGE("code without a glyph");
    }
  }
}

void test_font_has_every_required_glyph(void)
{
  for (const Mapping &mapping : kMappings)
  {
    const GFXglyph &g = glyph(ScrollSans9pt8b, static_cast<std::uint8_t>(mapping.glyphs[0]));
    TEST_ASSERT_GREATER_THAN_UINT8_MESSAGE(0, g.width, mapping.utf8);
    TEST_ASSERT_GREATER_THAN_UINT8_MESSAGE(0, g.height, mapping.utf8);
    TEST_ASSERT_GREATER_THAN_UINT8_MESSAGE(0, g.xAdvance, mapping.utf8);
    bool hasInk = false;
    for (std::size_t i = 0; i < bitmapBytes(g); ++i)
      hasInk = hasInk || ScrollSans9pt8b.bitmap[g.bitmapOffset + i] != 0;
    TEST_ASSERT_TRUE_MESSAGE(hasInk, mapping.utf8);
  }
}

void test_font_offsets_are_in_range(void)
{
  TEST_ASSERT_EQUAL_UINT16(0x20, ScrollSans9pt8b.first);
  TEST_ASSERT_EQUAL_UINT16(0xFF, ScrollSans9pt8b.last);
  TEST_ASSERT_EQUAL_size_t(0xE0, sizeof(ScrollSans9pt8bGlyphs) / sizeof(GFXglyph));
  TEST_ASSERT_LESS_OR_EQUAL_size_t(0xFFFF, sizeof(ScrollSans9pt8bBitmaps));
  std::size_t used = 0;
  for (const GFXglyph &g : ScrollSans9pt8bGlyphs)
  {
    TEST_ASSERT_LESS_OR_EQUAL_size_t(sizeof(ScrollSans9pt8bBitmaps),
                                     g.bitmapOffset + bitmapBytes(g));
    used += bitmapBytes(g);
  }
  TEST_ASSERT_EQUAL_size_t(sizeof(ScrollSans9pt8bBitmaps), used);
}

void test_font_ascii_equals_adafruit_original(void)
{
  TEST_ASSERT_EQUAL_UINT16(0x20, FreeSans9pt7b.first);
  TEST_ASSERT_EQUAL_UINT16(0x7E, FreeSans9pt7b.last);
  TEST_ASSERT_EQUAL_UINT8(FreeSans9pt7b.yAdvance, ScrollSans9pt8b.yAdvance);
  for (unsigned code = 0x20; code <= 0x7E; ++code)
  {
    const GFXglyph &expected = glyph(FreeSans9pt7b, code);
    const GFXglyph &actual = glyph(ScrollSans9pt8b, code);
    TEST_ASSERT_EQUAL_UINT8(expected.width, actual.width);
    TEST_ASSERT_EQUAL_UINT8(expected.height, actual.height);
    TEST_ASSERT_EQUAL_UINT8(expected.xAdvance, actual.xAdvance);
    TEST_ASSERT_EQUAL_INT8(expected.xOffset, actual.xOffset);
    TEST_ASSERT_EQUAL_INT8(expected.yOffset, actual.yOffset);
    TEST_ASSERT_EQUAL_INT(0, std::memcmp(FreeSans9pt7b.bitmap + expected.bitmapOffset,
                                         ScrollSans9pt8b.bitmap + actual.bitmapOffset,
                                         bitmapBytes(expected)));
  }
}

// Same centring formula as initializeScrollingText(), with the tallest and
// lowest pixel of the whole font in one message.
void test_tallest_and_lowest_glyphs_fit_the_panel(void)
{
  int top = 0;
  int bottom = 0;
  for (const GFXglyph &g : ScrollSans9pt8bGlyphs)
  {
    if (g.height == 0)
      continue;
    if (g.yOffset < top)
      top = g.yOffset;
    if (g.yOffset + g.height - 1 > bottom)
      bottom = g.yOffset + g.height - 1;
  }
  const int height = bottom - top + 1;
  const int baseline = (kPanelHeight - height) / 2 - top;
  TEST_ASSERT_GREATER_OR_EQUAL_INT(0, baseline + top);
  TEST_ASSERT_LESS_THAN_INT(kPanelHeight, baseline + bottom);
}

int main(int, char **)
{
  UNITY_BEGIN();
  RUN_TEST(test_every_required_character_is_mapped);
  RUN_TEST(test_capital_sharp_s_becomes_ss);
  RUN_TEST(test_sample_messages);
  RUN_TEST(test_no_break_spaces_become_spaces);
  RUN_TEST(test_ascii_is_unchanged);
  RUN_TEST(test_empty_text);
  RUN_TEST(test_full_63_byte_messages);
  RUN_TEST(test_message_cut_inside_a_letter);
  RUN_TEST(test_every_supported_character_can_be_cut);
  RUN_TEST(test_stray_continuation_bytes_are_dropped);
  RUN_TEST(test_broken_letter_does_not_swallow_the_next_one);
  RUN_TEST(test_overlong_and_invalid_sequences_are_dropped);
  RUN_TEST(test_unsupported_characters_are_dropped);
  RUN_TEST(test_output_is_bounded);
  RUN_TEST(test_input_without_terminator_is_bounded);
  RUN_TEST(test_arbitrary_bytes_only_give_drawable_glyphs);
  RUN_TEST(test_font_has_every_required_glyph);
  RUN_TEST(test_font_offsets_are_in_range);
  RUN_TEST(test_font_ascii_equals_adafruit_original);
  RUN_TEST(test_tallest_and_lowest_glyphs_fit_the_panel);
  return UNITY_END();
}
