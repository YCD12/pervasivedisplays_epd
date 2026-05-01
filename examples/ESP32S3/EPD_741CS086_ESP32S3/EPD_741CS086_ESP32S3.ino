///
/// @file EPD_741CS086_ESP32S3.ino
/// @brief Minimal bring-up example for the 7.41" EPD 741CS086 on ESP32-S3
///
/// @details Project Pervasive Displays Library Suite
/// @n Based on highView technology
///
/// @note Wiring assumptions
/// * ESP32-S3 default SPI: SCK=12, MOSI=11
/// * Driver BUSY -> GPIO6
/// * EXT3 DC    -> GPIO7
/// * EXT3 RESET -> GPIO8
/// * Driver CS   -> GPIO10
/// * MISO is not required
/// * External flash/SRAM CS is not used
///

#include "PDLS_EXT3_Basic_Global.h"

// Wiring for the driver board shown in the photo.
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

void drawBootScreen()
{
    myScreen.clear(myColours.white);
    myScreen.setOrientation(ORIENTATION_LANDSCAPE);
    myScreen.selectFont(Font_Terminal16x24);

    uint16_t x = 16;
    uint16_t y = 24;
    uint16_t dy = myScreen.characterSizeY() + 8;

    myScreen.gText(x, y, "ESP32-S3");
    y += dy;
    myScreen.gText(x, y, "EPD 741CS086");
    y += dy;
    myScreen.gText(x, y, myScreen.screenNumber());
    y += dy;
    myScreen.gText(x, y, formatString("%ix%i", myScreen.screenSizeX(), myScreen.screenSizeY()));
    y += dy;
    myScreen.gText(x, y, "PDLS Basic Global");

    myScreen.flush();
}

void drawDiagnosticWhite()
{
    mySerial.println("Diagnostic: full white");
    myScreen.clear(myColours.white);
    myScreen.flush();
}

void drawDiagnosticBlack()
{
    mySerial.println("Diagnostic: full black");
    myScreen.clear(myColours.black);
    myScreen.flush();
}

void drawDiagnosticBorder()
{
    mySerial.println("Diagnostic: border");
    myScreen.clear(myColours.white);
    myScreen.setOrientation(ORIENTATION_LANDSCAPE);
    myScreen.selectFont(Font_Terminal8x12);
    myScreen.setPenSolid(false);

    uint16_t x = myScreen.screenSizeX();
    uint16_t y = myScreen.screenSizeY();

    myScreen.dRectangle(0, 0, x, y, myColours.black);
    myScreen.dRectangle(8, 8, x - 16, y - 16, myColours.black);
    myScreen.dRectangle(24, 24, x - 48, y - 48, myColours.black);

    myScreen.gText(28, 10, "TOP");
    myScreen.gText(4, 40, "LEFT");
    myScreen.gText(x - 36, 40, "R");
    myScreen.gText(28, y - 20, "BOTTOM");
    myScreen.flush();
}

void drawDiagnosticChecker()
{
    mySerial.println("Diagnostic: checker");
    myScreen.clear(myColours.white);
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

    // Top-left marker highlights first rows and columns.
    myScreen.setPenSolid(true);
    myScreen.dRectangle(16, 16, 24, 24, myColours.black);
    myScreen.setPenSolid(false);
    myScreen.dRectangle(12, 12, 32, 32, myColours.black);

    myScreen.selectFont(Font_Terminal8x12);
    myScreen.gText(40, 340, "Observe top and left edges after white/black/checker refresh");
    myScreen.gText(40, 360, "If fixed bars stay in place, suspect waveform or panel matching");
    myScreen.flush();
}

void setup()
{
    mySerial.begin(115200);
    delay(500);
    mySerial.println();
    mySerial.println("=== EPD_741CS086_ESP32S3");
    mySerial.println("bring-up start");

    myScreen.begin();
    drawBootScreen();
    waitCountdown(4);

    drawDiagnosticWhite();
    waitCountdown(4);

    drawDiagnosticBlack();
    waitCountdown(4);

    drawDiagnosticBorder();
    waitCountdown(6);

    drawDiagnosticChecker();

    mySerial.println("bring-up done");
}

void loop()
{
    delay(1000);
}
