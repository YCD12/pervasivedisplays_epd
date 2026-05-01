///
/// @file Official_Showcase_ESP32S3_741CS086.ino
/// @brief Official-style showcase for the 7.41" EPD 741CS086 on ESP32-S3
///
/// @details Collects the official Common examples into one ESP32-S3 demo:
/// * WhoAmI
/// * Text
/// * Fonts
/// * Forms
/// * Colours
/// * Orientation
/// * Persistent
/// * Speed
/// * Panel diagnostics
///
/// @note Wiring assumptions
/// * ESP32-S3 default SPI: SCK=12, MOSI=11
/// * Driver BUSY -> GPIO6
/// * Driver D/C  -> GPIO7
/// * Driver RES  -> GPIO8
/// * Driver CS   -> GPIO10
/// * MISO is not required
///

#include "PDLS_EXT3_Basic_Global.h"
#include "hV_HAL_Peripherals.h"

const pins_t myBoard =
{
    .panelBusy = 6,
    .panelDC = 7,
    .panelReset = 8,
    .flashCS = NOT_CONNECTED,
    .panelCS = 10,
    .panelCSS = NOT_CONNECTED,
    .flashCSS = NOT_CONNECTED,
    .touchInt = NOT_CONNECTED,
    .touchReset = NOT_CONNECTED,
    .panelPower = NOT_CONNECTED,
    .cardCS = NOT_CONNECTED,
    .cardDetect = NOT_CONNECTED,
};

Screen_EPD_EXT3 myScreen(eScreen_EPD_741_CS_08, myBoard);

void waitCountdown(uint8_t seconds)
{
    for (uint8_t i = seconds; i > 0; i--)
    {
        mySerial.print(formatString(" > next page in %i s  \r", i));
        delay(1000);
    }
    mySerial.print("                     \r");
    mySerial.println();
}

void drawHeader(const String & title)
{
    myScreen.setOrientation(ORIENTATION_LANDSCAPE);
    myScreen.selectFont(Font_Terminal16x24);
    myScreen.gText(16, 12, title);
    myScreen.dLine(16, 42, myScreen.screenSizeX() - 16, 42, myColours.black);
}

void pageWhoAmI()
{
    myScreen.clear(myColours.white);
    drawHeader("Who Am I");

    uint16_t x = 16;
    uint16_t y = 64;
    myScreen.selectFont(Font_Terminal12x16);
    myScreen.gText(x, y, myScreen.WhoAmI());
    y += 24;
    myScreen.gText(x, y, formatString("Size %i x %i", myScreen.screenSizeX(), myScreen.screenSizeY()));
    y += 24;
    myScreen.gText(x, y, formatString("Number %s", myScreen.screenNumber().c_str()));
    y += 24;
    myScreen.gText(x, y, formatString("PDLS %s v%i.%i.%i",
                                      SCREEN_EPD_EXT3_VARIANT,
                                      SCREEN_EPD_EXT3_RELEASE / 100,
                                      (SCREEN_EPD_EXT3_RELEASE / 10) % 10,
                                      SCREEN_EPD_EXT3_RELEASE % 10));
    y += 24;
    myScreen.setPenSolid(true);
    myScreen.dRectangle(x + 0, y, 16, 16, myColours.black);
    myScreen.setPenSolid(false);
    myScreen.dRectangle(x + 28, y, 16, 16, myColours.black);

    myScreen.selectFont(Font_Terminal8x12);
    myScreen.gText(16, myScreen.screenSizeY() - 20, "Adapted from Common_WhoAmI");
    myScreen.flush();
}

void pageText()
{
    myScreen.clear(myColours.white);
    drawHeader("Text");

    myScreen.setOrientation(ORIENTATION_LANDSCAPE);
    myScreen.selectFont(Font_Terminal8x12);

    uint16_t x = myScreen.screenSizeX();
    uint16_t y = myScreen.screenSizeY();
    uint8_t k = 0;
    String text;
    uint16_t dx = 0;

    for (uint8_t i = 1; i < 17; i++)
    {
        myScreen.gText(i * x / 17, 52, formatString(".%x", (i - 1)), myColours.black);
    }
    for (uint8_t j = 2; j < 16; j++)
    {
        myScreen.gText(6, 52 + (j - 1) * (y - 84) / 15, formatString("%x.", (j)), myColours.black);
    }

    for (uint16_t i = 1; i < 17; i++)
    {
        for (uint8_t j = 2; j < 16; j++)
        {
            k = (i - 1) + j * 16;
            text = (String)char(k);
            dx = i * x / 17 + (x / 17 - myScreen.stringSizeX(text)) / 2;
            myScreen.gText(dx, 52 + (j - 1) * (y - 84) / 15, text, myColours.black);
        }
    }

    myScreen.flush();
}

