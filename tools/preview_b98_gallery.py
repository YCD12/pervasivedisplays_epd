"""Check gallery controls and render the actual sketch through fake SPI."""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess

from PIL import Image, ImageDraw, ImageFont

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--output", type=Path)
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
output = (args.output or root / ".pio/gallery-preview").resolve()
output.mkdir(parents=True, exist_ok=True)
compiler = shutil.which("g++")
if not compiler:
    raise SystemExit("g++ is required for framebuffer previews")
fixture = re.search(r"const std::array<uint8_t, 80> otp\{\{.*?\}\};",
                    (root / "tests/native/test_b98.cpp").read_text(), re.S).group()
source = output / "render_gallery.cpp"
source.write_text(r'''
#define main transport_tests_main
#include "test_b98.cpp"
#undef main
#ifndef PROGMEM
#define PROGMEM
#endif
#define ARDUINO_ARCH_ESP32 1
#define CONFIG_IDF_TARGET_ESP32S3 1
class GalleryUART : public TestSerial {
public:
    std::deque<char> input;
    int available() const { return input.size(); }
    int read() { char c = input.front(); input.pop_front(); return c; }
    void feed(const char * text) { while (*text) input.push_back(*text++); }
} galleryUART;
struct GalleryESP {
    unsigned long getFreeHeap() const { return 372228; }
    unsigned long getFreePsram() const { return 0; }
} ESP;
#undef mySerial
#define mySerial galleryUART
#include "EPD_E2B98JS0B5_ESP32S3.ino"
#include <fstream>
unsigned refreshCount() {
    unsigned count = 0;
    for (const auto & t : panel.transactions) if (t.command == 0x15) ++count;
    return count;
}
int main(int argc, char ** argv)
{
    try {
        reset();
        panel.pins[9] = LOW; // Physical always-selected slave; no MCU pin drives it.
        FIXTURE
        queueOTP(otp); queueOTP(otp);
        setup();
        require(myScreen.isReady(), "Preview initialisation failed");
        // No UART input: power-on must play each page exactly once and stop.
        for (unsigned i = 0; i < 8; ++i) { loop(); delay(PAGE_VIEW_TIME_MS); }
        loop();
        require(refreshCount() == 8 && currentPage == 8 && !automaticGallery, "Startup did not automatically finish all eight pages");
        size_t position = 0;
        for (unsigned page = 1; page <= 8; ++page) {
            const std::string marker = "Gallery " + std::to_string(page) + "/8:";
            position = galleryUART.output.find(marker, position);
            require(position != std::string::npos, "Startup page order is incomplete");
            position += marker.size();
        }
        panel.transactions.clear();
        startGallery(); galleryUART.feed("4\r\n"); loop();
        delay(PAGE_VIEW_TIME_MS + 1); loop();
        require(refreshCount() == 1 && currentPage == 4 && !automaticGallery, "Manual selection did not override automatic playback");
        panel.transactions.clear();
        galleryUART.feed("?\r\n"); loop();
        require(refreshCount() == 0, "Help caused a display refresh");
        galleryUART.feed("2\r\n3\r\n"); loop();
        require(currentPage == 3 && refreshCount() == 1, "Queued commands were not coalesced to one selected page");
        handleCommand('8'); galleryUART.feed("N\r\n"); loop();
        require(currentPage == 1, "Next did not wrap to page 1");
        galleryUART.feed("p\n"); loop();
        require(currentPage == 8, "Previous did not wrap to page 8");
        panel.transactions.clear();
        galleryUART.feed("a");
        for (unsigned i = 0; i < 8; ++i) { loop(); delay(PAGE_VIEW_TIME_MS); }
        loop();
        require(refreshCount() == 8 && currentPage == 8 && !automaticGallery, "One pass did not stop after exactly eight pages");
        panel.transactions.clear();
        galleryUART.feed("a"); loop();
        galleryUART.feed("q\r\n"); loop(); delay(PAGE_VIEW_TIME_MS + 1); loop();
        require(refreshCount() == 1 && !automaticGallery, "Stop allowed an extra automatic refresh");
        std::cout << "PASS: automatic startup without UART, eight pages in order, manual override, selected pages, next/previous, one-pass replay and stop\n";
        for (uint8_t page = 1; page <= B98Gallery::pageCount; ++page) {
            panel.transactions.clear();
            B98Gallery::draw(myScreen, page);
            myScreen.flush();
            std::vector<uint8_t> ram[2][2];
            // Reconstruct the final physical RAM after broadcasts and overwrites.
            for (const auto & t : images()) {
                require(t.data.size() == 46080, "Wrong gallery plane size");
                for (unsigned half = 0; half < 2; ++half)
                    if (t.selected & (1 << half)) ram[half][t.command == 0x11] = t.data;
            }
            for (const auto & half : ram) for (const auto & plane : half)
                require(plane.size() == 46080, "Missing gallery RAM plane");
            std::ofstream file(std::string(argv[1]) + "/page-" + std::to_string(page) + ".ppm", std::ios::binary);
            file << "P6\n960 768\n255\n";
            for (unsigned y = 0; y < 768; ++y) for (unsigned x = 0; x < 960; ++x) {
                const unsigned half = x / 480, index = y * 60 + (x % 480) / 8, mask = 128 >> (x % 8);
                const bool black = ram[half][0][index] & mask, red = ram[half][1][index] & mask;
                const char rgb[3] = {char(red ? 192 : black ? 16 : 255), char(red ? 32 : black ? 16 : 255), char(red ? 32 : black ? 16 : 255)};
                file.write(rgb, 3);
            }
            std::cout << "Rendered " << unsigned(page) << ": " << B98Gallery::name(page) << '\n';
        }
    } catch (const std::exception & error) { std::cerr << error.what() << '\n'; return 1; }
}
'''.replace("FIXTURE", fixture), encoding="utf-8")
executable = output / ("render_gallery.exe" if os.name == "nt" else "render_gallery")
sources = [path for path in (root / "src").glob("*.cpp") if path.name != "hV_HAL_Peripherals.cpp"]
subprocess.run([compiler, "-std=c++11", "-O1", "-DBOARD_HAS_PSRAM", "-Wno-cpp",
                "-I" + str(root / "tests/native"), "-I" + str(root / "src"),
                "-I" + str(root / "examples/ESP32S3/EPD_E2B98JS0B5_ESP32S3"),
                *map(str, sources), str(source), "-o", str(executable)], check=True, cwd=root)
subprocess.run([str(executable), str(output).replace("\\", "/")], check=True, cwd=root)
names = ["Display overview", "Fonts and text", "Geometric forms", "Colour palette",
         "Four orientations", "Pixel patterns", "Official 12-inch artwork (portrait)", "Shelf label"]
sheet = Image.new("RGB", (960, 1664), "#e8e7e3")
draw = ImageDraw.Draw(sheet)
font_path = Path("C:/Windows/Fonts/arial.ttf")
font = ImageFont.truetype(str(font_path), 20) if font_path.exists() else ImageFont.load_default()
for page in range(1, 9):
    picture = Image.open(output / f"page-{page}.ppm")
    picture.save(output / f"page-{page}.png")
    x, y = ((page - 1) % 2) * 480, ((page - 1) // 2) * 416
    draw.text((x + 12, y + 7), f"{page}. {names[page - 1]}", fill="#171717", font=font)
    sheet.paste(picture.resize((480, 384), Image.Resampling.LANCZOS), (x, y + 32))
sheet.save(output / "contact-sheet.png")
print(output / "contact-sheet.png")
