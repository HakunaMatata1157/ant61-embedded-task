// Runs the two compiled sketches on two emulated ATmega328Ps joined by the link wires.
//   sh build.sh && npm install && npm test
import { MHZ, PinState, Uno } from './uno.mjs';

const a = new Uno('node_a'), b = new Uno('node_b');
let connected = true;
// Pin 11 is port B bit 3 and pin 10 is port B bit 2.
const wire = (from, to) => from.portB.addListener(() => {
  to.portB.setPin(2, connected ? from.portB.pinState(3) !== PinState.Low : true);
});
wire(a, b);
wire(b, a);

function run(ms) {
  const end = Math.max(a.cpu.cycles, b.cpu.cycles) + ms * MHZ / 1000;
  while (a.cpu.cycles < end || b.cpu.cycles < end) (a.cpu.cycles <= b.cpu.cycles ? a : b).step();
}
function ask(text, ms = 700) {
  const from = a.output.length;
  a.input.push(...Buffer.from(text));
  run(ms);
  return a.output.slice(from).replace(/\r/g, '').trim();
}

let failures = 0;
function expect(label, got, pattern) {
  const ok = pattern.test(got);
  if (!ok) failures++;
  console.log(`${ok ? 'pass' : 'FAIL'}  ${label}\n      ${got.replace(/\n/g, '\n      ')}`);
}

run(100);
expect('start-up', a.output.trim(), /Board A ready/);
expect('example from the brief', ask('-sqrt(2+4.25*8)\n'), /^= -6\.0 +\(1 attempt/m);
expect('no newline sent', ask('(1+2)*3', 900), /^= 9\.0 /m);
expect('Windows line ending', ask('10/4\r\n'), /^= 2\.5 /m);
expect('division by zero', ask('1/(2-2)\n'), /division by zero at character 2 /);
expect('negative root', ask('sqrt(-4)\n'), /square root of a negative/);
expect('unmatched bracket', ask('(1+2\n'), /unmatched bracket at character 5 /);
const longest = '1+'.repeat(39) + '10';
expect('80 characters', ask(longest + '\n', 1000), /^= 49\.0 /m);
expect('81 characters', ask(longest + '0\n', 1000), /Too long/);
expect('deepest nesting', ask('sqrt('.repeat(10) + '1' + ')'.repeat(10) + '\n', 1000), /^= 1\.0 /m);
expect('damaged request', ask('!crc\n', 300) + '\n' + ask('6*7\n'), /^= 42\.0 +\(2 attempts/m);
expect('Board B noticed the damage', b.output.replace(/\r/g, '').trim().split('\n').slice(-2).join('\n'), /Damaged frame/);
expect('lost request', ask('!drop\n', 300) + '\n' + ask('6*7\n', 1200), /^= 42\.0 +\(2 attempts/m);
connected = false;
a.portB.setPin(2, true); b.portB.setPin(2, true);
const before = a.ledChanges;
expect('wire removed', ask('1+1\n', 2600), /No reply from Board B +\(4 attempts/);
run(3000);
expect('LED flashed three times', String(a.ledChanges - before), /^6$/);
connected = true;
expect('wire replaced', ask('1+1\n'), /^= 2\.0 +\(1 attempt/m);

let wrong = 0;
for (let i = 0; i < 40; i++) {
  const x = (i * 37) % 100, y = (i * 53) % 90 + 1;
  const got = ask(`${x}+${y}\n`, 160);
  if (!got.includes(`= ${x + y}.0 `) || !got.includes('(1 attempt')) { wrong++; console.log(got); }
}
expect('40 requests in a row, first try', `${40 - wrong} of 40`, /^40 of/);

for (const uno of [a, b]) {
  let free = 0;
  for (let i = 0x100, run_ = 0; i < 0x900; i++) {
    run_ = uno.cpu.data[i] === 0xa5 ? run_ + 1 : 0;
    if (run_ > free) free = run_;
  }
  expect(`${uno.name} memory never used`, `${free} bytes of 2048`, /^[2-9]\d\d|^1\d\d\d/);
}
console.log(failures ? `${failures} FAILED` : 'all passed');
process.exit(failures ? 1 : 0);
