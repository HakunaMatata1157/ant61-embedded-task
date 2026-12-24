/* Board B (Arduino Uno): receives an expression from Board A,
 * evaluates it and sends back the answer.
 *
 * Wiring:  B pin 10 to A pin 11,  B pin 11 to A pin 10,  GND to GND.
 * Serial Monitor (optional): 9600 baud, shows what was received and sent.
 */
#include <SoftwareSerial.h>

//@SHARED calc frame responder blinker

/* ===================== Board B sketch ===================== */

/* Pins and speeds */
const uint8_t LINK_RX_PIN = 10;
const uint8_t LINK_TX_PIN = 11;
const uint8_t STATUS_LED = LED_BUILTIN;
const unsigned long BAUD = 9600;

/* Program state */
SoftwareSerial boardA(LINK_RX_PIN, LINK_TX_PIN);
Responder responder;
Blinker statusLed;

/* Sends a finished frame to Board A. */
void sendToA(const uint8_t *data, uint8_t length) { boardA.write(data, length); }

/* Logs what just happened on the Serial Monitor.
 * The reply has already been sent by now, so logging cannot delay it. */
void report(ResponderEvent event)
{
  switch (event) {
  case RESPONDER_NOTHING:   /* no complete message yet */
    return;
  case RESPONDER_ANSWERED:  /* evaluated successfully */
    Serial.print((const char *)responder.rx.payload);
    Serial.print(F(" = "));
    Serial.println(responder.result);
    break;
  case RESPONDER_REFUSED:   /* mistake in the expression */
    Serial.print((const char *)responder.rx.payload);
    Serial.print(F(" : error "));
    Serial.println((int)responder.status);
    break;
  case RESPONDER_NAKED:     /* damaged message */
    Serial.println(F("Damaged frame, asked for a resend"));
    blinker_start(&statusLed, 3, millis());
    break;
  }
}

/* Runs once at start-up: sets up the LED, both serial ports and the protocol. */
void setup()
{
  pinMode(STATUS_LED, OUTPUT);
  Serial.begin(BAUD);
  boardA.begin(BAUD);
  responder_init(&responder, sendToA);
  blinker_start(&statusLed, 0, 0);
  Serial.println(F("Board B ready"));
}

/* Runs repeatedly: answer requests, check for incomplete messages, update the LED. */
void loop()
{
  /* Pass everything Board A has sent to the protocol code, which also replies. */
  while (boardA.available()) report(responder_receive(&responder, boardA.read(), millis()));
  /* Notice a message that stopped part-way through. */
  report(responder_poll(&responder, millis()));
  /* The LED flashes three times after a damaged message. */
  digitalWrite(STATUS_LED, blinker_level(&statusLed, millis()));
}
