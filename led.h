#ifndef __LED_H__
#define __LED_H__

#include "pmsis.h"

typedef enum {
    Red,
    Blue,
    Green
} LedColor;

typedef enum {
    On,
    Off
} LedPower;

void led(LedColor color, LedPower power);
void ledFlash(LedColor color);
void ledBlink(LedColor color); // currently ledBlink/Flash is blocking, so keep that in mind.
// TODO: make led handling sit in its own thread.
void configureLEDs();

#endif // __LED_H__