void pageFonts()
{
    myScreen.clear(myColours.white);
    drawHeader("Fonts");

    uint16_t y = 60;

    myScreen.selectFont(Font_Terminal6x8);
    myScreen.gText(16, y, "Terminal6x8  The quick brown fox 1234567890");
    y += 20;

    myScreen.selectFont(Font_Terminal8x12);
    myScreen.gText(16, y, "Terminal8x12  The quick brown fox 1234567890");
    y += 28;

    myScreen.selectFont(Font_Terminal12x16);
    myScreen.gText(16, y, "Terminal12x16");
    y += 30;
    myScreen.gText(32, y, "Display demo");
    y += 30;

    myScreen.selectFont(Font_Terminal16x24);
    myScreen.gText(16, y, "Terminal16x24");
    y += 40;
    myScreen.gText(32, y, "741-CS-08");

    myScreen.flush();
}

void pageColours()
{
    myScreen.clear(myColours.white);
    drawHeader("Colours");

    myScreen.setOrientation(ORIENTATION_LANDSCAPE);

    uint16_t x0, y0, dx, dy, maxSize;
    maxSize = hV_HAL_min((myScreen.screenSizeX() * 10 / 50), (myScreen.screenSizeY() * 10 / 35));
    dx = (myScreen.screenSizeX() - maxSize * 50 / 10) / 2;
    dy = 52 + (myScreen.screenSizeY() - 52 - maxSize * 35 / 10) / 2;

    myScreen.setPenSolid();
    myScreen.selectFont(Font_Terminal6x8);

    x0 = dx + maxSize / 2;
    y0 = dy + maxSize / 2;
    myScreen.dRectangle(x0, y0, maxSize, maxSize, myColours.lightRed);
    myScreen.gText(x0, y0 + maxSize + 6, "light");

    x0 = dx + maxSize * 4 / 2;
    y0 = dy + maxSize / 2;
    myScreen.dRectangle(x0, y0, maxSize, maxSize, myColours.red);
    myScreen.gText(x0, y0 + maxSize + 6, "red");

    x0 = dx + maxSize * 7 / 2;
    y0 = dy + maxSize / 2;
    myScreen.dRectangle(x0, y0, maxSize, maxSize, myColours.darkRed);
    myScreen.gText(x0, y0 + maxSize + 6, "dark");

    x0 = dx + maxSize / 2;
    y0 = dy + maxSize * 4 / 2;
    myScreen.dRectangle(x0, y0, maxSize, maxSize, myColours.white);
    myScreen.gText(x0, y0 + maxSize + 6, "white");

    x0 = dx + maxSize * 4 / 2;
    y0 = dy + maxSize * 4 / 2;
    myScreen.dRectangle(x0, y0, maxSize, maxSize, myColours.grey);
    myScreen.gText(x0, y0 + maxSize + 6, "grey");

    x0 = dx + maxSize * 7 / 2;
    y0 = dy + maxSize * 4 / 2;
    myScreen.dRectangle(x0, y0, maxSize, maxSize, myColours.black);
    myScreen.gText(x0, y0 + maxSize + 6, "black");

    myScreen.selectFont(Font_Terminal8x12);
    myScreen.gText(16, myScreen.screenSizeY() - 20, "On BW panels, red shades collapse to monochrome patterns");
    myScreen.flush();
}

