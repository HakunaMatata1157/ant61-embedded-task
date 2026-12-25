// Runs the TinkerCAD sketches with coarse signal timing, to test the theory that
// 9600 baud was too fast for TinkerCAD.
//
// Normally a pin change reaches the other board at once. Here it only arrives at the
// next multiple of a step, as if a simulator updated the wires at fixed intervals.
//   sh build.sh && npm install && npm run test:timing
import { MHZ, PinState, Uno } from './uno.mjs';

class Pair {
  constructor(name, stepMicroseconds) {
    this.a = new Uno(`${name}_a`);
    this.b = new Uno(`${name}_b`);
    this.step = stepMicroseconds * MHZ / 1e6;
    this.changes = [];
    this.connected = true;
    this.wire(this.a, this.b);
    this.wire(this.b, this.a);
    this.run(300);
  }
  // Pin 11 is port B bit 3 and pin 10 is port B bit 2.
  wire(from, to) {
    let last = true;
    from.portB.addListener(() => {
      const level = from.portB.pinState(3) !== PinState.Low;
      if (level === last) return;
      last = level;
      if (!this.connected) return;
      if (!this.step) { to.portB.setPin(2, level); return; }
      this.changes.push({ at: (Math.floor(from.cpu.cycles / this.step) + 1) * this.step, to, level });
    });
  }
  run(ms) {
    const { a, b, changes } = this;
    const end = Math.max(a.cpu.cycles, b.cpu.cycles) + ms * MHZ / 1000;
    while (a.cpu.cycles < end || b.cpu.cycles < end) {
      const next = a.cpu.cycles <= b.cpu.cycles ? a : b;
      while (changes.length && changes[0].at <= next.cpu.cycles) {
        const change = changes.shift();
        change.to.portB.setPin(2, change.level);
      }
      next.step();
    }
  }
  ask(text, ms = 4000) {
    const from = this.a.output.length;
    this.a.input.push(...Buffer.from(text));
    this.run(ms);
    return this.a.output.slice(from).replace(/\r/g, '').trim();
  }
}

let failures = 0;
function expect(label, got, pattern) {
  const ok = pattern.test(got);
  if (!ok) failures++;
  console.log(`${ok ? 'pass' : 'FAIL'}  ${label}\n      ${got.split('\n').pop()}`);
}

const EXAMPLE = '-sqrt(2+4.25*8)\n';

console.log('--- 9600 baud (plain_node). A bit lasts 104 microseconds.');
expect('exact timing works', new Pair('plain', 0).ask(EXAMPLE), /^= -6\.0 /m);
// The result depends slightly on where a bit falls within a step, so try several starts.
const starts = [0, 10, 20, 30, 40].map((delay) => {
  const pair = new Pair('plain', 100);
  pair.run(delay);
  return { reply: pair.ask(EXAMPLE).split('\n').pop(), log: pair.b.output };
});
expect('100 microsecond steps: Board A gets no reply, as in TinkerCAD',
  starts.map((s) => s.reply).join(' | '), /^(No reply from Board B +\(4 attempts, \d+ ms\)( \| )?){5}$/);
expect('100 microsecond steps: Board B sees damage, as in TinkerCAD',
  `${starts.filter((s) => /Damaged frame/.test(s.log)).length} of 5`, /^5 of 5$/);

for (const step of [0, 100, 200]) {
  console.log(`--- 1200 baud (node_a and node_b), ${step ? `${step} microsecond steps` : 'exact timing'}`);
  const pair = new Pair('tinkercad', step);
  expect('example from the brief', pair.ask(EXAMPLE), /^= -6\.0 +\(1 attempt/m);
  expect('division by zero', pair.ask('1/(2-2)\n'), /division by zero at character 2 /);
  expect('80 characters', pair.ask('1+'.repeat(39) + '10\n', 5000), /^= 49\.0 /m);
  expect('damaged request', pair.ask('!crc\n', 300) + '\n' + pair.ask('6*7\n'), /^= 42\.0 +\(2 attempts/m);
  expect('lost request', pair.ask('!drop\n', 300) + '\n' + pair.ask('6*7\n'), /^= 42\.0 +\(2 attempts/m);
  pair.connected = false;
  pair.changes.length = 0;
  pair.a.portB.setPin(2, true);
  pair.b.portB.setPin(2, true);
  expect('wire removed', pair.ask('1+1\n', 10000), /No reply from Board B +\(4 attempts/);
}
console.log(failures ? `${failures} FAILED` : 'all passed');
process.exit(failures ? 1 : 0);
