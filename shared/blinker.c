#include "blinker.h"

/* Starts a series of flashes. 0 flashes turns the LED off. */
void blinker_start(Blinker *b, uint8_t flashes, uint32_t now_ms)
{
    b->flashes = flashes;
    b->start_ms = now_ms;
}

/* Works out from the time whether the LED should be on right now. */
uint8_t blinker_level(Blinker *b, uint32_t now_ms)
{
    uint32_t phase = (now_ms - b->start_ms) / BLINK_MS;

    if (b->flashes == 0) return 0;
    if (phase >= 2UL * b->flashes) {
        b->flashes = 0;
        return 0;
    }
    return (phase & 1) == 0;
}