void pageForms()
{
    myScreen.clear(myColours.white);
    drawHeader("Forms");

    uint16_t x = myScreen.screenSizeX();
    uint16_t y = myScreen.screenSizeY();

    myScreen.setPenSolid(false);
    myScreen.dRectangle(20, 56, x - 40, y - 96, myColours.black);
    myScreen.dLine(20, 56, x - 20, y - 40, myColours.black);
    myScreen.dLine(20, y - 40, x - 20, 56, myColours.black);

    myScreen.setPenSolid(true);
    myScreen.circle(110, 170, 56, myColours.grey);
    myScreen.dRectangle(200, 110, 120, 120, myColours.black);
    myScreen.triangle(380, 90, 450, 220, 320, 220, myColours.grey);
    myScreen.dRectangle(80, 300, 120, 160, myColours.grey);
    myScreen.circle(260, 380, 74, myColours.black);
    myScreen.triangle(390, 300, 454, 460, 326, 460, myColours.black);

    myScreen.selectFont(Font_Terminal8x12);
    myScreen.gText(26, y - 26, "rectangle  line  circle  triangle  grey fill");

    myScreen.flush();
}

void pageOrientation()
{
    myScreen.clear(myColours.white);
    drawHeader("Orientation");

    myScreen.selectFont(Font_Terminal12x16);
    const uint16_t anchor = 48;

    myScreen.setOrientation(0);
    myScreen.gText(anchor, anchor, "Orientation 0");

    myScreen.setOrientation(1);
    myScreen.gText(anchor, anchor, "Orientation 1");

    myScreen.setOrientation(2);
    myScreen.gText(anchor, anchor, "Orientation 2");

    myScreen.setOrientation(3);
    myScreen.gText(anchor, anchor, "Orientation 3");

    myScreen.setOrientation(ORIENTATION_LANDSCAPE);
    myScreen.selectFont(Font_Terminal8x12);
    myScreen.setPenSolid(false);
    myScreen.dRectangle(anchor - 8, anchor - 8, 88, 40, myColours.black);
    myScreen.gText(120, 380, "The same text anchor is drawn in all 4 rotations");
    myScreen.gText(120, 400, "This page is adapted from Common_Orientation");

    myScreen.flush();
}

void pagePersistent()
{
    myScreen.clear(myColours.white);
    drawHeader("Persistent");

    myScreen.setOrientation(ORIENTATION_LANDSCAPE);
    myScreen.selectFont(Font_Terminal8x12);
    uint16_t dy = myScreen.characterSizeY();
    uint16_t y = 64;

    myScreen.gText(16, y, myScreen.WhoAmI());
    y += dy + 4;
    myScreen.gText(16, y, formatString("%i x %i", myScreen.screenSizeX(), myScreen.screenSizeY()));
    y += dy + 4;
    myScreen.gText(16, y, formatString("PDLS %s v%i.%i.%i",
                                       SCREEN_EPD_EXT3_VARIANT,
                                       SCREEN_EPD_EXT3_RELEASE / 100,
                                       (SCREEN_EPD_EXT3_RELEASE / 10) % 10,
                                       SCREEN_EPD_EXT3_RELEASE % 10));
    y += dy + 18;

    myScreen.selectFont(Font_Terminal6x8);
    myScreen.gText(16, y, "Persistent page from Common_Persistent");
    y += 16;
    myScreen.gText(16, y, "Useful for a static label or unplug-and-keep display");
    y += 16;
    myScreen.gText(16, y, "If needed, clear with white and flush later");
    myScreen.flush();
}

void pageSpeed()
{
    myScreen.clear(myColours.white);
    drawHeader("Speed");
    myScreen.setOrientation(ORIENTATION_LANDSCAPE);

    uint16_t x = myScreen.screenSizeX();
    uint16_t y = myScreen.screenSizeY();
    uint16_t half = (y - 52) / 2;
    uint16_t dx = 0;
    uint16_t dy = 0;
    uint32_t chrono = 0;
    String text = "";

    myScreen.selectFont(Font_Terminal12x16);

    dy = 52 + (half - myScreen.characterSizeY()) / 2;
    text = myScreen.WhoAmI() + " - " + String(SCREEN_EPD_EXT3_RELEASE);
    dx = (x - myScreen.stringSizeX(text)) / 2;
    myScreen.gText(dx, dy, text);
    myScreen.dRectangle(0, 52, x, half, myColours.black);

    chrono = millis();
    myScreen.flush();
    chrono = millis() - chrono;

    myScreen.selectFont(Font_Terminal12x16);
    dy = 52 + half + (half - myScreen.characterSizeY()) / 2;
    text = formatString("Global update = %lu ms", chrono);
    dx = (x - myScreen.stringSizeX(text)) / 2;
    myScreen.gText(dx, dy, text);
    myScreen.dRectangle(0, 52 + half, x, half, myColours.black);
    myScreen.flush();
}

