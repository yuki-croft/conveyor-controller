#pragma once
#include <stdint.h>

enum { LOW, HIGH, INPUT, OUTPUT, INPUT_PULLUP, A0 };
uint32_t clockMs = 0;
int startLevel = HIGH;
int resetLevel = HIGH;
int pwm = -1;
unsigned long echoUs = 300;

uint32_t millis() { return clockMs; }
void pinMode(int, int) {}
void digitalWrite(int, int) {}
void delayMicroseconds(int) {}
void tone(int, int) {}
void noTone(int) {}
int analogRead(int) { return 1023; }
int digitalRead(int pin) { return pin == 12 ? startLevel : resetLevel; }
unsigned long pulseIn(int, int, unsigned long) { return echoUs; }
void analogWrite(int pin, int value) {
    if (pin == 5) pwm = value;
}
