#include <stdio.h>
#include <firmware.ino>

void tick(uint32_t timeMs) {
    clockMs = timeMs;
    loop();
}

int main() {
    setup();
    tick(0);
    startLevel = LOW;
    tick(100);
    if (clockMs < 140) tick(140);
    startLevel = HIGH;
    tick(380);
    tick(460);
    tick(4500);
    printf("warning PWM = %d\n", pwm);
    if (pwm != 127) return 2;
    tick(8500);
    printf("emergency entry PWM = %d\n", pwm);
    return pwm == 0 ? 0 : 1;
}
