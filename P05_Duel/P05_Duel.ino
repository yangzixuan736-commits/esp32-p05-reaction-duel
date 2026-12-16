#include "Board.h"
#include <esp_random.h>

enum RoundState { IDLE, READY, GO_NOW, CHECK_TIE, RESULT };
RoundState state = IDLE;
uint32_t armedAt = 0, waitMs = 0, goAt = 0, firstAt = 0;
int firstPlayer = 0;

void resetRound() {
  state = IDLE;
  board::color(0, 0, 0);
  board::dashes();
  Serial.println("Release K1 and K2, then press K3 to start. K4 resets.");
}

void falseStart(bool left, bool right) {
  state = RESULT;
  int offender = left && right ? 12 : (left ? 1 : 2);
  board::color(28, 0, 0);
  board::showNumber(offender);
  board::beep(220, 240);
  Serial.printf("False start: %d (12 = both)\n", offender);
}

void finishRound(bool tie) {
  state = RESULT;
  uint32_t elapsed = firstAt - goAt;
  if (tie) board::color(14, 14, 14);
  else if (firstPlayer == 1) board::color(0, 0, 28);
  else board::color(26, 6, 0);
  board::showNumber(int(elapsed));
  board::beep(tie ? 880 : 1320, 130);
  if (tie) Serial.printf("Tie, first press %lu ms\n", (unsigned long)elapsed);
  else Serial.printf("Player %d wins in %lu ms\n", firstPlayer, (unsigned long)elapsed);
}

void setup() {
  Serial.begin(115200);
  board::beginKeys();
  board::beginDisplay();
  board::beginPixels();
  resetRound();
}

void loop() {
  bool start = board::pressed(2);
  bool reset = board::pressed(3);
  // 直接采样选手按键的首次低电平，避免把去抖等待算成反应时间。
  bool left = board::down(0), right = board::down(1);
  uint32_t now = millis();

  if (reset) {
    resetRound();
  } else if (state == IDLE || state == RESULT) {
    if (start && (left || right)) {
      Serial.println("Release both player keys first.");
    } else if (start) {
      waitMs = 2000 + esp_random() % 3001;
      board::color(18, 14, 0);
      board::dashes();
      Serial.println("Ready... wait for GREEN");
      armedAt = millis();
      state = READY;
    }
  } else if (state == READY) {
    if (left || right) {
      falseStart(left, right);
    } else if (now - armedAt >= waitMs) {
      board::color(0, 30, 0);
      goAt = millis();
      state = GO_NOW;
      board::beep(1047, 65);
      Serial.println("GO!");
    }
  } else if (state == GO_NOW) {
    if (now - goAt >= 5000) {
      state = RESULT;
      board::color(0, 0, 0);
      board::dashes();
      board::beep(196, 250);
      Serial.println("Time out");
    } else if (left || right) {
      firstAt = now;
      firstPlayer = left ? 1 : 2;
      state = CHECK_TIE;
      if (left && right) finishRound(true);
    }
  } else if (state == CHECK_TIE) {
    bool other = firstPlayer == 1 ? right : left;
    if (other && now - firstAt <= 5) finishRound(true);
    else if (now - firstAt >= 5) finishRound(false);
  }
  delay(1);
}
