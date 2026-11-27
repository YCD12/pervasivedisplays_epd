// Minimal host-only Arduino surface for testing real driver SPI payloads.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>

#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define SCK 12
#define MOSI 11
#define bitSet(v, b) ((v) |= (1UL << (b)))
#define bitClear(v, b) ((v) &= ~(1UL << (b)))
#define bitRead(v, b) (((v) >> (b)) & 1U)
using std::min;
using std::max;

class String : public std::string
{
public:
    using std::string::string;
    String(const std::string & value) : std::string(value) {}
    char charAt(size_t i) const { return i < size() ? (*this)[i] : '\0'; }
    String substring(size_t start, size_t end) const { return substr(start, end - start); }
    void toCharArray(char * out, size_t capacity) const
    {
        if (capacity) { const size_t n = min(size(), capacity - 1); memcpy(out, data(), n); out[n] = 0; }
    }
};

class TestSerial
{
public:
    std::string output;
    void begin(unsigned long) {}
    template<class T> void print(const T & value) { std::ostringstream s; s << value; output += s.str(); }
    template<class T> void println(const T & value) { print(value); output += '\n'; }
    void println() { output += '\n'; }
};
extern TestSerial Serial;
uint32_t millis();
void delay(uint32_t ms);
void delayMicroseconds(uint32_t us);
void pinMode(uint8_t pin, uint8_t mode);
void digitalWrite(uint8_t pin, uint8_t value);
int digitalRead(uint8_t pin);
void * ps_malloc(size_t size);
inline long map(long x, long inLow, long inHigh, long outLow, long outHigh)
{
    return (x - inLow) * (outHigh - outLow) / (inHigh - inLow) + outLow;
}
