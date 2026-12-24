# Use of AI

I used Claude (Anthropic) for this task.

**What AI did**
Review:
Read through original code, and helped to locate issues to allow for easier debugging.

Code:
Wrote the initial `shared/` file and `tools/`. Translated the `Src/` and `Inc/` code from the `stm32/` codebase into its Arduino counterpart. Rewrote `serial.c`, edited `button.c`, and wrote the STM32 main programs and `clock.c` so as to work with the specifications, starting from the MTRX2700 drivers.

Tests:
Wrote the PC tests and both emulator tests to help with debugging.

TinkerCAD debugging:
Suggested causes, including one that did not fix it, and wrote the test sketches and the `fixed_node`, `plain_node` and `slow_node` versions.

Comments:
Helped to add the function comments in `stm32/Src`, `shared/` and the Arduino sketches

Documentation:
Drafted the README files and design documentation


**Not written by AI for this task:** `gpio.c`, `led.c` and the original versions of `button.c` and `serial.c`, which are MTRX2700 group work, and the vendor files in `stm32/CMSIS`.

