// Read-only interface probe for the user's 24-pin, single-FPC 12-inch panel.
// Tries DRIVER_B OTP-read (0xb9), with the official DRIVER_8 OTP-read flow
// as a diagnostic fallback when the first reads are invalid.
// No image, DC/DC soft-start, OTP programming or display-refresh commands.
#include "PDLS_EXT3_Basic_Global.h"

#if !defined(ARDUINO_ARCH_ESP32) || !defined(CONFIG_IDF_TARGET_ESP32S3)
#error This example requires an ESP32-S3 board.
#endif

#if defined(ARDUINO_XIAO_ESP32S3)
static_assert(SCK == 7 && MOSI == 9, "InkSight uses XIAO D8 for SCK and D10 for SDIO");
const pins_t &boardPins = boardXiaoESP32S3_InkSight;
#else
const pins_t &boardPins = boardESP32S3DevKitC;
#endif

const uint8_t PIN_BUSY = boardPins.panelBusy;
const uint8_t PIN_DC = boardPins.panelDC;
const uint8_t PIN_RESET = boardPins.panelReset;
const uint8_t PIN_CS = boardPins.panelCS;
// Leave disconnected for the user's single-FPC panel. Set only if the actual
// adapter exposes an independently documented slave chip-select.
constexpr uint8_t PIN_CSS = NOT_CONNECTED;

void probeInput(const char * name, uint8_t pin)
{
    pinMode(pin, INPUT_PULLUP);
    delay(5);
    const int pulledUp = digitalRead(pin);
    pinMode(pin, INPUT_PULLDOWN);
    delay(5);
    const int pulledDown = digitalRead(pin);
    pinMode(pin, INPUT);
    mySerial.println(formatString("%s GPIO%i: pull-up=%i, pull-down=%i", name, pin, pulledUp, pulledDown));
}

void sendReadSetup(uint8_t command, const uint8_t * data, uint8_t size)
{
    digitalWrite(PIN_DC, LOW);
    digitalWrite(PIN_CS, LOW);
    hV_HAL_SPI3_write(command);
    digitalWrite(PIN_DC, HIGH);
    for (uint8_t i = 0; i < size; ++i) hV_HAL_SPI3_write(data[i]);
    digitalWrite(PIN_CS, HIGH);
}

uint8_t readProbeByte(uint8_t inputMode)
{
    pinMode(SCK, OUTPUT);
    pinMode(MOSI, inputMode);
    uint8_t value = 0;
    for (uint8_t bit = 0; bit < 8; ++bit)
    {
        digitalWrite(SCK, HIGH);
        delayMicroseconds(4);
        value |= digitalRead(MOSI) << (7 - bit);
        digitalWrite(SCK, LOW);
        delayMicroseconds(4);
    }
    return value;
}

