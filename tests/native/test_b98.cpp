// These are transport simulations, not panel/waveform validation. Fixtures are
// synthetic and must never be used as calibration data on a physical panel.
#include "PDLS_EXT3_Basic_Global.h"
#include <array>
#include <deque>
#include <iostream>
#include <new>
#include <stdexcept>
#include <vector>

struct Transaction
{
    uint8_t command, selected;
    std::vector<uint8_t> data;
    bool csReleasedBeforeData;
};

struct FakePanel
{
    uint64_t clockUs = 0;
    std::array<uint8_t, 64> pins{};
    std::vector<uint8_t> writtenPins;
    std::deque<uint8_t> otp;
    std::vector<Transaction> transactions;
    std::vector<uint8_t> spi3Writes;
    bool ready = true, stickAfterRefresh = false, failAllocation = false, delayedBusy = false;
    uint64_t busyFromUs = 0, busyUntilUs = 0;
    uint32_t spiSpeed = 0;
    unsigned psramAttempts = 0;
} panel;
TestSerial Serial;

void require(bool condition, const char * message)
{
    if (!condition) throw std::runtime_error(message);
}

void * operator new[](size_t size, const std::nothrow_t &) noexcept
{
    return panel.failAllocation ? nullptr : std::malloc(size);
}
void operator delete[](void * p, const std::nothrow_t &) noexcept { std::free(p); }

uint32_t millis() { return static_cast<uint32_t>(panel.clockUs / 1000); }
void delay(uint32_t ms) { panel.clockUs += uint64_t(ms) * 1000; }
void delayMicroseconds(uint32_t us) { panel.clockUs += us; }
void pinMode(uint8_t pin, uint8_t) { require(pin < 64, "Invalid pinMode (possibly NOT_CONNECTED)"); }
void digitalWrite(uint8_t pin, uint8_t value)
{
    require(pin < 64, "Invalid digitalWrite (possibly NOT_CONNECTED)");
    panel.pins[pin] = value;
    panel.writtenPins.push_back(pin);
    if ((pin == 10 || pin == 9) && value == HIGH && !panel.transactions.empty() && panel.transactions.back().data.empty())
    {
        auto & t = panel.transactions.back();
        if ((!(t.selected & 1) || panel.pins[10] == HIGH) && (!(t.selected & 2) || panel.pins[9] == HIGH))
            t.csReleasedBeforeData = true;
    }
}
int digitalRead(uint8_t pin)
{
    if (pin != 6) return panel.pins.at(pin);
    if (panel.busyFromUs && panel.clockUs >= panel.busyFromUs && panel.clockUs < panel.busyUntilUs) return LOW;
    return panel.ready;
}
void * ps_malloc(size_t) { ++panel.psramAttempts; return nullptr; } // Exercise internal-heap fallback.
void hV_HAL_begin() {}
void hV_HAL_SPI_begin(uint32_t speed) { panel.spiSpeed = speed; }
void hV_HAL_SPI_end() {}
void hV_HAL_SPI3_begin() {}
void hV_HAL_SPI3_define(uint8_t, uint8_t) {}
void hV_HAL_SPI3_write(uint8_t value) { panel.spi3Writes.push_back(value); }
uint8_t hV_HAL_SPI3_read()
{
    require(!panel.otp.empty(), "Unexpected additional OTP read");
    const uint8_t value = panel.otp.front();
    panel.otp.pop_front();
    return value;
}
uint8_t hV_HAL_SPI_transfer(uint8_t value)
{
    const uint8_t selected = (panel.pins[10] == LOW ? 1 : 0) | (panel.pins[9] == LOW ? 2 : 0);
    require(selected != 0, "SPI sent while neither controller is selected");
    if (panel.pins[7] == LOW)
    {
        panel.transactions.push_back({value, selected, {}, false});
    }
    else
    {
        require(!panel.transactions.empty(), "SPI data before a command");
        auto & transaction = panel.transactions.back();
        require(transaction.selected == selected, "CS changed between command and data");
        transaction.data.push_back(value);
        if (transaction.command == 0x15 && value == 0x3c && panel.stickAfterRefresh) panel.ready = false;
        if (transaction.command == 0x15 && value == 0x3c && panel.delayedBusy)
        {
            panel.busyFromUs = panel.clockUs + 3000; // BUSY asserts 3 ms after the command.
            panel.busyUntilUs = panel.busyFromUs + 2000000;
        }
    }
    return 0;
}

