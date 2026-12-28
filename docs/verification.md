# 하드웨어와 검증 기록

[프로젝트 개요](../README.md) · [스케치](../firmware/firmware.ino)

## Uno R3 핀 구성

| 신호 | 연결 | 용도 |
|---|---|---|
| D3, D4 | L293B IN1, IN2 | 정방향 고정 |
| D5 | L293B Enable | 기어드 DC 모터 PWM |
| D6, D7 | HC-SR04 Trig, Echo | 70 ms 간격으로 측정, 응답 제한 30 ms |
| D8 | 수동 부저 | 경고 1 kHz, 긴급 정지 1.6 kHz |
| D9, D10, D11 | 녹색, 황색, 적색 LED | 각 330 Ω 저항, 긴급 정지 시 적색 점멸 |
| D12, D13 | 시작, 리셋 스위치 | 내부 풀업, 누르면 LOW |
| A0 | 10 kΩ 가변저항 | 0~1023을 0~255로 변환 |
| A4, A5 | LCD SDA, SCL | 16×2 I²C, 주소 0x27 |

시제품은 모터 구동부에 외부 9 V 배터리와 1N4001 다이오드 4개를 사용했습니다. 이 표는 펌웨어 신호를 정리한 자료입니다. 전원 회로의 정격과 보호 성능은 검증 범위에 포함되지 않습니다.

## 펌웨어 빌드

저장소 루트에서 Arduino CLI로 실행합니다.

~~~sh
arduino-cli core update-index
arduino-cli core install arduino:avr@1.8.8
arduino-cli lib update-index
arduino-cli lib install "LiquidCrystal I2C@1.1.2"
arduino-cli compile --fqbn arduino:avr:uno firmware
~~~

프로그램 저장 공간은 6,558 / 32,256 바이트, 전역 변수는 409 / 2,048 바이트를 사용했습니다.

## 보드 없이 동작 검증

Clang으로 스케치와 가짜 Arduino 입출력을 함께 빌드합니다.

~~~sh
clang++ -std=c++11 -Itests/fakes -Ifirmware tests/controller.cpp -o controller.exe
./controller.exe
clang++ -std=c++11 -Itests/fakes -Ifirmware tests/transition.cpp -o transition.exe
./transition.exe
~~~

| 시험 입력 | 확인한 결과 |
|---|---|
| 시작 버튼 29 ms, 30 ms, 계속 누름 | 대기 후 한 번만 운전 시작 |
| 정체 4,000 / 4,001 ms | 정상 / 경고 |
| 정체 8,000 / 8,001 ms | 경고 / 정지 |
| 32비트 시계가 최댓값을 넘어감 | 동일한 시간 경계 유지 |
| 경고 중 5 → 3 cm 또는 3 → 6 cm | 정상 복귀 |
| 운전 중 Echo 무응답 후 정상 신호 | 정지 유지 |
| 리셋 후 시작 버튼 재입력 | 대기 후 별도 운전 시작 |
| 최대 설정에서 경고 후 긴급 정지 | 전환 주기 PWM 0 |

[경계 조건과 오류 입력](../tests/controller.cpp) 및 [전환 회귀 테스트](../tests/transition.cpp)는 각각 독립 프로세스로 실행합니다. 테스트는 LCD 가독성, 모터 관성, 부저 음량을 평가하지 않습니다. 거리 측정 중에는 최대 30 ms 동안 버튼 처리가 지연될 수 있습니다.

## 실물 재시험 항목

1. 모터를 분리한 상태에서 시작과 리셋 버튼의 유휴 입력, LCD 주소, 각 LED 출력을 확인합니다.
2. 고정된 시험 물체로 경고와 정지 전환 시각을 기록하고, 물체 제거 후에도 정지가 유지되는지 확인합니다.
3. 센서 무응답에 따른 정지 빈도와 정상 통과 중 오경보 빈도를 따로 기록합니다.
