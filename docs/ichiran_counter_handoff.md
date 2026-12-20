# 味に集中できないカウンター｜Codex CLI 引き継ぎ

一蘭の[味集中カウンターキット](https://www.ichiranstore.com/shop/g/g9801658/)を改造し、食事中に突然チャルメラが鳴ったり、丼が少しずつ回ったりする装置を作る。回転が始まる前にモーター音で気づかれないよう、静かに動かす。

## 1. 次に進める作業

Arduino Uno R4 Minimaで [統合スケッチ](../ichiran/ichiran.ino) を使用する。回転台、チャルメラ、のれんはそれぞれ独立して動く。

| 項目 | 現在の状態 |
|---|---|
| 実機確認済み | D7からのチャルメラ再生、D8の25 kHz PWMによる静音化と速度調整、D9による方向固定 |
| 実機での観察 | 負荷によってはPWM値90前後で始動。120で始動してすぐ100に落とすと回転を維持。100で約18秒／周（約3.3 rpm） |
| 次に実機確認 | 始動を200 msに固定した場合の再現性、ランダム運転、再生と回転の同時動作、停止操作 |
| 将来の候補 | 丼を載せたことの自動検知 |
| 今回の対象外 | 再生途中のチャルメラ停止、回転方向の自動反転 |

現段階では操作者がシリアルで開始する。起動だけで回転させない。重量検知機能はまだない。Uno R4のMinima／WiFiの別とボードパッケージのバージョンは未記録のため、ビルド対象は手元の環境で確認する。

## 2. 配線と制御の前提

### 回転台

TTギヤードモーター1台を自作DRV8835シールドのAチャンネルで制御する。減速比は1:48と推定。構造の簡単さを優先し、回転台は出力軸に直結している。回転数のフィードバックはない。

| 接続先 | 配線・設定 |
|---|---|
| VCC | Uno R4の5 V |
| VM | モーター用外部5 V。Arduinoの5 Vピンからモーターを給電しない |
| GND | Uno R4、ドライバ、モーター用電源のマイナスを共通化 |
| MODE | 対GNDで4.85 Vを実測。PHASE/ENABLEモード |
| AIN1 / APHASE | D9。HIGH固定で実験時と同じ方向 |
| AIN2 / AENBL | D8。25 kHz PWM、HIGHの割合で駆動量を指定 |
| AOUT1 / AOUT2 | TTモーターの2本のリード線 |

**D8が速度、D9が方向。** MODE端子は外見上未接続でも実測ではHIGH。D8をHIGHに固定してD9にPWMを出すと正逆転を高速に切り替えるため、指令値の中央で止まって見え、両端で逆向きに最大回転する。停止時はD8のデューティを0%にする。DRV8835はこのときブレーキ動作になる。

Uno R4の標準コアに含まれる `pwm.h` の `PwmOut` を使う。D8での動作は実機確認済み。周波数指定を維持するため、同じピンに `analogWrite()` を併用しない。指令値は0〜255で、`pulse_perc()` に渡す値は `指令値 × 100.0 / 255`。120は約47%、100は約39%。PWM値は回転数の指定ではない。

### 呼出ボタン

元の電池とスピーカーを使い、PC817でボタンの両電極を一時的に導通させる。手押し機能も残す。スピーカーが右、電源スイッチが下に見える部品面を基準に、BAT3ホルダー直下の横並びの穴は左がA、右がB。非押下時に赤プローブをA、黒をBに当てて+3.35 Vを実測した。

| PC817 | 配線 |
|---|---|
| 1 アノード | D7から470 Ωの直列抵抗を経由（5 V出力用の設計値） |
| 2 カソード | Uno R4のGND |
| 3 エミッタ | 一蘭基板のB |
| 4 コレクタ | 一蘭基板のA |

一蘭基板とArduinoのGNDは接続しない。D7を200 msだけHIGHにし、LOWでボタンを離す。以降の音声再生は一蘭基板が行う。D7をLOWに戻しても曲の途中停止はできない。再生中の再押下に対する音声ICの挙動は未確認。

### のれん（ES08AⅡ）

`ichiran/ichiran.ino` の `NOREN_PIN` はD6（信号線）。初回ののれん操作でServoライブラリの出力を開始する。閉じた位置は `NOREN_CLOSED`（120°）、開いた位置は `NOREN_OPEN`（20°）。シリアルに表示する角度は指令値で、実測値ではない。

## 3. 操作とタイミング

USBシリアルは115200 bps。小文字1文字で処理し、改行、空白、未知の文字は無視する。以前の調整用の数値入力はこのスケッチには含めない。

| 入力 | 動作 |
|---|---|
| 電源投入・リセット | D7はLOW、D8は0%。自動運転は無効 |
| `a` | どの状態でも呼出ボタンを200 ms押す。押下中の再入力はその時点から200 msに延長 |
| `b` | 回転台だけ自動運転を解除し、手動で連続回転。停止には `s` を使う |
| `r` | 回転を止め、のれんを閉じ、3機能の待機時間を別々に抽選する。再入力で全ての待機をやり直す |
| `t` | のれんを120°にし、2秒後に20°、さらに2秒後に120°に戻して終了 |
| `o` / `c` | のれんのテスト・自動開閉を解除し、開く / 閉じる |
| `n` | のれんを閉じて自動開閉を開始。閉じて5〜20秒、開いて2〜5秒を毎回ランダムに決める。回転台とは独立 |
| `s` | 回転台を停止し、のれんのテスト・自動開閉も解除。使用中のサーボは120°を保持。チャルメラの自動再生を解除。再生中の音は最後まで流れる |

チャルメラは初回も以降も5〜20秒の間隔で鳴らす。手動の `a` でも次の間隔を引き直す。回転とのれんのタイミングは変わらない。

回転台の自動運転は次の3段階を繰り返す。毎回、停止時間と回転時間を引き直す。

1. **待機**　5,000〜20,000 ms停止する。
2. **始動**　PWM値120で200 ms駆動する。
3. **通常回転**　PWM値100に下げ、始動から合計2,000〜5,000 msで停止する。始動の200 msは合計時間に含む。

定常速度からの目安は1秒約20°、1回約40〜100°。始動や負荷によって変動するので、角度の一致を合否条件にはしない。通常動作の時間管理は `millis()` の差分を使い、シリアル入力や他の機能を待たせない。

## 4. 実機確認の順序

最初は丼を外し、モーター電源をすぐ切れる状態で試す。軸直結のため、滑り、偏心、ぐらつきを確認してから空の丼、次に冷水で想定重量まで段階的に試す。熱いスープでの試験は避ける。回転しないまま通電が続く場合は直ちに停止する。

- [ ] 起動・リセット時に意図しない回転や呼び出しがない。
- [ ] `b` で始動し、200 ms後に100へ移行しても回転を維持する。`s` で停止する。
- [ ] `r` 直後は静止し、5〜20秒後に2〜5秒回る。複数周期で待機時間と回転時間を確認する。
- [ ] 回転中の `a` でメロディーが鳴り、回転の終了時刻が変わらない。待機中の `a` でも同様に確認する。
- [ ] 待機中、始動中、通常回転中の各状態で `s` を送り、30秒を超えても再始動しない。
- [ ] 想定重量で繰り返し始動できる。始動に失敗する場合は、まず始動時間とPWM値を記録し、1項目ずつ調整する。

`s` はソフトウェア上の停止指令。シリアル切断だけでは停止しない。現状はモーターの拘束や丼の有無を自動検出しない。

## 5. 旧参考スケッチ（回転台と手動チャルメラのみ）

```cpp
#include <Arduino.h>
#include "pwm.h"

constexpr int CALL_PIN = 7;
constexpr int ENABLE_PIN = 8;
constexpr int PHASE_PIN = 9;
constexpr int START_SPEED = 120;
constexpr int NORMAL_SPEED = 100;
constexpr unsigned long BOOST_MS = 200;
constexpr unsigned long CALL_MS = 200;
constexpr long WAIT_MIN = 10000, WAIT_MAX = 30000;
constexpr long RUN_MIN = 2000, RUN_MAX = 5000;

PwmOut motor(ENABLE_PIN);
enum class State { Stopped, Waiting, Running };
State state = State::Stopped;
bool automatic = false;
bool boosting = false;
bool pressing = false;
unsigned long stateSince = 0, durationMs = 0, pressSince = 0;

void setSpeed(int value) {
  motor.pulse_perc(value * 100.0f / 255.0f);
}

void stopMotor(unsigned long now) {
  setSpeed(0);
  boosting = false;
  stateSince = now;
  state = automatic ? State::Waiting : State::Stopped;
  if (automatic) durationMs = random(WAIT_MIN, WAIT_MAX + 1);
  Serial.println(automatic ? "Waiting" : "Stopped");
}

void startMotor(unsigned long now) {
  state = State::Running;
  stateSince = now;
  if (automatic) durationMs = random(RUN_MIN, RUN_MAX + 1);
  boosting = true;
  setSpeed(START_SPEED);
  Serial.println("Running");
}

void setup() {
  Serial.begin(115200);
  pinMode(CALL_PIN, OUTPUT);
  digitalWrite(CALL_PIN, LOW);
  pinMode(PHASE_PIN, OUTPUT);
  digitalWrite(PHASE_PIN, HIGH);
  if (!motor.begin(25000.0f, 0.0f)) {
    pinMode(ENABLE_PIN, OUTPUT);
    digitalWrite(ENABLE_PIN, LOW);
    while (true) {
      Serial.println("PWM initialization failed");
      delay(1000);
    }
  }
  randomSeed(analogRead(A0));  // A0が未使用の想定
  Serial.println("Ready");
}

void loop() {
  unsigned long now = millis();
  if (Serial.available() > 0) {
    switch (Serial.read()) {
      case 'a':
        digitalWrite(CALL_PIN, HIGH);
        pressing = true;
        pressSince = now;
        Serial.println("Charumera");
        break;
      case 'b':
        automatic = false;
        startMotor(now);
        break;
      case 'r':
        automatic = true;
        stopMotor(now);
        break;
      case 's':
        automatic = false;
        stopMotor(now);
        break;
    }
  }

  if (pressing && now - pressSince >= CALL_MS) {
    digitalWrite(CALL_PIN, LOW);
    pressing = false;
  }

  const unsigned long elapsed = now - stateSince;
  if (state == State::Waiting && elapsed >= durationMs) {
    startMotor(now);
  } else if (state == State::Running) {
    if (automatic && elapsed >= durationMs) {
      stopMotor(now);
    } else if (boosting && elapsed >= BOOST_MS) {
      setSpeed(NORMAL_SPEED);
      boosting = false;
    }
  }
}
```

## 6. 参照資料

- [TI DRV8835 データシート](https://www.ti.com/lit/ds/symlink/drv8835.pdf) の7.4.1、表4でPHASE/ENABLEの動作を確認できる。
- [ArduinoCore-renesas の pwm.h](https://github.com/arduino/ArduinoCore-renesas/blob/main/cores/arduino/pwm.h) に周波数とデューティを指定する `begin(float, float)` および `pulse_perc(float)` の定義がある。
