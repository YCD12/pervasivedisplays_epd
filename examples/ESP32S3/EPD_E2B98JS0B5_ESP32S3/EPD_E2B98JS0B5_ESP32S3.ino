// E2B98JS0B5, 11.98-inch / nominal 12-inch, 960 x 768 BWR.
// Default: measured A8 / G2.1 protocol for the user's single 24-pin FPC.
// With the existing wiring, write both controllers first, then write only the
// slave with master CS HIGH. Distinct black/red halves were verified on hardware.
#include "PDLS_EXT3_Basic_Global.h"
#include "B98Gallery.h"

#if !defined(SCREEN_EPD_EXT3_RELEASE) || SCREEN_EPD_EXT3_RELEASE < 821
#error Use the updated library from this repository (8.2.1 or later).
#endif

#if !defined(ARDUINO_ARCH_ESP32) || !defined(CONFIG_IDF_TARGET_ESP32S3)
#error This example requires ESP32-S3 with default SCK=12, MOSI/SDIO=11.
#endif

// Set a GPIO only when the real adapter exposes a documented slave CS.
// Do not assign an unconnected GPIO merely to bypass the interface check.
#ifndef EPD_B98_CSS
#define EPD_B98_CSS NOT_CONNECTED
#endif
#ifndef EPD_B98_SINGLE_CS
#define EPD_B98_SINGLE_CS 0
#endif
#ifndef EPD_B98_LEGACY8
#define EPD_B98_LEGACY8 1
#endif
#ifndef EPD_B98_SLAVE_ALWAYS_SELECTED
#define EPD_B98_SLAVE_ALWAYS_SELECTED 1
#endif

const pins_t myBoard =
{
    .panelBusy = 6,
    .panelDC = 7,
    .panelReset = 8,
    .flashCS = NOT_CONNECTED,
    .panelCS = 10,
    .panelCSS = EPD_B98_SINGLE_CS ? NOT_CONNECTED : EPD_B98_CSS,
    .flashCSS = NOT_CONNECTED,
    .touchInt = NOT_CONNECTED,
    .touchReset = NOT_CONNECTED,
    .panelPower = NOT_CONNECTED,
    .cardCS = NOT_CONNECTED,
    .cardDetect = NOT_CONNECTED,
};

constexpr int8_t AMBIENT_TEMPERATURE_C = 25; // Set to the actual room temperature.
Screen_EPD_EXT3 myScreen(EPD_B98_LEGACY8 ? eScreen_EPD_B98_FS_08 : eScreen_EPD_B98_JS_0B5, myBoard, 2000000,
    EPD_B98_SLAVE_ALWAYS_SELECTED ? EPD_PanelInterface::SlaveAlwaysSelected
        : EPD_B98_SINGLE_CS ? EPD_PanelInterface::SingleCS : EPD_PanelInterface::Automatic);

uint8_t currentPage = 1;
bool automaticGallery = false;
uint8_t remainingPages = 0;
uint32_t nextPageAt = 0;
constexpr uint32_t PAGE_VIEW_TIME_MS = 8000;

void printHelp()
{
    mySerial.println("Gallery pages:");
    for (uint8_t page = 1; page <= B98Gallery::pageCount; ++page)
        mySerial.println(formatString("  %i = %s", page, B98Gallery::name(page)));
    mySerial.println("n=next, p=previous, a=one pass through pages 1-8, q=stop after current refresh");
    mySerial.println("t/0=test card, s=split halves, w=white, k=black, r=red, ?=help");
    mySerial.println("One pass pauses 8 seconds between pages and stops after page 8.");
    mySerial.println("Each page performs one global refresh; allow about 48 seconds per page.");
}

bool refreshScreen()
{
    const uint32_t start = millis();
    mySerial.println("Global BWR refresh starting...");
    const uint8_t mode = myScreen.flushMode(UPDATE_GLOBAL);
    if (!myScreen.isReady())
    {
        mySerial.println(myScreen.lastError());
        return false;
    }
    if (mode == UPDATE_NONE)
    {
        mySerial.println("Refresh skipped: temperature outside the BWR operating range.");
        return false;
    }
    mySerial.println(formatString("Refresh sequence completed in %lu ms. Inspect the physical image.", (unsigned long)(millis() - start)));
    return true;
}

