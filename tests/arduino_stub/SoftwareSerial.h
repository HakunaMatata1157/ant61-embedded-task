/* Just enough of the Arduino environment to compile a sketch on a PC.
 * Only for test_tinkercad_parser.cpp, which never uses the serial ports. */
#ifndef SOFTWARE_SERIAL_STUB_H
#define SOFTWARE_SERIAL_STUB_H

#include <math.h>
#include <stdint.h>
#include <string.h>

typedef uint8_t byte;
typedef bool boolean;
enum { LOW, HIGH, INPUT, OUTPUT };

inline byte highByte(unsigned int value) { return (byte)(value >> 8); }
inline byte lowByte(unsigned int value) { return (byte)value; }
inline unsigned long millis() { return 0; }
inline void delay(unsigned long) {}
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}

struct SerialStub {
    void begin(long) {}
    int available() { return 0; }
    int read() { return -1; }
    void write(byte) {}
    template <typename T> void print(T) {}
    template <typename T> void println(T) {}
    void println() {}
};
static SerialStub Serial;

struct SoftwareSerial : SerialStub {
    SoftwareSerial(int, int) {}
};

#endif