pins_t board(bool dual = false)
{
    pins_t pins;
    std::memset(&pins, NOT_CONNECTED, sizeof(pins));
    pins.panelBusy = 6;
    pins.panelDC = 7;
    pins.panelReset = 8;
    pins.panelCS = 10;
    pins.panelCSS = dual ? 9 : NOT_CONNECTED;
    return pins;
}

std::array<uint8_t, 128> fixture(bool single = true)
{
    std::array<uint8_t, 128> otp{};
    otp[1] = 0x72; // Arbitrary nonuniform test data; not an asserted chip identity.
    otp[2] = 1;
    otp[0x0b] = 8;
    otp[0x11] = 0x19;
    otp[0x16] = single ? 119 : 59;
    otp[0x19] = 0xff;
    otp[0x1a] = 2;
    for (unsigned stage = 0; stage < 4; ++stage)
    {
        otp[0x28 + 8 * stage] = 1;
        otp[0x29 + 8 * stage] = 0x11;
        otp[0x2a + 8 * stage] = 0x22;
    }
    return otp;
}

void reset()
{
    panel = FakePanel{};
    panel.pins[9] = panel.pins[10] = HIGH;
    Serial.output.clear();
}

template<size_t N> void queueOTP(const std::array<uint8_t, N> & otp)
{
    panel.otp.push_back(0); // Dummy read
    panel.otp.insert(panel.otp.end(), otp.begin(), otp.end());
}

std::vector<Transaction> images()
{
    std::vector<Transaction> result;
    for (const auto & t : panel.transactions)
        if (t.command == 0x10 || t.command == 0x11) result.push_back(t);
    return result;
}

