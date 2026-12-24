#include <Adafruit_NeoPixel.h>
#include <Arduino.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>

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
constexpr uint32_t kSleepAfterMs = 5 * 60 * 1000;  // 操作がないまま、スリープするまでの時間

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

// LED の電源を切ってディープスリープに入る。どちらかのキーを押すと再起動して復帰する。
void enterSleep() {
  Serial.println("sleep");
  light(kOff, kOff);
  delay(10);
  digitalWrite(kPinLedPower, LOW);
  gpio_hold_en(static_cast<gpio_num_t>(kPinLedPower));
  gpio_deep_sleep_hold_en();

  for (const uint8_t pin : {kPinKey1, kPinKey2}) {
    const auto gpio = static_cast<gpio_num_t>(pin);
    rtc_gpio_pullup_en(gpio);
    rtc_gpio_pulldown_dis(gpio);
  }
  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);  // プルアップを保つ
  esp_sleep_enable_ext1_wakeup((1ULL << kPinKey1) | (1ULL << kPinKey2), ESP_EXT1_WAKEUP_ANY_LOW);
  esp_deep_sleep_start();
}

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);  // PC 側で受信していなくても判定を止めない
  // スリープ前に設定した端子の固定を解除する。
  gpio_deep_sleep_hold_dis();
  gpio_hold_dis(static_cast<gpio_num_t>(kPinLedPower));
  rtc_gpio_deinit(static_cast<gpio_num_t>(kPinKey1));
  rtc_gpio_deinit(static_cast<gpio_num_t>(kPinKey2));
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
  static uint32_t lastActive = millis();
  const bool down1 = digitalRead(kPinKey1) == LOW;
  const bool down2 = digitalRead(kPinKey2) == LOW;
  if (down1 || down2) lastActive = millis();
  if (game.update(millis(), down1, down2,
                  kMinDelayMs + esp_random() % (kMaxDelayMs - kMinDelayMs + 1))) {
    showLights();
    logState();
    lastShown = lastActive = millis();
  } else if (millis() - lastShown >= kRefreshMs) {
    // 電源投入直後は LED の電源が安定せず、色の送信を取りこぼすことがあるため送り直す。
    showLights();
    lastShown = millis();
  }
  // 動作確認用: '?' を受け取ったら現在の状態を返す。
  if (Serial.available() && Serial.read() == '?') {
    Serial.printf("state=%u key1=%u key2=%u wake=%d uptime=%lums\n", static_cast<unsigned>(game.state()),
                  down1, down2,
                  static_cast<int>(esp_sleep_get_wakeup_cause()), millis());
  }
  if (millis() - lastActive >= kSleepAfterMs) enterSleep();
}
