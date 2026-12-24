#include <Adafruit_NeoPixel.h>
#include <Arduino.h>

#include "game.h"

constexpr uint8_t kPinKey1 = 0;   // ストラップ穴から遠い側
constexpr uint8_t kPinKey2 = 17;  // ストラップ穴に近い側
constexpr uint8_t kPinLed = 21;
constexpr uint8_t kPinLedPower = 40;
// LED の並びはキー番号と逆（公式ファームウェア M5DualKey-UserDemo で確認）。
constexpr uint8_t kLedKey1 = 1;
constexpr uint8_t kLedKey2 = 0;
constexpr uint32_t kMinDelayMs = 2000;
constexpr uint32_t kMaxDelayMs = 6000;
constexpr uint32_t kRefreshMs = 200;

constexpr uint32_t kOff = 0x000000;
constexpr uint32_t kWhite = 0xFFFFFF;
constexpr uint32_t kRed = 0xFF0000;
constexpr uint32_t kBlue = 0x0000FF;
constexpr uint32_t kDimRed = 0x180000;
constexpr uint32_t kDimBlue = 0x000018;

Adafruit_NeoPixel leds(2, kPinLed, NEO_GRB + NEO_KHZ800);
Game game;

void light(uint32_t key1, uint32_t key2) {
  leds.setPixelColor(kLedKey1, key1);
  leds.setPixelColor(kLedKey2, key2);
  leds.show();
}

void showLights() {
  const Winner w = game.winner();
  switch (game.state()) {
    case State::Idle:
      light(kDimRed, kDimBlue);
      break;
    case State::Waiting:
      light(kOff, kOff);
      break;
    case State::Go:
      light(kWhite, kWhite);
      break;
    case State::Result:
      light(w != Winner::Key2 ? kRed : kOff, w != Winner::Key1 ? kBlue : kOff);
      break;
  }
}

void logState() {
  const Winner w = game.winner();
  switch (game.state()) {
    case State::Idle:
      Serial.println("idle");
      break;
    case State::Waiting:
      Serial.println("waiting");
      break;
    case State::Go:
      Serial.println("go");
      break;
    case State::Result:
      Serial.printf("winner=%s foul=%u reaction=%lums\n",
                    w == Winner::Draw ? "draw" : w == Winner::Key1 ? "key1(red)" : "key2(blue)",
                    game.foul(), static_cast<unsigned long>(game.reactionMs()));
      break;
  }
}

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);  // PC 側で受信していなくても判定を止めない
  pinMode(kPinKey1, INPUT_PULLUP);
  pinMode(kPinKey2, INPUT_PULLUP);
  pinMode(kPinLedPower, OUTPUT);
  digitalWrite(kPinLedPower, HIGH);
  delay(10);
  leds.begin();
  showLights();
  logState();
}

void loop() {
  static uint32_t lastShown = 0;
  if (game.update(millis(), digitalRead(kPinKey1) == LOW, digitalRead(kPinKey2) == LOW,
                  kMinDelayMs + esp_random() % (kMaxDelayMs - kMinDelayMs + 1))) {
    showLights();
    logState();
    lastShown = millis();
  } else if (millis() - lastShown >= kRefreshMs) {
    // 電源投入直後は LED の電源が安定せず、色の送信を取りこぼすことがあるため送り直す。
    showLights();
    lastShown = millis();
  }
  // 動作確認用: '?' を受け取ったら現在の状態を返す。
  if (Serial.available() && Serial.read() == '?') {
    Serial.printf("state=%u key1=%u key2=%u uptime=%lums\n", static_cast<unsigned>(game.state()),
                  digitalRead(kPinKey1) == LOW, digitalRead(kPinKey2) == LOW, millis());
  }
}