void testMeasuredLegacyWindow(bool single, bool slaveAlwaysSelected = false)
{
    reset();
    if (slaveAlwaysSelected) panel.pins[9] = LOW; // Physical slave CS tied to GND; no ESP GPIO controls it.
    // Read-only OTP fixture captured from the connected panel on 2026-11-27.
    // It validates addressing/transport; do not use it to calibrate other panels.
    const std::array<uint8_t, 80> otp{{
        0xa5,0x04,0x61,0x01,0x01,0x53,0x4d,0x4d,0x30,0x46,0x45,0x25,0x00,0x3b,0x00,0xc1,
        0x00,0x00,0x12,0x3b,0x00,0x14,0x00,0x3b,0x00,0x00,0xff,0x02,0x01,0x80,0x00,0xff,
        0x84,0x50,0x00,0x00,0x01,0x1f,0x9f,0x81,0x8a,0x0a,0x00,0x00,0x01,0x1f,0x9f,0x81,
        0x88,0x0a,0x02,0x00,0x01,0x7f,0xff,0x83,0x88,0x0a,0x0a,0xff,0x00,0x7f,0xff,0x81,
        0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff
    }};
    queueOTP(otp);
    queueOTP(otp);
    Screen_EPD_EXT3 screen(eScreen_EPD_B98_FS_08, board(!single && !slaveAlwaysSelected), 2000000,
        slaveAlwaysSelected ? EPD_PanelInterface::SlaveAlwaysSelected
            : single ? EPD_PanelInterface::SingleCS : EPD_PanelInterface::Automatic);
    screen.begin();
    require(screen.isReady() && panel.otp.empty(), "Measured A8 OTP failed to initialise");
    const uint16_t width = single ? 480 : 960;
    require(screen.screenSizeX() == width && screen.screenSizeY() == 768, "Measured controller window was not applied");
    const std::vector<uint8_t> setup{0xa1,0,0xa7,0x80,0xa3,0,0x40,0xa8,0xa1,0,0xa7,0x80,0xa3,0,0x40,0xa8};
    require(panel.spi3Writes == setup, "Legacy OTP read setup changed");
    screen.setOrientation(0);
    screen.clear(myColours.white);
    screen.point(0, 0, myColours.black);
    screen.point(width - 1, 0, myColours.red);
    screen.point(0, 767, myColours.red);
    screen.point(width - 1, 767, myColours.black);
    if (!single)
    {
        screen.point(479, 384, myColours.black);
        screen.point(480, 384, myColours.red);
    }
    screen.flush();
    require(screen.isReady(), "Measured legacy refresh failed");
    const auto sent = images();
    require(sent.size() == (single ? 2U : 4U), "Measured controller colour-plane upload count is incorrect");
    std::vector<uint8_t> masterBlack(46080), masterRed(46080), slaveBlack(46080), slaveRed(46080);
    masterBlack[0] = 0x80;
    masterRed[767 * 60] = 0x80;
    if (single)
    {
        masterBlack[46079] = 1;
        masterRed[59] = 1;
    }
    else
    {
        masterBlack[384 * 60 + 59] = 1;
        slaveRed[384 * 60] = 0x80;
        slaveBlack[46079] = 1;
        slaveRed[59] = 1;
    }
    const uint8_t masterSelection = slaveAlwaysSelected ? 3 : 1;
    require(sent[0].data == masterBlack && sent[1].data == masterRed
        && sent[0].selected == masterSelection && sent[1].selected == masterSelection,
        "Measured master half has incorrect pixel packing or selection");
    if (!single)
        require(sent[2].data == slaveBlack && sent[3].data == slaveRed && sent[2].selected == 2 && sent[3].selected == 2,
            "Measured slave half has incorrect pixel packing or selection");
    unsigned temperatures = 0;
    for (const auto & t : panel.transactions)
    {
        if (single) require(t.selected == 1, "Measured SingleCS sent a slave transaction");
        if (!slaveAlwaysSelected)
            require(t.csReleasedBeforeData, "Legacy command/data CS boundary does not match the vendor protocol");
        require(t.command != 0xc2 && t.command != 0x01, "Measured legacy path did not follow the vendor's omitted C2/DCTL writes");
        if (t.command == 0x45 && t.data == std::vector<uint8_t>{0x82}) ++temperatures;
    }
    require(temperatures == (single ? 1U : 2U), "Measured legacy temperature was not set for both addressed halves");
    if (slaveAlwaysSelected)
        for (uint8_t pin : panel.writtenPins) require(pin != 9, "Held-low slave mode drove an unconnected GPIO");
    const auto & tx = panel.transactions;
    size_t firstSwitch = 0;
    while (firstSwitch < tx.size() && tx[firstSwitch].command != 0x09) ++firstSwitch;
    require(firstSwitch > 0 && firstSwitch < tx.size()
         && tx[firstSwitch - 1].command == 0x51
         && tx[firstSwitch - 1].data == std::vector<uint8_t>({0x50, 0x01}),
        "Legacy booster was enabled before its initial 0x51 pulse was programmed");
    require(tx[tx.size()-3].command == 0x09 && tx[tx.size()-3].data == std::vector<uint8_t>{0x7f}
         && tx[tx.size()-2].command == 0x05 && tx[tx.size()-2].data == std::vector<uint8_t>{0x7d}
         && tx.back().command == 0x09 && tx.back().data == std::vector<uint8_t>{0}, "Legacy BWR shutdown sequence changed");
    std::cout << "PASS: measured A8 OTP, " << (slaveAlwaysSelected ? "960x768 with slave CS held LOW"
        : single ? "480x768 diagnostic window" : "960x768 independent CS/CSS halves")
        << " and legacy shutdown\n";
}