bool readPanelOTP(uint8_t * otp, uint16_t byteCount = 128, uint8_t command = 0xb9, uint8_t inputMode = INPUT)
{
    hV_HAL_SPI_end();
    digitalWrite(PIN_CS, HIGH);
    if (PIN_CSS != NOT_CONNECTED) digitalWrite(PIN_CSS, HIGH);
    digitalWrite(PIN_DC, HIGH);
    digitalWrite(PIN_RESET, HIGH);
    delay(200);
    const int resetIdle = digitalRead(PIN_RESET);
    const int busyIdle = digitalRead(PIN_BUSY);
    digitalWrite(PIN_RESET, LOW);
    delay(200);
    const int resetAsserted = digitalRead(PIN_RESET);
    const int busyDuringReset = digitalRead(PIN_BUSY);
    digitalWrite(PIN_RESET, HIGH);

    const uint32_t releasedAt = millis();
    int busy = busyDuringReset;
    unsigned transitions = 0;
    uint32_t elapsed;
    do
    {
        const int level = digitalRead(PIN_BUSY);
        if (level != busy) ++transitions;
        busy = level;
        delay(1);
        elapsed = millis() - releasedAt;
    } while (elapsed < 200UL || (busy == LOW && elapsed < 3200UL));

    const int resetReleased = digitalRead(PIN_RESET);
    mySerial.println(formatString("RESET GPIO%i readback (idle/asserted/released)=%i/%i/%i",
        PIN_RESET, resetIdle, resetAsserted, resetReleased));
    mySerial.println(formatString("BUSY GPIO%i (idle/during/after)=%i/%i/%i, transitions after release=%u",
        PIN_BUSY, busyIdle, busyDuringReset, busy, transitions));
    if (resetIdle != HIGH || resetAsserted != LOW || resetReleased != HIGH)
    {
        mySerial.println("RESET GPIO readback disagrees with its output. Check the RESET connection.");
        return false;
    }
    if (busy == LOW)
    {
        mySerial.println("BUSY stayed LOW after reset. Check BUSY, RESET and 3.3V.");
        return false;
    }

    hV_HAL_SPI3_begin(); // Reads return on MOSI/SDIO, not the MISO pin.
    digitalWrite(SCK, LOW);
    if (command == 0xa8)
    {
        // Exactly the OTP-read setup used by the official legacy DRIVER_8.
        const uint8_t zero[] = {0x00};
        const uint8_t enable[] = {0x80};
        const uint8_t address[] = {0x00, 0x40};
        sendReadSetup(0xa1, zero, sizeof(zero));
        sendReadSetup(0xa7, enable, sizeof(enable));
        sendReadSetup(0xa3, address, sizeof(address));
    }
    digitalWrite(PIN_DC, LOW);
    digitalWrite(PIN_CS, LOW);
    hV_HAL_SPI3_write(command);
    delay(5);
    digitalWrite(PIN_DC, HIGH);
    const uint8_t dummy = readProbeByte(inputMode);
    for (uint16_t i = 0; i < byteCount; ++i) otp[i] = readProbeByte(inputMode);
    digitalWrite(PIN_CS, HIGH);
    pinMode(MOSI, INPUT); // Release shared SDIO when the probe has finished.

    mySerial.println(formatString("Command=%02x, input-mode=%i, dummy=%02x, BUSY=%i", command, inputMode, dummy, digitalRead(PIN_BUSY)));
    for (uint16_t row = 0; row < byteCount; row += 16)
    {
        mySerial.print(formatString("%02x:", row));
        for (uint16_t col = 0; col < 16; ++col)
            mySerial.print(formatString(" %02x", otp[row + col]));
        mySerial.println();
    }
    bool allZero = true;
    bool allFF = true;
    for (uint16_t i = 0; i < byteCount; ++i)
    {
        allZero = allZero && otp[i] == 0;
        allFF = allFF && otp[i] == 0xff;
    }
    if (allZero || allFF)
    {
        mySerial.println("Invalid uniform OTP. Check CS, SDIO direction/level shifting and FPC orientation.");
        return false;
    }
    if (command == 0xa8)
    {
        mySerial.println(formatString("Legacy OTP first byte=%02x (DRIVER_8 expects a5)", otp[0]));
        return otp[0] == 0xa5;
    }
    mySerial.println(formatString("COG type [01]=%02x; DCTL [10]=%02x; VCOM [11]=%02x", otp[1], otp[0x10], otp[0x11]));
    return true;
}

void setup()
{
    mySerial.begin(115200);
    delay(1500);
    mySerial.println("\n=== EPD_B98_OTP_ESP32S3 ===");
    mySerial.println("Read-only probe; no DC/DC start and no screen refresh.");
    mySerial.println(formatString("SCK=%i, SDIO=%i, BUSY=%i, DC=%i, RESET=%i, CS=%i", SCK, MOSI, PIN_BUSY, PIN_DC, PIN_RESET, PIN_CS));

    pinMode(PIN_BUSY, INPUT);
    pinMode(PIN_DC, OUTPUT);
    digitalWrite(PIN_CS, HIGH);
    pinMode(PIN_CS, OUTPUT);
    digitalWrite(PIN_RESET, HIGH);
    pinMode(PIN_RESET, OUTPUT);
    if (PIN_CSS != NOT_CONNECTED)
    {
        digitalWrite(PIN_CSS, HIGH);
        pinMode(PIN_CSS, OUTPUT);
    }
    probeInput("BUSY", PIN_BUSY);
    probeInput("SDIO idle (CS high)", MOSI);
    uint8_t first[128] = {0};
    uint8_t second[128] = {0};
    mySerial.println("OTP read 1:");
    const bool validFirst = readPanelOTP(first);
    mySerial.println("OTP read 2 (after another reset):");
    const bool validSecond = readPanelOTP(second);
    const bool repeatable = validFirst && validSecond && memcmp(first, second, sizeof(first)) == 0;
    mySerial.println(repeatable
        ? "OTP is nonuniform and repeatable. Save both dumps to identify the panel interface."
        : "OTP probe failed or reads differ. Resolve communication before attempting refresh.");
    if (!repeatable)
    {
        mySerial.println("Fallback: official legacy DRIVER_8 OTP read (0xa8, 80 bytes):");
        readPanelOTP(second, 80, 0xa8);
        mySerial.println("SDIO drive check: B9 read with a weak input pull-down:");
        readPanelOTP(second, 128, 0xb9, INPUT_PULLDOWN);
        mySerial.println("SDIO drive check: legacy A8 read with a weak input pull-down:");
        readPanelOTP(second, 80, 0xa8, INPUT_PULLDOWN);
    }
    mySerial.println("Probe complete. Paste the entire serial log for driver matching.");
}

void loop()
{
    delay(1000);
}
