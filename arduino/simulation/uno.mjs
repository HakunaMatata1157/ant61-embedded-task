// One emulated Arduino Uno: an ATmega328P running a compiled sketch.
import { readFileSync } from 'node:fs';
import {
  CPU, avrInstruction, AVRIOPort, AVRTimer, AVRUSART, PinState,
  portBConfig, portCConfig, portDConfig, timer0Config, timer1Config, timer2Config, usart0Config,
} from 'avr8js';

export const MHZ = 16e6;
const here = new URL('.', import.meta.url);

function loadHex(path) {
  const flash = new Uint8Array(0x8000);
  for (const line of readFileSync(path, 'utf8').split('\n')) {
    if (line[0] !== ':' || line.slice(7, 9) !== '00') continue;
    const n = parseInt(line.slice(1, 3), 16), at = parseInt(line.slice(3, 7), 16);
    for (let i = 0; i < n; i++) flash[at + i] = parseInt(line.substr(9 + i * 2, 2), 16);
  }
  return new Uint16Array(flash.buffer);
}

export class Uno {
  constructor(name) {
    this.name = name;
    this.cpu = new CPU(loadHex(new URL(`build/${name}.hex`, here)));
    this.portB = new AVRIOPort(this.cpu, portBConfig);
    new AVRIOPort(this.cpu, portCConfig);
    new AVRIOPort(this.cpu, portDConfig);
    new AVRTimer(this.cpu, timer0Config);
    new AVRTimer(this.cpu, timer1Config);
    new AVRTimer(this.cpu, timer2Config);
    this.usart = new AVRUSART(this.cpu, usart0Config, MHZ);
    this.output = '';
    this.input = [];
    this.nextKey = 0;
    this.lowestStack = 0xffff;
    this.ledChanges = 0;
    this.usart.onByteTransmit = (b) => { this.output += String.fromCharCode(b); };
    this.cpu.data.fill(0xa5, 0x100, 0x900);           // marks unused memory
    this.portB.setPin(2, true);
    let led = false;
    this.portB.addListener(() => {
      const now = this.portB.pinState(5) === PinState.High;
      if (now !== led) { led = now; this.ledChanges++; }
    });
  }
  step() {
    avrInstruction(this.cpu);
    this.cpu.tick();
    const sp = this.cpu.SP;
    if (sp > 0x100 && sp < this.lowestStack) this.lowestStack = sp;
    if (this.input.length && this.cpu.cycles >= this.nextKey) {   // 9600 baud typing
      if (this.usart.writeByte(this.input[0])) this.input.shift();
      this.nextKey = this.cpu.cycles + MHZ / 960;
    }
  }
}
export { PinState };