void testImageTransport(bool single)
{
    reset();
    queueOTP(fixture(single));
    if (single) queueOTP(fixture(single));
    Screen_EPD_EXT3 screen(eScreen_EPD_B98_JS_0B5, board(!single), 2000000,
        single ? EPD_PanelInterface::SingleCS : EPD_PanelInterface::Automatic);
    screen.begin();
    require(screen.isReady() && !screen.lastError(), "Valid OTP failed to initialise");
    require(panel.otp.empty(), "Incorrect OTP read count");
    require(panel.psramAttempts == 1, "PSRAM fallback was not exercised");
    require(panel.spiSpeed == 2000000, "Bring-up SPI speed was ignored");
    require(screen.screenSizeX() == 960 && screen.screenSizeY() == 768, "B98 resolution is incorrect");
    screen.setOrientation(0);
    screen.clear(myColours.white);

    // Independent row-major image oracle. The pattern changes across x=479/480,
    // byte boundaries, and the last row/column; both black and red planes matter.
    std::vector<uint8_t> black(92160), red(92160);
    for (unsigned y = 0; y < 768; ++y)
    {
        for (unsigned x = 0; x < 960; ++x)
        {
            const unsigned colour = (x / 7 + y / 13) % 3;
            screen.point(x, y, colour == 0 ? myColours.white : colour == 1 ? myColours.black : myColours.red);
            const size_t index = y * 120 + x / 8;
            if (colour == 1) black[index] |= 0x80 >> (x % 8);
            if (colour == 2) red[index] |= 0x80 >> (x % 8);
        }
    }
    screen.flush();
    require(screen.isReady(), "Nominal refresh reported an error");
    const auto sent = images();
    require(sent.size() == (single ? 2U : 4U), "Incorrect number of colour-plane uploads");
    if (single)
    {
        require(sent[0].data == black && sent[1].data == red, "SingleCS full-frame pixel packing is incorrect");
        for (const auto & t : panel.transactions) require(t.selected == 1, "SingleCS selected a slave controller");
        for (auto pin : panel.writtenPins) require(pin != 9, "SingleCS touched a slave GPIO");
    }
    else
    {
        for (unsigned half = 0; half < 2; ++half)
        {
            for (unsigned plane = 0; plane < 2; ++plane)
            {
                const auto & t = sent[half * 2 + plane];
                require(t.selected == half + 1 && t.data.size() == 46080, "Legacy half-frame routing changed");
                const auto & expected = plane == 0 ? black : red;
                for (unsigned y = 0; y < 768; ++y)
                    for (unsigned b = 0; b < 60; ++b)
                        require(t.data[y * 60 + b] == expected[y * 120 + half * 60 + b], "Legacy half-frame pixel packing changed");
            }
        }
    }
    const auto & tx = panel.transactions;
    require(tx.size() >= 4, "Missing DC/DC shutdown");
    const uint8_t commands[] = {0x09, 0x05, 0x09, 0x09};
    const uint8_t values[] = {0x7f, 0x3d, 0x7e, 0x00};
    for (unsigned i = 0; i < 4; ++i)
        require(tx[tx.size() - 4 + i].command == commands[i] && tx[tx.size() - 4 + i].data == std::vector<uint8_t>{values[i]},
            "B98 BWR DC/DC shutdown differs from the documented sequence");
    unsigned temperatureWrites = 0;
    for (const auto & t : tx)
        if (t.command == 0x45 && t.data == std::vector<uint8_t>{0x82}) ++temperatureWrites;
    require(temperatureWrites == (single ? 1U : 2U), "25C temperature was not applied to each selected controller");
    std::cout << "PASS: " << (single ? "single-CS full planes" : "legacy CS/CSS half planes") << '\n';
}

void testRejectedInputs()
{
    reset();
    Screen_EPD_EXT3 wrongHeldLowProfile(eScreen_EPD_B98_JS_0B5, board(), 2000000, EPD_PanelInterface::SlaveAlwaysSelected);
    wrongHeldLowProfile.begin();
    require(!wrongHeldLowProfile.isReady() && panel.writtenPins.empty(), "Held-low slave mode accepted an unsupported panel");
    reset();
    Screen_EPD_EXT3 wrongHeldLowPins(eScreen_EPD_B98_FS_08, board(true), 2000000, EPD_PanelInterface::SlaveAlwaysSelected);
    wrongHeldLowPins.begin();
    require(!wrongHeldLowPins.isReady() && panel.writtenPins.empty(), "Held-low slave mode accepted a GPIO for slave CS");
    reset();
    Screen_EPD_EXT3 missingCSS(eScreen_EPD_B98_JS_0B5, board());
    missingCSS.begin();
    require(!missingCSS.isReady() && missingCSS.lastError() && panel.writtenPins.empty(), "Automatic silently accepted missing CSS");
    for (uint8_t value : {0x00, 0xff})
    {
        reset();
        auto otp = fixture();
        otp.fill(value);
        queueOTP(otp);
        Screen_EPD_EXT3 invalid(eScreen_EPD_B98_JS_0B5, board(), 2000000, EPD_PanelInterface::SingleCS);
        invalid.begin();
        invalid.flush();
        require(!invalid.isReady() && invalid.lastError() && panel.transactions.empty(), "Uniform OTP reached image/DC/DC commands");
    }
    reset();
    queueOTP(fixture());
    auto different = fixture();
    different[20] ^= 1;
    queueOTP(different);
    Screen_EPD_EXT3 unstable(eScreen_EPD_B98_JS_0B5, board(), 2000000, EPD_PanelInterface::SingleCS);
    unstable.begin();
    require(!unstable.isReady() && panel.transactions.empty(), "Inconsistent OTP was accepted");
    reset();
    queueOTP(fixture(false));
    queueOTP(fixture(false));
    Screen_EPD_EXT3 halfWindow(eScreen_EPD_B98_JS_0B5, board(), 2000000, EPD_PanelInterface::SingleCS);
    halfWindow.begin();
    halfWindow.flush();
    require(!halfWindow.isReady() && halfWindow.lastError() && panel.otp.empty() && panel.transactions.empty(),
        "SingleCS accepted the documented legacy half-panel address window");
    require(std::string(halfWindow.lastError()).find("half-panel") != std::string::npos,
        "Legacy half-panel window did not produce a useful diagnostic");
    reset();
    panel.failAllocation = true;
    queueOTP(fixture());
    queueOTP(fixture());
    Screen_EPD_EXT3 noMemory(eScreen_EPD_B98_JS_0B5, board(), 2000000, EPD_PanelInterface::SingleCS);
    noMemory.begin();
    require(!noMemory.isReady() && noMemory.lastError() && panel.transactions.empty(), "Allocation failure was not handled");
    std::cout << "PASS: missing CSS, uniform/unstable OTP, legacy half-window, allocation failure\n";
}

