# Arduino version (TinkerCAD)

## Set up in TinkerCAD

1. Create a new circuit and place two **Arduino Uno R3** boards. The left one is Board A and the right one is Board B.
2. Add three wires:

   | Board A | Board B |
   |---|---|
   | pin 11 | pin 10 |
   | pin 10 | pin 11 |
   | GND | GND |

3. Open **Code**, choose **Text**, and select Board A from the board list. Replace everything with [`tinkercad_tests/slow_node_a.ino`](tinkercad_tests/slow_node_a.ino).
4. Select Board B and do the same with [`tinkercad_tests/slow_node_b.ino`](tinkercad_tests/slow_node_b.ino).
5. Start the simulation, select Board A and open its **Serial Monitor**.
6. Type `-sqrt(2+4.25*8)` and send it.

Board B's Serial Monitor shows what it received and answered. Set both Serial Monitors to 9600 baud. The link between the boards runs at 1200.

## Which sketch to use

| Sketches | Use them for |
|---|---|
| `tinkercad_tests/slow_node_a.ino`, `slow_node_b.ino` | **TinkerCAD.** Basic Arduino code with a 1200 baud link |
| `node_a/node_a.ino`, `node_b/node_b.ino` | The emulator test. TinkerCAD rejects these with "invalid header file" |

Both pairs use the same message format. The other files in `tinkercad_tests/` are the steps that led to the working pair, as described in [`docs/LOG.md`](../docs/LOG.md).

## Demo commands

Type these on Board A. Each affects the next request only.

| Command | What happens |
|---|---|
| `!crc` | The request is damaged on the wire. Board B asks for it again straight away. |
| `!drop` | The request is lost. Board A sends it again after 2 seconds. |

You can also delete a link wire while it runs. Board A reports `No reply from Board B` after 4 attempts and flashes its LED three times.

## Editing the code

The `node_a` and `node_b` sketches are generated. To change them, edit `shared/` or `arduino/templates/`, then run `make sketches` from the top folder. The `slow_node` sketches are separate copies, so any change has to be made there by hand as well.

## Emulator test

Needs `avr-gcc`, `avr-libc`, Git and Node.js.

```sh
cd arduino/simulation
sh build.sh
npm install
npm test
```

This compiles the sketches with the official Arduino core and runs them on two emulated Unos. It checks answers, errors, damaged and lost requests, an unplugged link, 40 requests in a row, and how much memory is never touched. It does not cover the `slow_node` sketches.
