# German and French text in scrolling messages

Scrolling text now draws accented letters and typographic punctuation. Before,
"Grüße" scrolled as "Gre".

## What works now

- German: ä Ä ö Ö ü Ü ß. Capital ẞ is drawn as "SS".
- French: à À â Â æ Æ ç Ç é É è È ê Ê ë Ë î Î ï Ï ô Ô œ Œ ù Ù û Û ÿ Ÿ
- Quotes: “ ” „ ‘ ’ ‚ « » ‹ ›. This includes the curly apostrophe that phones type
  by default.
- Dashes – and —, the ellipsis … and the euro sign €.
- The two no-break spaces that French keyboards put next to « » ? and ! are drawn
  as a normal space.

Plain English text looks exactly the same as before.

If a message ends in the middle of a letter, that half letter is left out. Emoji
and other unsupported characters are still left out too.

## What changed in the code

- `src/core/ScrollGlyphText.cpp` turns the stored text into one byte per letter.
- `src/rendering/fonts/ScrollSans9pt8b.h` is the old font plus the new characters.
  Only the scrolling text uses it.
- `src/rendering/ScrollRenderer.cpp` converts each message once, when it starts,
  then measures and draws that same copy. This happens under the existing
  application lock, which BLE writes also hold.

The app connection, the 63-byte limit, and the saved and echoed text did not
change. They still use the original text.

It adds 2,528 bytes of flash and 64 bytes of RAM on both MatrixPortal builds.

## Font source and licence

- **Plain letters:** copied from `FreeSans9pt7b.h` in Adafruit GFX 1.13.0.
- **New characters:** made from `FreeSans.ttf` in GNU FreeFont, release 20120503,
  from <https://ftp.gnu.org/gnu/freefont/freefont-ttf-20120503.zip>. Zip SHA-256:
  `7c85baf1bf82a1a1845d1322112bc6ca982221b484e3b3925022e25b5cae89af`.
- **How:** `tools/generate_scroll_font.py`, using Adafruit's own font settings and
  FreeType 2.13.2. The command is at the top of the script. Nothing was drawn
  by hand. Making the plain letters the same way gives Adafruit's exact pixels.

GNU FreeFont is licensed under GPL version 3 or later, with an exception for
documents that embed the font. This repository is BSD 3-Clause. The exception
talks about documents and does not mention firmware, so it is not certain that it
applies here. The question is not new: the Adafruit font already in the firmware
comes from the same GNU font. **The owner accepted this on 2026-12-27.**

## Tests

`pio test -e native2_windows` covers every character above, plain text, full-length
and cut-off messages, broken text, and the font data itself. The font test
compares the plain letters with a copy of the Adafruit original.

By calculation, the tallest and lowest characters together need 20 of the panel's
32 rows, so nothing should be cut off.

## Still to check on a real visor

Nobody has tried this on a real visor yet. The owner still has to do this test.

- Send "Grüße", "C’est l’été", "ÄÉÜ çÇ" and "„Hallo“ – 5 €…" from the app. Check
  that they are readable, sit well vertically and scroll fully off the edge.
- Restart the visor and check that the saved message still shows its accents.
- Check that the app shows the same text back.
