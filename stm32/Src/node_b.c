/* Board B (STM32F3 Discovery): receives an expression from Board A,
 * evaluates it and sends back the answer.
 *
 * The LEDs count answered requests in binary, and all flash three times
 * after a damaged frame. The PC terminal shows a log. */
#include "blinker.h"
#include "clock.h"
#include "led.h"
#include "responder.h"
#include "serial.h"

#define CONSOLE_BAUD 115200
#define LINK_BAUD    38400

/* Program state */
static Responder responder;
static Blinker   blinker;
static uint8_t   answered = 0;

/* Sends a finished frame over the link to Board A. */
static void send_to_a(const uint8_t *data, uint8_t length) { sendBytes(data, length, &LINK_PORT); }
/* Prints text on the PC terminal. */
static void print(const char *text) { sendString(text, &CONSOLE_PORT); }

/* Logs what just happened on the PC terminal.
 * The reply is already queued by now, so logging cannot delay it. */
static void report(ResponderEvent event)
{
    switch (event) {
    case RESPONDER_NOTHING:     /* no complete message yet */
        return;
    case RESPONDER_ANSWERED:    /* evaluated successfully */
        answered++;
        print((const char *)responder.rx.payload);
        print(" = ");
        print(responder.result);
        break;
    case RESPONDER_REFUSED:     /* mistake in the expression */
        print((const char *)responder.rx.payload);
        print(" : error");
        break;
    case RESPONDER_NAKED:       /* damaged message */
        print("Damaged frame, asked for a resend");
        blinker_start(&blinker, 3, clock_ms());
        break;
    }
    print("\r\n");
}

/* Sets up the board, then loops: answer requests, check for incomplete messages,
 * update the LEDs. */
int main(void)
{
    uint8_t byte;

    clock_init();
    led_init();
    SerialInitialise(CONSOLE_BAUD, &CONSOLE_PORT);
    SerialInitialise(LINK_BAUD, &LINK_PORT);
    responder_init(&responder, send_to_a);
    print("Board B ready\r\n");

    while (1) {
        /* Pass everything Board A has sent to the protocol code, which also replies. */
        while (SerialRead(&LINK_PORT, &byte)) report(responder_receive(&responder, byte, clock_ms()));
        /* Notice a message that stopped part-way through. */
        report(responder_poll(&responder, clock_ms()));

        /* Flash after a damaged frame, otherwise show the number of answers in binary. */
        if (blinker.flashes) led_set_all(blinker_level(&blinker, clock_ms()) ? 0xFF : 0x00);
        else led_set_all(answered);
    }
}
