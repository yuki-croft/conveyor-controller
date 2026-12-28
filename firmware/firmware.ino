#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "controller.h"

constexpr int motor = 5, forwardPin = 3, reversePin = 4;
constexpr int trig = 6, echoPin = 7, buzzer = 8;
constexpr int green = 9, yellow = 10, red = 11;
constexpr int startPin = 12, resetPin = 13;
constexpr int maxAdc = 1023, maxPwm = 255;
constexpr uint32_t sampleMs = 70, echoTimeoutUs = 30000;
constexpr uint32_t warnBeatMs = 500, stopBeatMs = 200;
constexpr int warnHz = 1000, stopHz = 1600;
LiquidCrystal_I2C lcd(0x27, 16, 2);
Controller controller;
Button startButton, resetButton;
uint32_t sampledAt = 0;
int distanceCm = 0;

void setup() {
    const int outputs[] = {motor, forwardPin, reversePin, trig, buzzer, green, yellow, red};
    for (int pin : outputs) pinMode(pin, OUTPUT);
    analogWrite(motor, 0);
    digitalWrite(forwardPin, HIGH);
    digitalWrite(reversePin, LOW);
    pinMode(echoPin, INPUT);
    pinMode(startPin, INPUT_PULLUP);
    pinMode(resetPin, INPUT_PULLUP);
    lcd.init();
    lcd.backlight();
}

int readDistance() {
    digitalWrite(trig, LOW);
    delayMicroseconds(2);
    digitalWrite(trig, HIGH);
    delayMicroseconds(10);
    digitalWrite(trig, LOW);
    const unsigned long us = pulseIn(echoPin, HIGH, echoTimeoutUs);
    return us * 17UL / 1000UL;
}

void displayState(int pwm) {
    static int lastMode = -1, lastValue = -1;
    const State mode = controller.state();
    const int value = mode == WARNING ? distanceCm : pwm;
    if (lastMode == mode && lastValue == value) return;
    lastMode = mode;
    lastValue = value;
    const char* titles[] = {"SYSTEM READY", "RUNNING", "WARNING", "EMERGENCY STOP"};
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(titles[mode]);
    lcd.setCursor(0, 1);
    switch (mode) {
        case READY: lcd.print("PUSH START"); break;
        case RUNNING: lcd.print("PWM "); lcd.print(pwm); break;
        case WARNING: lcd.print("JAM cm "); lcd.print(distanceCm); break;
        case EMERGENCY: lcd.print("PUSH RESET"); break;
    }
}

void signalState(uint32_t now) {
    const State mode = controller.state();
    const bool flash = (now / stopBeatMs) % 2 == 0;
    digitalWrite(green, mode == RUNNING);
    digitalWrite(yellow, mode == WARNING);
    digitalWrite(red, mode == EMERGENCY && flash);
    if (mode == WARNING && (now / warnBeatMs) % 2 == 0) tone(buzzer, warnHz);
    else if (mode == EMERGENCY && flash) tone(buzzer, stopHz);
    else noTone(buzzer);
}

void loop() {
    const uint32_t now = millis();
    const bool start = startButton.pressed(digitalRead(startPin) == LOW, now);
    const bool reset = resetButton.pressed(digitalRead(resetPin) == LOW, now);
    const State before = controller.state();
    controller.buttons(start, reset);
    const State mode = controller.state();
    if (mode == RUNNING || mode == WARNING) {
        if (before == READY || now - sampledAt >= sampleMs) {
            sampledAt = now;
            distanceCm = readDistance();
            controller.sample(distanceCm, millis());
        }
    }
    const int pwm = controller.output(analogRead(A0) * 1L * maxPwm / maxAdc);
    analogWrite(motor, pwm);
    signalState(millis());
    displayState(pwm);
}