void testBusyAfterReset()
{
    reset();
    panel.ready = false;
    Screen_EPD_EXT3 screen(eScreen_EPD_B98_FS_08, board(), 2000000, EPD_PanelInterface::SlaveAlwaysSelected);
    screen.begin();
    require(!screen.isReady() && screen.lastError(), "B98 accepted BUSY LOW after reset");
    require(std::string(screen.lastError()).find("after reset") != std::string::npos, "Missing BUSY-after-reset diagnostic");
    require(panel.spi3Writes.empty() && panel.transactions.empty(), "B98 sent SPI traffic before the panel was ready");
    std::cout << "PASS: B98 BUSY timeout after reset, before OTP\n";
}

void testBusyTimeout(bool afterRefresh)
{
    reset();
    queueOTP(fixture());
    queueOTP(fixture());
    Screen_EPD_EXT3 screen(eScreen_EPD_B98_JS_0B5, board(), 2000000, EPD_PanelInterface::SingleCS);
    screen.begin();
    panel.ready = afterRefresh;
    panel.stickAfterRefresh = afterRefresh;
    const uint32_t start = millis();
    screen.flush();
    require(!screen.isReady() && screen.lastError(), "Stuck BUSY did not return an error");
    require((uint32_t)(millis() - start) >= 120000, "BUSY timeout occurred too soon");
    require(afterRefresh || panel.transactions.empty(), "Image/DC/DC sent while BUSY was already stuck");
    const auto count = panel.transactions.size();
    screen.flush();
    require(panel.transactions.size() == count, "A failed panel was refreshed again");
    std::cout << "PASS: BUSY timeout " << (afterRefresh ? "during refresh" : "before upload") << '\n';
}

void testDeferredBusy()
{
    reset();
    queueOTP(fixture());
    queueOTP(fixture());
    Screen_EPD_EXT3 screen(eScreen_EPD_B98_JS_0B5, board(), 2000000, EPD_PanelInterface::SingleCS);
    screen.begin();
    panel.delayedBusy = true;
    screen.flush();
    require(screen.isReady(), "Deferred BUSY failed a nominal refresh");
    require(panel.busyUntilUs && panel.clockUs >= panel.busyUntilUs, "DC/DC shut down before delayed BUSY completed");
    std::cout << "PASS: delayed BUSY assertion before DC/DC shutdown\n";
}

int main()
{
    try
    {
        testImageTransport(true);
        testImageTransport(false);
        testRejectedInputs();
        testBusyAfterReset();
        testBusyTimeout(false);
        testBusyTimeout(true);
        testDeferredBusy();
        testMeasuredLegacyWindow(true);
        testMeasuredLegacyWindow(false);
        testMeasuredLegacyWindow(false, true);
    }
    catch (const std::exception & error)
    {
        std::cerr << "FAIL: " << error.what() << '\n' << Serial.output;
        return 1;
    }
}