void pageDiagnosticWhite()
{
    mySerial.println("Diagnostic: full white");
    myScreen.clear(myColours.white);
    myScreen.flush();
}

void pageDiagnosticBlack()
{
    mySerial.println("Diagnostic: full black");
    myScreen.clear(myColours.black);
    myScreen.flush();
}

void pageDiagnosticBorder()
{
    myScreen.clear(myColours.white);
    drawHeader("Panel Border");
    myScreen.setOrientation(ORIENTATION_LANDSCAPE);
    myScreen.setPenSolid(false);

    uint16_t x = myScreen.screenSizeX();
    uint16_t y = myScreen.screenSizeY();

    myScreen.dRectangle(0, 0, x, y, myColours.black);
    myScreen.dRectangle(8, 8, x - 16, y - 16, myColours.black);
    myScreen.dRectangle(24, 52, x - 48, y - 76, myColours.black);

    myScreen.selectFont(Font_Terminal8x12);
    myScreen.gText(28, 60, "TL");
    myScreen.gText(x - 44, 60, "TR");
    myScreen.gText(28, y - 28, "BL");
    myScreen.gText(x - 44, y - 28, "BR");
    myScreen.gText(120, y - 20, "If fixed edge bars remain, compare them with these borders");
    myScreen.flush();
}

void pageDiagnosticChecker()
{
    myScreen.clear(myColours.white);
    drawHeader("Panel Checker");
    myScreen.setOrientation(ORIENTATION_LANDSCAPE);
    myScreen.setPenSolid(true);

    const uint16_t originX = 40;
    const uint16_t originY = 80;
    const uint16_t cell = 40;
    const uint8_t cols = 10;
    const uint8_t rows = 6;

    for (uint8_t row = 0; row < rows; row++)
    {
        for (uint8_t col = 0; col < cols; col++)
        {
            uint16_t colour = ((row + col) % 2 == 0) ? myColours.black : myColours.white;
            myScreen.dRectangle(originX + col * cell, originY + row * cell, cell, cell, colour);
        }
    }

    myScreen.setPenSolid(false);
    myScreen.dRectangle(originX - 1, originY - 1, cols * cell + 2, rows * cell + 2, myColours.black);
    myScreen.dRectangle(16, 56, 32, 32, myColours.black);
    myScreen.setPenSolid(true);
    myScreen.dRectangle(20, 60, 24, 24, myColours.black);

    myScreen.selectFont(Font_Terminal8x12);
    myScreen.gText(40, 340, "Top-left 32x32 marker checks first rows and columns");
    myScreen.gText(40, 360, "Checkerboard helps spot weak refresh and edge-waveform issues");
    myScreen.flush();
}

void showPage(const char * label, void (*page)(), uint8_t seconds = 8)
{
    mySerial.println(label);
    page();
    waitCountdown(seconds);
}

void setup()
{
    mySerial.begin(115200);
    delay(500);
    mySerial.println();
    mySerial.println("=== Official_Showcase_ESP32S3_741CS086");
    mySerial.println("=== " __DATE__ " " __TIME__);
    mySerial.println();

    mySerial.println("begin");
    myScreen.begin();
    mySerial.println(formatString("%s %ix%i", myScreen.WhoAmI().c_str(), myScreen.screenSizeX(), myScreen.screenSizeY()));

    showPage("pageWhoAmI", pageWhoAmI);
    showPage("pageText", pageText);
    showPage("pageFonts", pageFonts);
    showPage("pageColours", pageColours);
    showPage("pageForms", pageForms);
    showPage("pageOrientation", pageOrientation);
    showPage("pagePersistent", pagePersistent, 4);
    showPage("pageSpeed", pageSpeed);
    showPage("pageDiagnosticWhite", pageDiagnosticWhite, 4);
    showPage("pageDiagnosticBlack", pageDiagnosticBlack, 4);
    showPage("pageDiagnosticBorder", pageDiagnosticBorder, 6);
    showPage("pageDiagnosticChecker", pageDiagnosticChecker, 6);

    mySerial.println("regenerate");
    myScreen.regenerate();
    mySerial.println("demo complete");
}

void loop()
{
    delay(1000);
}
