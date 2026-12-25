# make test      run the PC tests
# make test-tinkercad  compare the TinkerCAD copy of the parser with shared/ (needs g++)
# make sketches  rebuild the Arduino sketches from shared/ and arduino/templates/
# make stm32     build both STM32 images (needs arm-none-eabi-gcc)
CC ?= gcc

.PHONY: test test-tinkercad sketches stm32 clean
test:
	mkdir -p build
	$(CC) -std=c99 -Wall -Wextra -Wno-missing-field-initializers -g -O1 -fsanitize=address,undefined \
	  -Ishared tests/test_shared.c shared/*.c -lm -o build/test_shared
	./build/test_shared
	python3 tools/make_sketches.py --check

test-tinkercad:
	mkdir -p build
	$(CC) -std=c99 -O1 -fsingle-precision-constant -Ishared -c shared/calc.c -o build/calc.o
	$(CXX) -Wall -O1 -fsingle-precision-constant -Ishared -Itests/arduino_stub \
	  tests/test_tinkercad_parser.cpp build/calc.o -lm -o build/test_tinkercad_parser
	./build/test_tinkercad_parser

sketches:
	python3 tools/make_sketches.py

stm32:
	$(MAKE) -C stm32

clean:
	rm -rf build
	$(MAKE) -C stm32 clean
