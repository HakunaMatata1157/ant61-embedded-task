/* Board A (Arduino Uno): takes an expression from the Serial Monitor,
 * sends it to Board B and prints the answer.
 *
 * Wiring:  A pin 11 to B pin 10,  A pin 10 to B pin 11,  GND to GND.
 * Serial Monitor: 9600 baud.
 *
 * Demo commands:  !crc   damage the next request on the wire
 *                 !drop  lose the next request completely
 */
#include <SoftwareSerial.h>

//@SHARED status_text frame requester blinker calc.h

/* ===================== Board A sketch ===================== */

/* Pins and speeds */
const uint8_t LINK_RX_PIN = 10;
const uint8_t LINK_TX_PIN = 11;
const uint8_t STATUS_LED = LED_BUILTIN;
const unsigned long BAUD = 9600;
/* The TinkerCAD Serial Monitor may not send a newline, so a pause also ends a line. */
const unsigned long LINE_PAUSE_MS = 200;

/* Program state */
SoftwareSerial boardB(LINK_RX_PIN, LINK_TX_PIN);
Requester requester;
Blinker statusLed;

/* The line being typed */
char line[FRAME_MAX_PAYLOAD + 1];
uint8_t lineLength = 0;
bool lineTooLong = false;
unsigned long lastKeyMs = 0;
unsigned long requestMs = 0;

/* Sends a finished frame to Board B. */
void sendToB(const uint8_t *data, uint8_t length) { boardB.write(data, length); }
/* Gives the protocol code the current time in milliseconds. */
uint32_t clockMs() { return millis(); }

/* Acts on a finished line: runs a demo command, or sends the expression to Board B. */
void handleLine()
{
  line[lineLength] = '\0';
  if (lineTooLong) {
    Serial.print(F("Too long: the limit is "));
    Serial.print(FRAME_MAX_PAYLOAD);
    Serial.println(F(" characters"));
  } else if (strcmp(line, "!crc") == 0) {
    requester.fault = FAULT_CORRUPT;
    Serial.println(F("Next request will be damaged"));
  } else if (strcmp(line, "!drop") == 0) {
    requester.fault = FAULT_DROP;
    Serial.println(F("Next request will be lost"));
  } else if (lineLength > 0) {
    Serial.print(F("> "));
    Serial.println(line);
    Serial.flush();                       /* finish printing before using the link */
    requestMs = millis();
    requester_start(&requester, line, lineLength);
  }
  lineLength = 0;
  lineTooLong = false;
}

/* Collects typed characters until the line is finished. */
void readConsole()
{
  while (Serial.available()) {
    char c = Serial.read();
    lastKeyMs = millis();
    if (c == '\n' || c == '\r') {
      handleLine();
      return;
    }
    if (lineLength < FRAME_MAX_PAYLOAD) line[lineLength++] = c;
    else lineTooLong = true;
  }
  if (lineLength > 0 && millis() - lastKeyMs > LINE_PAUSE_MS) handleLine();
}

/* Prints how many attempts the request took and how long it took. */
void printAttempts()
{
  Serial.print(F("   ("));
  Serial.print(requester.attempts);
  Serial.print(requester.attempts == 1 ? F(" attempt, ") : F(" attempts, "));
  Serial.print(millis() - requestMs);
  Serial.println(F(" ms)"));
}

/* Runs once at start-up: sets up the LED, both serial ports and the protocol. */
void setup()
{
  pinMode(STATUS_LED, OUTPUT);
  Serial.begin(BAUD);
  boardB.begin(BAUD);
  requester_init(&requester, sendToB, clockMs);
  blinker_start(&statusLed, 0, 0);
  Serial.println(F("Board A ready. Type an expression, e.g. -sqrt(2+4.25*8)"));
}

/* Runs repeatedly: check for replies, act on them, read the keyboard, update the LED. */
void loop()
{
  /* Pass everything Board B has sent to the protocol code. */
  while (boardB.available()) requester_receive(&requester, boardB.read());

  /* Then act on the state of the current request. */
  switch (requester_poll(&requester)) {
  case REQUEST_IDLE:        /* nothing in progress: accept input */
    readConsole();
    break;
  case REQUEST_WAITING:     /* no answer yet */
    break;
  case REQUEST_RESULT:      /* Board B sent an answer */
    Serial.print(F("= "));
    Serial.print((const char *)requester.rx.payload);
    printAttempts();
    break;
  case REQUEST_REFUSED:     /* Board B found a mistake in the expression */
    Serial.print(F("Error: "));
    Serial.print(calc_status_text(requester.rx.payload[0]));
    Serial.print(F(" at character "));
    Serial.print(requester.rx.payload[1] + 1);
    printAttempts();
    break;
  case REQUEST_FAILED:      /* every attempt failed */
    Serial.print(F("No reply from Board B"));
    printAttempts();
    blinker_start(&statusLed, 3, millis());
    break;
  }
  /* The LED flashes three times after a failed request. */
  digitalWrite(STATUS_LED, blinker_level(&statusLed, millis()));
}
