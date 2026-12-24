# Use of AI

I used Claude (Anthropic) for this task.

| Area | What the AI did |
|---|---|
| Review | Read the brief and my MTRX2700 repositories, and pointed out problems in the old serial code |
| Code | Wrote `shared/`, the Arduino sketches and `tools/`. Rewrote `serial.c`, edited `button.c`, and wrote the STM32 main programs and `clock.c`, starting from the MTRX2700 drivers |
| Tests | Wrote and ran the PC tests and both emulator tests |
| TinkerCAD debugging | Suggested causes, including one that did not fix it, and wrote the test sketches and the `fixed_node`, `plain_node` and `slow_node` versions. I ran them in TinkerCAD and reported what happened |
| Comments | Added the function comments in `stm32/Src`, `shared/` and the Arduino sketches |
| Documents | Drafted the README files, design document and log |

**My decisions:** using two Arduinos in TinkerCAD because I had no STM32 boards, delivering both an Arduino and an STM32 version, and basing them on my MTRX2700 work.

**Not written by AI for this task:** `gpio.c`, `led.c` and the original versions of `button.c` and `serial.c`, which are MTRX2700 group work, and the vendor files in `stm32/CMSIS`.

<!-- Before submitting: add what you checked, changed or decided yourself after this first version. -->
