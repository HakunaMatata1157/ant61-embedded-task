# Design decisions

**ANT61 Embedded Stream test task**
Tanish Patil, December 2026

```
> -sqrt(2+4.25*8)
= -6.0
```

Two microcontroller boards, one serial link, and the decisions behind making them talk reliably. This is a summary. The full message format and reasoning are in [`DESIGN.md`](DESIGN.md), and the day-by-day record is in [`LOG.md`](LOG.md).

## Contents

- [The system at a glance](#the-system-at-a-glance)
- [Decision 1: UART for the link](#decision-1-uart-for-the-link)
- [Decision 2: count bytes](#decision-2-count-bytes)
- [Decision 3: detect damage, then resend](#decision-3-detect-damage-then-resend)
- [Decision 4: a recursive descent parser](#decision-4-a-recursive-descent-parser)
- [Decision 5: a plainer copy for TinkerCAD](#decision-5-a-plainer-copy-for-tinkercad)
- [Problems faced](#problems-faced)
- [Validation](#validation)
- [Limits and next steps](#limits-and-next-steps)
- [Use of AI](#use-of-ai)

## The system at a glance

Board A checks and sends an expression. Board B evaluates it and returns the result. One request at a time.

```mermaid
sequenceDiagram
    participant A as Board A
    participant B as Board B
    Note over A: Reads the Serial Monitor
    A->>B: -sqrt(2+4.25*8)
    Note over B: Checks the frame, then evaluates it
    B->>A: -6.0
    Note over A: Waits, and retries up to 4 attempts
```

Board B replies with a result, an error or a request to resend.

- **Only one STM32 board:** the task needs two, so the demo uses two simulated Arduino Unos in TinkerCAD.
- **STM32 version too:** it is the platform I know best. The code is register-level C, built on MTRX2700 group coursework.
- **Logic kept off the hardware:** the parser and protocol are plain C, so they can also be tested on a PC.

## Decision 1: UART for the link

Either board can speak when it has something to say, over two signal wires and a ground.

| Option | For | Against |
|---|---|---|
| **UART (chosen)** | Boards are equal partners. Few wires. Already familiar from STM32 coursework. | No built-in retries or strong error checking, so the protocol has to add them. |
| I2C or SPI | Well supported on both the Uno and the STM32. | One board must be the master, so Board A would have to keep polling for the answer. |
| CAN | Error checking and retries built in. Common on spacecraft. | The Uno has no CAN controller, and each board would need an extra transceiver. |

On the Uno, the only hardware UART is used by the Serial Monitor. The link runs on SoftwareSerial, pins 10 and 11.

## Decision 2: count bytes

Every message states its own length, so its contents can be any value. The receiver counts bytes instead of hunting for an end marker.

| STX | **LEN** | SEQ | TYPE | PAYLOAD | CRC | ETX |
|---|---|---|---|---|---|---|
| start | **length** | sequence | kind | 0 to 80 bytes | 2 bytes | end check |

- **Rejected: read until a newline.** The serial driver from a university group project (MTRX2700) did this, with a major flaw. A 10-byte message has a length byte of `0x0A`, which is also the newline character, so the message was cut short.
- **Chosen: read LEN bytes.** No value in the payload can end a message early. The length is limited to 80, so a damaged length byte cannot overrun the buffer.
- **Cost:** one lost byte would leave the receiver waiting forever. A gap timeout abandons any frame that stops part-way.

## Decision 3: detect damage, then resend

A bad message should cost time. It should never become a wrong answer.

| Choice | Reason | Rejected |
|---|---|---|
| **CRC-16 on every frame** | Caught every 1-bit and 2-bit error in a sample frame. | XOR checksum: two flips of the same bit cancel out. Parity: misses an even number of flips. |
| **"Resend" reply (NAK)** | Fast recovery: about 40 ms in the 9600 baud emulation. | Timeout alone: about 520 ms for the same recovery. |
| **Timeout as well** | Board B can't ask again for a message it never saw. | NAK alone: a lost message would hang Board A. |
| **Give up after 4 attempts** | The user gets a clear failure and a flashing LED. | Retrying forever, which hides a dead link. |

Repeating a calculation is harmless. A command such as "fire thruster" would need Board B to recognise and ignore repeats.

## Decision 4: a recursive descent parser

One short function per precedence level, so the code reads like the rules of arithmetic.

```
sum → product → signed → primary
```

- **Chosen: recursive descent.** Leading signs such as `2*-3` fit naturally, and errors can name the exact character, for example `division by zero at character 2`.
- **Rejected: shunting-yard.** It uses explicit stacks, so it avoids recursion. Leading minus signs and error positions are more awkward to handle.

| | |
|---|---|
| **The risk** | Recursion uses stack, and an Uno has only 2 KB of RAM. |
| **The limit** | Nesting stops at 10 brackets, with a clear error beyond that. |
| **The check** | At full depth, the emulated Board B still had about 1 KB never touched. |

## Decision 5: a plainer copy for TinkerCAD

The plan was one shared codebase. TinkerCAD would not compile it, so the demo uses a simpler rewrite.

| Option | For | Against |
|---|---|---|
| Shared code everywhere | One parser and one protocol to test and fix. | TinkerCAD answers "invalid header file" without saying why. |
| **Shared code, plus a plain TinkerCAD copy (chosen)** | The demo runs. The STM32 version keeps the tested shared code. | A fix in the shared code has to be repeated by hand in the copy. |
| Plain code everywhere | One version again. | Loses the structure that lets the same logic run on a PC, an Uno and an STM32. |

The rewritten parser was compared with the original on about 1.5 million random inputs. Every answer and error matched.

## Problems faced

| Problem | Cause | How it was handled |
|---|---|---|
| Old serial driver cut messages short | It treated any newline byte as the end. | Messages now carry their length. |
| `1/3` printed as `0.3333334` | Scaling in floating point lost the last digit before rounding. | Moved that step to integer arithmetic. |
| A test rejected correct answers | It expected 7 digits where only 6 are printed. | Fixed the test and left the code alone. |
| "Invalid header file" in TinkerCAD | Exact cause never found. The first circuit was also faulty. | New circuit, and sketches rewritten in basic Arduino code. |
| "No reply from Board B" | Most likely, 9600 baud was too fast for TinkerCAD. | 1200 baud, a rest after each byte, longer timeouts. |

### Getting from "invalid header file" to -6.0

| # | Tried | Result | What it showed |
|---|---|---|---|
| 1 | The original sketches | Invalid header file | TinkerCAD could not compile them |
| 2 | A tiny test sketch | Same error | That circuit had a problem of its own |
| 3 | A new circuit running blink | Worked | The new circuit was sound |
| 4 | Same code inside a namespace | Same error | The first theory was wrong or incomplete |
| 5 | Rewrite in basic Arduino code | Compiled, but no reply | Compiling solved, link not working |
| 6 | Read Board B's Serial Monitor | Damaged frame | Wire from A to B good, data scrambled |
| 7 | **1200 baud with rests** | **Works** | The link had most likely been too fast |

Step 6 was the turning point. "No reply" looked like a wiring fault until Board B's own message ruled that out.

### Why 9600 baud was probably too fast

Emulated boards that only saw each other's signals every 100 microseconds failed the way TinkerCAD did.

| | Duration | Effect |
|---|---|---|
| Emulator's timing step | 100 µs | |
| One bit at 9600 baud | 104 µs | Barely one look per bit, so bits are misread |
| One bit at 1200 baud | 833 µs | About 8 looks per bit |

| Same symptoms | TinkerCAD | Emulator |
|---|---|---|
| Board A gave up after | 4 attempts, 2,103 ms | 4 attempts, 2,091 ms |
| Board B reported | "Damaged frame" | "Damaged frame" |

- **The cost:** each byte now takes about 13 ms to send, up from about 1 ms.
- **What is not proven:** TinkerCAD's real timing was never measured. This is the likely cause.

## Validation

PC test of the shared code: 20,000 requests over a noisy link, with 1% of bytes lost or changed.

| Answered correctly | Reported as failed | Wrong answers |
|---|---|---|
| 19,938 | 62 | **0** |

- **PC tests:** known answers and errors, 100,000 random expressions and 300,000 random inputs.
- **Emulated boards:** two Unos and two STM32F303s running compiled firmware, with lost and damaged messages.
- **TinkerCAD:** basic requests work at 1200 baud. These sketches are not in the repository's automated tests yet.

## Limits and next steps

**Known limits**

- The STM32 version passes its emulator tests, but the full link has not run on real boards.
- One request at a time, between one pair of boards.
- Results carry about 7 significant digits.
- Nothing recovers a board that freezes.

**Next steps**

1. Get a second STM32 board and test the full link on real hardware.
2. Try damaged and lost messages, a removed wire and an 80-character expression in TinkerCAD.
3. Bring the TinkerCAD sketches under the automated tests.
4. Add a watchdog timer.

**Main lesson:** passing in one simulator did not mean it would work in another.

## Use of AI

Claude wrote much of the code and tests, suggested causes while debugging, and drafted the documents, including this one. The STM32 version builds on MTRX2700 group work. Details are in [`AI_USE.md`](AI_USE.md).