bool showGalleryPage(uint8_t page)
{
    currentPage = page;
    mySerial.println(formatString("Gallery %i/%i: %s", page, B98Gallery::pageCount, B98Gallery::name(page)));
    B98Gallery::draw(myScreen, page);
    return refreshScreen();
}

void stopGallery()
{
    automaticGallery = false;
    remainingPages = 0;
}

void startGallery()
{
    automaticGallery = true;
    remainingPages = B98Gallery::pageCount;
    currentPage = 0;
    nextPageAt = millis();
    mySerial.println("Starting one gallery pass. Send q to stop after the current refresh.");
}

void drawTestCard()
{
    myScreen.clear(myColours.white);
    myScreen.setOrientation(0); // Native 960x768; controller seam is x=480.
    const uint16_t width = myScreen.screenSizeX();
    const uint16_t height = myScreen.screenSizeY();
    myScreen.selectFont(Font_Terminal16x24);
    myScreen.gText(24, 24, "ESP32-S3 / E2B98JS0B5", myColours.black);
    myScreen.gText(24, 64, formatString("%i x %i / BLACK WHITE RED", width, height), myColours.red);

    myScreen.setPenSolid(true);
    myScreen.dRectangle(24, 140, width / 3 - 24, 160, myColours.black);
    myScreen.dRectangle(2 * width / 3, 140, width / 3 - 24, 160, myColours.red);
    myScreen.gText(48, 200, "BLACK", myColours.white);
    myScreen.gText(width / 3 + 32, 200, "WHITE", myColours.black);
    myScreen.gText(2 * width / 3 + 24, 200, "RED", myColours.white);

    // Alternating colours cross the centre and exercise both image planes.
    for (uint16_t y = 360; y < height - 80; y += 48)
    {
        for (uint16_t x = 24; x + 48 < width - 24; x += 48)
        {
            const uint8_t colour = ((x / 48) + (y / 48)) % 3;
            myScreen.dRectangle(x, y, 40, 40,
                colour == 0 ? myColours.black : colour == 1 ? myColours.red : myColours.white);
        }
    }
    myScreen.setPenSolid(false);
    myScreen.dRectangle(0, 0, width, height, myColours.black);
    myScreen.dRectangle(8, 8, width - 16, height - 16, myColours.red);
    myScreen.selectFont(Font_Terminal8x12);
    myScreen.gText(12, 12, "TL", myColours.black);
    myScreen.gText(width - 28, 12, "TR", myColours.red);
    myScreen.gText(12, height - 24, "BL", myColours.black);
    myScreen.gText(width - 28, height - 24, "BR", myColours.red);
    myScreen.gText(24, height - 40, "Check all four edges, both halves, and all three colours.");
}

void drawSplitHalves()
{
    myScreen.setOrientation(0);
    myScreen.clear(myColours.white);
    myScreen.setPenSolid(true);
    const uint16_t width = myScreen.screenSizeX();
    const uint16_t height = myScreen.screenSizeY();
    myScreen.dRectangle(0, 0, width / 2, height, myColours.black);
    myScreen.dRectangle(width / 2, 0, width - width / 2, height, myColours.red);
    myScreen.selectFont(Font_Terminal16x24);
    myScreen.gText(32, 32, "LEFT / BLACK", myColours.white);
    myScreen.gText(width / 2 + 32, 32, "RIGHT / RED", myColours.white);
}

