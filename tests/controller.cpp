#include <assert.h>
#include <stdio.h>
#include <firmware.ino>

void verifyLimits(uint32_t epoch) {
    Controller unit;
    unit.buttons(true, false);
    unit.sample(5, epoch);
    unit.sample(4, epoch + 70);
    unit.sample(4, epoch + 4070);
    assert(unit.state() == RUNNING);
    unit.sample(4, epoch + 4071);
    assert(unit.state() == WARNING && unit.output(255) == 127);
    unit.sample(4, epoch + 8070);
    assert(unit.state() == WARNING);
    unit.sample(4, epoch + 8071);
    assert(unit.state() == EMERGENCY && unit.output(255) == 0);
    unit.sample(7, epoch + 9000);
    unit.buttons(true, false);
    assert(unit.state() == EMERGENCY);
    unit.buttons(true, true);
    assert(unit.state() == READY && unit.output(255) == 0);
}

void verifyMovement() {
    Controller unit;
    unit.buttons(true, false);
    unit.sample(5, 0);
    unit.sample(5, 70);
    unit.sample(5, 5000);
    assert(unit.state() == WARNING);
    unit.sample(3, 5100);
    assert(unit.state() == RUNNING);
    unit.sample(3, 5200);
    unit.sample(3, 9300);
    assert(unit.state() == WARNING);
    unit.sample(6, 9400);
    assert(unit.state() == RUNNING);
    unit.buttons(true, false);
    assert(unit.state() == READY);
    unit.buttons(true, false);
    unit.sample(5, 21000);
    assert(unit.state() == RUNNING);
}

void cycle(uint32_t now) {
    clockMs = now;
    loop();
}

void verifySensorLoss() {
    setup();
    cycle(0);
    assert(pwm == 0);
    startLevel = LOW;
    cycle(1);
    cycle(30);
    assert(pwm == 0);
    cycle(31);
    assert(pwm == 255);
    cycle(500);
    assert(pwm == 255);
    echoUs = 0;
    cycle(600);
    assert(pwm == 0 && controller.state() == EMERGENCY);
    echoUs = 420;
    cycle(700);
    assert(pwm == 0);
    resetLevel = LOW;
    cycle(800);
    cycle(830);
    assert(controller.state() == READY && pwm == 0);
    resetLevel = HIGH;
    startLevel = HIGH;
    cycle(900);
    cycle(930);
    startLevel = LOW;
    cycle(1000);
    cycle(1030);
    assert(pwm == 255);
}

int main() {
    verifyLimits(0);
    verifyLimits(UINT32_MAX - 2000);
    verifyMovement();
    verifySensorLoss();
    puts("All controller checks passed.");
}
