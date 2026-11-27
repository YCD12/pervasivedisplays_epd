// Drawing styles adapted from the upstream PDLS Common_* examples by Rei Vilo
// and Pervasive Displays. See docs/E2B98JS0B5_ESP32S3.md for source references.
// Every renderer only draws into the framebuffer; the sketch refreshes once.
#pragma once
#include "B98OfficialImage.h"

namespace B98Gallery
{
static const uint8_t pageCount = 8;
static const char * const names[] = {
    "Display overview", "Fonts and text", "Geometric forms", "Colour palette",
    "Four orientations", "Pixel patterns", "Official 12-inch artwork", "Shelf label"
};

inline const char * name(uint8_t page) { return page >= 1 && page <= pageCount ? names[page - 1] : "Test card"; }

inline void start(Screen_EPD_EXT3 & s, const String & title, const String & subtitle)
{
    s.setOrientation(0);
    s.clear(myColours.white);
    s.setFontSolid(false);
    s.setPenSolid(true);
    s.dRectangle(0, 0, s.screenSizeX(), 82, myColours.black);
    s.dRectangle(s.screenSizeX() - 14, 0, 14, 82, myColours.red);
    s.selectFont(Font_Terminal16x24);
    s.gText(24, 16, title, myColours.white);
    s.selectFont(Font_Terminal8x12);
    s.gText(24, 54, subtitle, myColours.white);
}

inline void finish(Screen_EPD_EXT3 & s, uint8_t page)
{
    s.setOrientation(0);
    s.setPenSolid(false);
    s.line(24, 716, 936, 716, myColours.red);
    s.selectFont(Font_Terminal8x12);
    s.gText(24, 734, formatString("%i / %i   %s", page, pageCount, name(page)), myColours.black);
    s.gText(544, 734, "1-8 select | n/p next/prev | ? help", myColours.black);
}

inline void digits(Screen_EPD_EXT3 & s, uint16_t x, uint16_t y, const char * text, uint8_t scale, uint16_t colour)
{
    static const uint8_t segments[] = {0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
    const uint16_t w = 64 * scale, h = 112 * scale, t = 8 * scale;
    s.setPenSolid(true);
    for (; *text; ++text)
    {
        if (*text == '.') { s.dRectangle(x, y + h - t, t, t, colour); x += 20 * scale; continue; }
        if (*text < '0' || *text > '9') continue;
        const uint8_t mask = segments[*text - '0'];
        if (mask & 1) s.dRectangle(x + t, y, w - 2 * t, t, colour);
        if (mask & 2) s.dRectangle(x + w - t, y + t, t, h / 2 - t, colour);
        if (mask & 4) s.dRectangle(x + w - t, y + h / 2 + t / 2, t, h / 2 - 3 * t / 2, colour);
        if (mask & 8) s.dRectangle(x + t, y + h - t, w - 2 * t, t, colour);
        if (mask & 16) s.dRectangle(x, y + h / 2 + t / 2, t, h / 2 - 3 * t / 2, colour);
        if (mask & 32) s.dRectangle(x, y + t, t, h / 2 - t, colour);
        if (mask & 64) s.dRectangle(x + t, y + h / 2 - t / 2, w - 2 * t, t, colour);
        x += w + 12 * scale;
    }
}

inline void overview(Screen_EPD_EXT3 & s)
{
    start(s, "PERVASIVE DISPLAYS / BWR SHOWCASE", "Common_WhoAmI - one complete image across both controllers");
    digits(s, 40, 130, "12.0", 2, myColours.black);
    s.selectFont(Font_Terminal12x16);
    s.gText(48, 382, "INCH / ELECTRONIC PAPER", myColours.red);
    s.setPenSolid(true);
    s.dRectangle(600, 122, 312, 284, myColours.red);
    s.selectFont(Font_Terminal16x24);
    s.gText(628, 150, "BLACK", myColours.white);
    s.gText(628, 190, "WHITE", myColours.white);
    s.gText(628, 230, "RED", myColours.white);
    s.selectFont(Font_Terminal12x16);
    s.gText(628, 300, formatString("%i x %i", s.screenSizeX(), s.screenSizeY()), myColours.white);
    s.gText(628, 344, "ESP32-S3", myColours.white);
    const char * labels[] = {"PANEL", "PROTOCOL", "UPDATE", "CONNECTION"};
    const char * values[] = {"E2B98JS0B5 / measured hardware", "A8 / G2.1 / panel OTP", "GLOBAL / about 48 seconds", "SCK12  SDIO11  CS10  DC7  RST8  BUSY6"};
    for (uint8_t i = 0; i < 4; ++i)
    {
        s.selectFont(Font_Terminal8x12);
        s.gText(40, 452 + i * 44, labels[i], myColours.red);
        s.selectFont(Font_Terminal12x16);
        s.gText(208, 448 + i * 44, values[i], myColours.black);
    }
    s.setPenSolid(true);
    for (uint8_t i = 0; i < 12; ++i)
        s.dRectangle(40 + i * 74, 650, 58, 28, i % 3 == 0 ? myColours.black : i % 3 == 1 ? myColours.red : myColours.grey);
    finish(s, 1);
}

inline void fonts(Screen_EPD_EXT3 & s)
{
    start(s, "FONTS / TEXT", "Adapted from Common_Fonts and Common_Text");
    const uint8_t fonts[] = {Font_Terminal6x8, Font_Terminal8x12, Font_Terminal12x16, Font_Terminal16x24};
    const char * labels[] = {"Terminal 6 x 8", "Terminal 8 x 12", "Terminal 12 x 16", "Terminal 16 x 24"};
    const uint16_t rows[] = {116, 208, 312, 436};
    for (uint8_t i = 0; i < 4; ++i)
    {
        s.selectFont(Font_Terminal12x16);
        s.gText(32, rows[i], labels[i], myColours.red);
        s.selectFont(fonts[i]);
        s.gText(32, rows[i] + 34, "The quick brown fox jumps over the lazy dog. 0123456789", myColours.black);
    }
    s.selectFont(Font_Terminal8x12);
    for (uint8_t code = 32; code < 127; ++code)
        s.gText(32 + ((code - 32) % 16) * 56, 564 + ((code - 32) / 16) * 21,
            formatString("%02X:%c", code, code), code % 2 ? myColours.black : myColours.red);
    finish(s, 2);
}

inline void card(Screen_EPD_EXT3 & s, uint16_t x, uint16_t y, const char * label)
{
    s.setPenSolid(false);
    s.dRectangle(x, y, 288, 252, myColours.black);
    s.selectFont(Font_Terminal12x16);
    s.gText(x + 14, y + 14, label, myColours.red);
}

inline void forms(Screen_EPD_EXT3 & s)
{
    start(s, "GEOMETRIC FORMS", "Adapted from Common_Forms - filled and outlined primitives");
    card(s, 24, 114, "RECTANGLES");
    s.setPenSolid(true); s.dRectangle(58, 176, 130, 126, myColours.black);
    s.setPenSolid(false); s.dRectangle(134, 214, 140, 116, myColours.red);
    card(s, 336, 114, "TRIANGLES");
    s.setPenSolid(true); s.triangle(480, 170, 380, 326, 580, 326, myColours.lightRed);
    s.setPenSolid(false); s.triangle(480, 192, 408, 310, 552, 310, myColours.black);
    card(s, 648, 114, "CIRCLES");
    s.setPenSolid(true); s.circle(762, 248, 64, myColours.grey);
    s.setPenSolid(false); s.circle(822, 248, 72, myColours.red);
    card(s, 24, 396, "LINES");
    for (uint16_t i = 0; i <= 12; ++i)
        s.line(48, 620, 56 + i * 18, 452, i % 2 ? myColours.black : myColours.red);
    card(s, 336, 396, "WIREFRAME");
    const uint16_t points[][2] = {{386,476},{504,476},{504,596},{386,596},{444,444},{562,444},{562,564},{444,564}};
    const uint8_t edges[][2] = {{0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7}};
    for (uint8_t i = 0; i < 12; ++i)
        s.line(points[edges[i][0]][0], points[edges[i][0]][1], points[edges[i][1]][0], points[edges[i][1]][1], i < 4 ? myColours.black : myColours.red);
    card(s, 648, 396, "NESTED FRAMES");
    s.setPenSolid(false);
    for (uint16_t i = 0; i < 5; ++i)
        s.dRectangle(674 + 17 * i, 452 + 15 * i, 236 - 34 * i, 164 - 30 * i, i % 2 ? myColours.red : myColours.black);
    finish(s, 3);
}

inline void palette(Screen_EPD_EXT3 & s)
{
    start(s, "COLOUR PALETTE", "Adapted from Common_Colours - pigment colours and pixel patterns");
    const uint16_t colours[] = {myColours.lightRed, myColours.red, myColours.darkRed, myColours.white, myColours.grey, myColours.black};
    const char * labels[] = {"LIGHT RED", "RED", "DARK RED", "WHITE", "GREY", "BLACK"};
    const char * notes[] = {"White / red pattern", "Native pigment", "Black / red pattern", "Native pigment", "Black / white pattern", "Native pigment"};
    for (uint8_t i = 0; i < 6; ++i)
    {
        const uint16_t x = 24 + (i % 3) * 312, y = 122 + (i / 3) * 280;
        s.setPenSolid(true); s.dRectangle(x + 8, y + 8, 272, 172, colours[i]);
        s.setPenSolid(false); s.dRectangle(x + 8, y + 8, 272, 172, myColours.black);
        s.selectFont(Font_Terminal12x16); s.gText(x + 8, y + 194, labels[i], myColours.black);
        s.selectFont(Font_Terminal8x12); s.gText(x + 8, y + 224, notes[i], myColours.red);
    }
    finish(s, 4);
}

inline void orientations(Screen_EPD_EXT3 & s)
{
    start(s, "FOUR ORIENTATIONS", "Adapted from Common_Orientation - all four rotations in one refresh");
    s.selectFont(Font_Terminal12x16);
    for (uint8_t i = 0; i < 4; ++i)
    {
        s.setOrientation(i);
        s.gText(120, 130, formatString("ORIENTATION %i / %i DEG", i, i * 90), i % 2 ? myColours.red : myColours.black);
    }
    s.setOrientation(0); s.setPenSolid(false);
    s.circle(480, 416, 178, myColours.black);
    s.circle(480, 416, 146, myColours.red);
    s.line(480, 204, 480, 628, myColours.black);
    s.line(268, 416, 692, 416, myColours.red);
    s.setPenSolid(true);
    s.triangle(480, 196, 466, 224, 494, 224, myColours.black);
    s.triangle(704, 416, 676, 402, 676, 430, myColours.red);
    s.dRectangle(438, 392, 84, 48, myColours.white);
    s.selectFont(Font_Terminal16x24); s.gText(454, 404, "BWR", myColours.red);
    finish(s, 5);
}

inline void pixels(Screen_EPD_EXT3 & s)
{
    start(s, "PIXELS / CONTROLLER SEAM", "Fine stripes, checkerboards and patterns crossing x=480");
    const char * labels[] = {"1 PX VERTICAL", "1 PX HORIZONTAL", "1 PX RED CHECKER", "2 / 4 / 8 PX", "ACROSS BOTH HALVES", "DIAGONALS"};
    for (uint8_t n = 0; n < 6; ++n)
    {
        const uint16_t x0 = 24 + (n % 3) * 312, y0 = 114 + (n / 3) * 280;
        card(s, x0, y0, labels[n]);
        for (uint16_t y = 0; y < 144; ++y)
            for (uint16_t x = 0; x < 256; ++x)
            {
                uint16_t c = myColours.white;
                if (n == 0) c = x % 2 ? myColours.white : myColours.black;
                if (n == 1) c = y % 2 ? myColours.white : myColours.black;
                if (n == 2) c = (x + y) % 2 ? myColours.white : myColours.red;
                if (n == 3) { const uint8_t step = y < 48 ? 2 : y < 96 ? 4 : 8; c = (x / step + y / step) % 2 ? myColours.white : myColours.black; }
                if (n == 4) { const uint8_t k = (x / 8 + y / 8) % 3; c = k == 0 ? myColours.black : k == 1 ? myColours.red : myColours.white; }
                if (n == 5) c = (x + y) % 16 < 3 ? myColours.red : (x + 144 - y) % 16 < 3 ? myColours.black : myColours.white;
                s.point(x0 + 16 + x, y0 + 62 + y, c);
            }
    }
    s.line(480, 92, 480, 690, myColours.red);
    finish(s, 6);
}

inline void officialPlane(Screen_EPD_EXT3 & s, uint8_t plane)
{
    uint32_t index = 0;
    const uint16_t xOffset = (plane % 2) * 480;
    const uint16_t colour = plane < 2 ? myColours.black : myColours.red;
    for (uint32_t p = B98GalleryAssets::offsets[plane]; p < B98GalleryAssets::offsets[plane + 1]; p += 3)
    {
        const uint8_t * run = &B98GalleryAssets::image[p]; // ESP32 flash is memory mapped.
        const uint16_t count = uint16_t(run[0]) | (uint16_t(run[1]) << 8);
        const uint8_t value = run[2];
        if (!value) { index += count; continue; }
        for (uint16_t j = 0; j < count; ++j, ++index)
            for (uint8_t bit = 0; bit < 8; ++bit)
                if (value & (0x80 >> bit)) s.point(xOffset + (index % 60) * 8 + bit, index / 60, colour);
    }
}

inline void official(Screen_EPD_EXT3 & s)
{
    s.setOrientation(0); s.clear(myColours.white);
    for (uint8_t plane = 0; plane < 4; ++plane) officialPlane(s, plane);
}

inline void shelfLabel(Screen_EPD_EXT3 & s)
{
    start(s, "ELECTRONIC SHELF LABEL", "Persistent-style layout inspired by Common_Persistent and the official demo");
    s.setPenSolid(false); s.dRectangle(24, 114, 548, 566, myColours.black);
    s.selectFont(Font_Terminal16x24); s.gText(48, 146, "BWR DISPLAY KIT", myColours.black);
    s.selectFont(Font_Terminal12x16); s.gText(48, 194, "12-inch / ESP32-S3 / demo product", myColours.black);
    s.gText(48, 252, "DEMO PRICE / CNY", myColours.red);
    digits(s, 48, 292, "299.00", 1, myColours.black);
    s.selectFont(Font_Terminal8x12); s.gText(48, 438, "STATIC LABEL - IMAGE RETAINED WITHOUT POWER", myColours.black);
    s.setPenSolid(true);
    for (uint16_t i = 0; i < 120; ++i)
        if ((i * 13 + i / 9) % 7 < 3) s.dRectangle(48 + i * 4, 484, 2, 110, myColours.black);
    s.selectFont(Font_Terminal8x12); s.gText(48, 618, "EPD-1200-BWR   /   SAMPLE BARCODE", myColours.black);
    s.dRectangle(600, 114, 336, 102, myColours.red);
    s.selectFont(Font_Terminal16x24); s.gText(630, 148, "IN STOCK", myColours.white);
    const char * keys[] = {"RESOLUTION", "COLOURS", "PAGE UPDATE", "HOST"};
    const char * values[] = {"960 x 768", "BLACK WHITE RED", "GLOBAL", "ESP32-S3"};
    for (uint8_t i = 0; i < 4; ++i)
    {
        s.selectFont(Font_Terminal8x12); s.gText(608, 260 + i * 76, keys[i], myColours.red);
        s.selectFont(Font_Terminal12x16); s.gText(608, 282 + i * 76, values[i], myColours.black);
    }
    s.setPenSolid(true);
    s.dRectangle(608, 600, 96, 48, myColours.black);
    s.dRectangle(720, 600, 96, 48, myColours.red);
    s.setPenSolid(false); s.dRectangle(832, 600, 96, 48, myColours.black);
    finish(s, 8);
}

inline void draw(Screen_EPD_EXT3 & s, uint8_t page)
{
    s.setOrientation(0);
    if (s.screenSizeX() != 960 || s.screenSizeY() != 768)
    {
        s.clear(myColours.white); s.selectFont(Font_Terminal8x12);
        s.gText(16, 24, "Gallery requires the full 960x768 profile.", myColours.red);
        return;
    }
    switch (page)
    {
        case 1: overview(s); break;
        case 2: fonts(s); break;
        case 3: forms(s); break;
        case 4: palette(s); break;
        case 5: orientations(s); break;
        case 6: pixels(s); break;
        case 7: official(s); break;
        case 8: shelfLabel(s); break;
    }
    s.setOrientation(0);
}
} // namespace B98Gallery