void setup()
{
    mySerial.begin(115200);
    delay(1500);
    mySerial.println("\n=== EPD_E2B98JS0B5_ESP32S3 ===");
    mySerial.println(EPD_B98_LEGACY8 ? "OTP protocol: legacy A8 / G2.1 (measured hardware)" : "OTP protocol: B9 / DRIVER_B");
    mySerial.println(EPD_B98_SLAVE_ALWAYS_SELECTED ? "Experimental: slave CS assumed LOW; write both, then slave with master CS HIGH."
        : EPD_B98_SINGLE_CS ? (EPD_B98_LEGACY8 ? "Single CS: 480x768 diagnostic image; repeated halves observed on this panel."
                                                                        : "SingleCS full-frame profile: experimental, awaiting physical validation.")
                                     : "Legacy dual-controller profile: requires independently wired CS/CSS.");
    mySerial.println(formatString("Free heap: %lu; free PSRAM: %lu; buffer allocated after OTP detection",
        (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getFreePsram()));

    myScreen.begin();
    if (!myScreen.isReady())
    {
        mySerial.println(myScreen.lastError());
        mySerial.println("Save this log; EPD_B98_OTP_ESP32S3 can also probe OTP without starting a refresh.");
        return;
    }
    mySerial.println(formatString("Addressed image: %ix%i; buffer: %lu bytes; free heap now: %lu",
        myScreen.screenSizeX(), myScreen.screenSizeY(),
        (unsigned long)((uint32_t)myScreen.screenSizeX() * myScreen.screenSizeY() * myScreen.screenColourBits() / 8),
        (unsigned long)ESP.getFreeHeap()));
    myScreen.setTemperatureC(AMBIENT_TEMPERATURE_C);
    myScreen.setOrientation(0);
#if defined(EPD_B98_BOOT_NATIVE_HALVES)
    mySerial.println("Diagnostic: native half A BLACK, half B RED; tests writes with master CS HIGH.");
    myScreen.setOrientation(0);
    myScreen.clear(myColours.black);
    myScreen.setPenSolid(true);
    myScreen.dRectangle(myScreen.screenSizeX() / 2, 0, myScreen.screenSizeX() / 2, myScreen.screenSizeY(), myColours.red);
    refreshScreen();
#elif defined(EPD_B98_BOOT_BLACK)
    mySerial.println("Diagnostic: solid BLACK in the accessible controller window");
    myScreen.clear(myColours.black);
    refreshScreen();
#else
    mySerial.println("Automatic startup gallery: pages 1-8, no serial input required.");
    startGallery();
#endif
    printHelp();
}

bool isCommand(char command)
{
    return (command >= '1' && command <= '8') ||
        command == '0' || command == 't' || command == 's' || command == 'w' ||
        command == 'k' || command == 'r' || command == 'n' || command == 'p' ||
        command == 'a' || command == 'q' || command == '?';
}

void handleCommand(char command)
{
    if (command == '?') { printHelp(); return; }
    if (command == 'q') { stopGallery(); mySerial.println("Automatic gallery stopped."); return; }
    if (!myScreen.isReady()) { mySerial.println(myScreen.lastError()); return; }
    if (command == 'a')
    {
        startGallery();
        return;
    }
    stopGallery();
    if (command >= '1' && command <= '8') { showGalleryPage(command - '0'); return; }
    if (command == 'n') { showGalleryPage(currentPage % B98Gallery::pageCount + 1); return; }
    if (command == 'p') { showGalleryPage(currentPage <= 1 ? B98Gallery::pageCount : currentPage - 1); return; }
    currentPage = 0;
    myScreen.setOrientation(0);
    switch (command)
    {
        case '0': case 't': drawTestCard(); break;
        case 's': drawSplitHalves(); break;
        case 'w': myScreen.clear(myColours.white); break;
        case 'k': myScreen.clear(myColours.black); break;
        case 'r': myScreen.clear(myColours.red); break;
        default: return;
    }
    refreshScreen();
}

void loop()
{
    // Ignore terminal line endings. If several commands accumulated during the
    // blocking EPD refresh, honour the latest valid command instead of queuing
    // several minutes of unintended refreshes.
    char command = 0;
    while (mySerial.available())
    {
        char candidate = mySerial.read();
        if (candidate >= 'A' && candidate <= 'Z') candidate += 'a' - 'A';
        if (isCommand(candidate)) command = candidate;
    }
    if (command) handleCommand(command);

    if (automaticGallery && int32_t(millis() - nextPageAt) >= 0)
    {
        if (!showGalleryPage(currentPage % B98Gallery::pageCount + 1))
        {
            stopGallery();
            return;
        }
        if (--remainingPages == 0)
        {
            stopGallery();
            mySerial.println("Gallery pass completed. Select another page or use ? for help.");
        }
        else nextPageAt = millis() + PAGE_VIEW_TIME_MS;
    }
    delay(20);
}
