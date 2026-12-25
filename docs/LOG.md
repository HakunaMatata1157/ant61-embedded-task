# Development log

## 24 December 2026

**Review of earlier work.** Read the brief and both MTRX2700 assignments. The interrupt-driven serial driver was a good base, but it split messages on newline and never cleared overrun errors. Neither project had an expression parser.

**Only one STM32 board.** The task needs two. Decided to demonstrate on two Unos in TinkerCAD, keep an STM32 version, and put the parser and protocol in code that both share.

**Problem 1: the result printer rounded wrongly.** The first version added 0.5 and dropped the decimals. The PC tests showed `0.09999999` printing as `0.1`. Above about 8 million, a `float` cannot hold halves, so adding 0.5 rounds to the wrong number. Changed it to compare the remainder with 0.5.

**Problem 2: the fix was not enough.** `1/3` then printed as `0.3333334`. Multiplying by 10,000,000 in `float` had already lost the last digit before any rounding. Moved that step to 64-bit integer arithmetic, which is exact here.

**Problem 3: a mistake in the tests.** The random test rejected correct results such as `1.22071e-5`, because it expected 7 digits where only 6 are printed. Corrected the test, not the code.

**TinkerCAD takes one file per board.** Copying the shared code into both sketches by hand would let them drift apart. Added `tools/make_sketches.py` to generate them, and `make test` fails if they are out of date.

**Emulation.** Ran both sketches on two emulated Unos, and both STM32 programs on two emulated F303s. Three STM32 checks failed at different points. Each was a fault in the test script, not the firmware: matching the welcome message by mistake, expecting 9 answers when 8 were sent, and log lines mixing with the values being read.

### Getting it to run in TinkerCAD

Passing in the emulator did not mean it would run in TinkerCAD. This took several attempts. The sketches are in `arduino/tinkercad_tests/`.

| Step | Tried | Result | What it showed |
|---|---|---|---|
| 1 | The original sketches | "invalid header file" | TinkerCAD could not compile them |
| 2 | A very small test sketch on both boards | Same error | Something was also wrong with that circuit, not only the code |
| 3 | A new circuit with only a blink sketch | Worked on both boards | The new circuit was sound |
| 4 | `fixed_node`: the same code inside a namespace | Same error | The theory was wrong, or not the whole cause |
| 5 | `plain_node`: rewritten in basic Arduino code | Compiled, but "No reply from Board B" after 4 attempts | The compile problem was solved. The link was not working |
| 6 | Read Board B's Serial Monitor | "Damaged frame, asked for a resend" | Board B was receiving, so the wire from A to B was good. The data was being scrambled |
| 7 | `slow_node`: 1200 baud, a rest after each byte, longer timeouts | **Works** | The link had most likely been too fast for TinkerCAD |

**The theory behind step 4.** Arduino tools add a declaration for each function, and older versions can place it above the types it uses. The original sketches failed to compile when this was reproduced outside TinkerCAD. The namespace fixed that, but not the TinkerCAD error. The exact feature TinkerCAD rejects was never found; avoiding all the likely ones was quicker.

**Why speed was suspected in step 7.** At 9600 baud each bit lasts about 104 microseconds. Passing signals between the emulated boards only once every 100 microseconds produced the same failure: damaged frames on Board B and no reply on Board A. TinkerCAD's real timing was not measured, so this is the likely cause, not a proven one. `arduino/simulation/timing_test.mjs` repeats the experiment.

**What the protocol contributed.** The CRC rejected the scrambled messages, so no wrong answer was shown. The "Damaged frame" message on Board B is also what separated a timing fault from a wiring fault.

## 25 and 26 December 2026

**The working sketches moved.** The 1200 baud pair became `arduino/node_a/node_a.ino` and `arduino/node_b/node_b.ino`. This made `make test` fail, because `tools/make_sketches.py` expected to generate those two files. The generated sketches now have their own folder, `arduino/emulator_sketches/`.

**Two copies of the parser.** The TinkerCAD version is a rewrite, so it could drift away from `shared/`. Added `make test-tinkercad`, which gives both parsers the same 1.5 million random inputs. Every answer, error and error position matched.

**The timing experiment can now be repeated.** Added `timing_test.mjs` to the emulator test. With 100 microsecond steps, the 9600 baud version failed at every starting moment tried, giving up after 1.6 to 2.1 seconds. TinkerCAD took 2.1 seconds. The 1200 baud version passed at 100 and 200 microseconds, including damaged and lost requests.

## Next

- [x] Run in TinkerCAD and record what happens
- [ ] In TinkerCAD, try `!crc`, `!drop`, a removed wire and an 80-character expression
- [x] Bring the TinkerCAD sketches under the automated tests
- [ ] Get a second STM32 board and test the full link on real hardware
