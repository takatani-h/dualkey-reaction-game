# Chain DualKey 早押しゲーム

M5Stack Chain DualKey（ESP32-S3、SKU: C147）1台で遊ぶ、2人用の早押しゲーム。

## 遊び方

1. 起動すると、各キーが自分の色で暗く光る（Key1＝赤、Key2＝青）。
2. 両方のキーを同時に押して離すと消灯し、試合が始まる。
3. 離してから2～6秒後のランダムなタイミングで、両方が白く光る。
4. 先に押した側だけが、自分の色で光る。
5. 結果表示から0.5秒以上たって両方のキーを離した後、もう一度同時に押すと次の試合が始まる。

Key1 はストラップ穴から遠い側、Key2 は近い側。

- 白く光る前（消灯中）に押すとお手つきで負け。その時点で相手側のライトが点く。
- 両方が同時にお手つきした場合は引き分け。
- 1 ms 単位の判定で同時だった場合は引き分けとし、両方がそれぞれの色で光る。

## 電源

- USB で使う：スイッチを中央にし、Key1 を押さずに USB を挿す。
- 電池で使う：スイッチを左右どちらかに動かす。中央で電源オフ。
- 充電：スイッチの位置に関係なく、USB を挿している間は充電される。
- 1分間操作がないとスリープし、ライトが消える（USB 接続中も同じ）。どちらかのキーを押すと待機状態に戻る。
- スリープ中は COM ポートも消える。書き込むときは、先にキーを押して復帰させる。

## 構成

- `include/game.h`：判定ロジック（ハードウェア非依存）
- `src/main.cpp`：キー入力、LED、シリアル出力
- `test/test_game/`：判定ロジックのテスト（PC 上で実行）

| 機能 | GPIO | 備考 |
| --- | --- | --- |
| Key1 / Key2 | 0 / 17 | 押すと LOW |
| LED 信号 | 21 | WS2812B 2個。Key1 が LED 1、Key2 が LED 0 |
| LED 電源 | 40 | LOW で有効（公式サンプルの HIGH では十分に ON にならない） |

出典：[公式資料](https://docs.m5stack.com/en/chain/Chain_DualKey)、[公式ファームウェア](https://github.com/m5stack/M5DualKey-UserDemo)（LED の並びと電源制御）

## ビルドとテスト（WSL）

```bash
uvx --from platformio pio run
uvx --from platformio pio test -e native
```

## 書き込み（WSL から Windows の COM ポートへ）

`COM3` は環境に合わせて変える。

```bash
cd .pio/build/dualkey
cp ~/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin .
uv.exe tool run esptool --chip esp32s3 --port COM3 --after watchdog-reset write-flash --flash-size 8MB \
  0x0 bootloader.bin 0x8000 partitions.bin 0xe000 boot_app0.bin 0x10000 firmware.bin
```

接続できない場合は、スイッチを中央にし、Key1 を押しながら USB を挿してダウンロードモードにする。

シリアル（115200 bps）には状態の変化、勝者、反応時間が出る。`?` を送ると、現在の状態と電池電圧（`battery`）、USB 電圧（`vbus`）、充電状態（`charge`：約1650 mV で充電中、約2200 mV で満充電）、直近の合図中の電池電圧の最低値（`goMin`）などを返す。

## 現状

2026年12月24日に MVP を実機へ書き込み、起動を確認した。スリープは、時間を10秒に縮めた確認版で、スリープに入ることとタイマーでの復帰を実機で確認した。

未確認：キーを押しての復帰、電池での動作、USB を挿した直後のライトの点灯。
