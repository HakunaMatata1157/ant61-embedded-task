#!/bin/sh
# Compiles each pair of sketches for an Uno with the real Arduino core. Needs avr-gcc and git.
set -e
cd "$(dirname "$0")"
CORE=${CORE:-ArduinoCore-avr}
[ -d "$CORE" ] || git clone --depth 1 https://github.com/arduino/ArduinoCore-avr.git "$CORE"
FLAGS="-mmcu=atmega328p -DF_CPU=16000000L -DARDUINO=10819 -DARDUINO_AVR_UNO -DARDUINO_ARCH_AVR
  -Os -w -ffunction-sections -fdata-sections -flto
  -I$CORE/cores/arduino -I$CORE/variants/standard -I$CORE/libraries/SoftwareSerial/src"
mkdir -p build

# The Arduino core and SoftwareSerial, used by every sketch
avr-gcc $FLAGS -w -c -x assembler-with-cpp "$CORE/cores/arduino/wiring_pulse.S" -o build/pulse.o
for f in "$CORE"/cores/arduino/*.c; do avr-gcc $FLAGS -std=gnu11 -c "$f" -o build/$(basename "$f").o; done
for f in "$CORE"/cores/arduino/*.cpp "$CORE"/libraries/SoftwareSerial/src/*.cpp; do
  avr-g++ $FLAGS -std=gnu++11 -fno-exceptions -fno-threadsafe-statics -c "$f" -o build/$(basename "$f").o
done

# sketch <name> <file>: writes build/<name>.hex
sketch() {
  { echo '#include <Arduino.h>'; cat "$2"; } > build/$1.cpp
  avr-g++ $FLAGS -Wall -Wextra -Wno-missing-field-initializers -std=gnu++11 -fno-exceptions -fno-threadsafe-statics -c build/$1.cpp -o build/$1.o
  avr-gcc $FLAGS -Wl,--gc-sections build/$1.o build/pulse.o build/*.c.o build/*.cpp.o -lm -o build/$1.elf
  avr-objcopy -O ihex -R .eeprom build/$1.elf build/$1.hex
  avr-size build/$1.elf
}
for board in a b; do
  sketch node_$board ../emulator_sketches/node_$board/node_$board.ino       # shared code
  sketch tinkercad_$board ../node_$board/node_$board.ino                    # TinkerCAD, 1200 baud
  sketch plain_$board ../tinkercad_tests/plain_node_$board.ino              # the same at 9600 baud
done
