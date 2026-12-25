# B-Fox Receiver for M5Stack StopWatch

[English](README.en.md)

[M5Stack StopWatch](https://docs.m5stack.com/en/core/StopWatch)(ESP32-S3 / 円形AMOLED)で動く B-Fox 受信機です。機能は [iOS版](../BFoxReceiverForIOS/README.md) に準じ、画面と操作を本体に合わせています。

## 画面

| 画面 | 内容 |
|---|---|
| レーダー | 最も強いビーコンを中央に表示。円の大きさ・濃さと外周ゲージが電波強度を表す |
| リスト | 検出中のビーコンを強い順に表示(上下にドラッグでスクロール) |
| 設定 | Major(0〜9)、RSSI表示、音声案内、触覚フィードバック、案内間隔、音量、明るさ、言語、バージョン |

上部には電池の残量が出ます。充電中は稲妻マークが付き、15%以下では赤くなります。

周囲の小さな円は強い順に並ぶだけで、**方角を示すものではありません**。

## 操作

| 操作 | 動作 |
|---|---|
| 左右スワイプ | 画面の切り替え(レーダー → リスト → 設定) |
| 上下スワイプ | リスト: スクロール / 設定: 項目の移動 |
| タップ(設定) | 中央の左右で値を変更、その上下で項目を移動 |
| C2ボタン(黄) | レーダーとリストの切り替え。設定からはレーダーへ戻る |

C1ボタン(青)は使いません。

設定は自動で保存され、Major の変更は再起動なしで反映されます。

## 案内

- **音声案内**: 番号と5段階の強度を読み上げます。ビーコンがないときは効果音が鳴ります。音声素材がない場合は、番号の回数のビープ(強いほど高音)で代用します。
- **触覚フィードバック**: 番号の回数だけ、強度に応じた強さで振動します(最大10回)。

## 省電力

- 60秒操作がないと減光します。
- 案内がオンのときは、3分操作がないと画面だけ消えます(タッチかC2ボタンで復帰)。
- USB給電なしで、操作も検出もない状態が10分続くと電源が切れます。

## iOS版との違い

- Proximity UUID は B-Fox の標準値に固定です。カメラがないため QR コードの読み取りはありません。
- RSSI は時定数0.7秒で平滑化しています。

## ビルドと書き込み

ESP-IDF v6.0 で確認しています。書き込むと出荷時のファームウェアは上書きされます。

```sh
idf.py build
idf.py -p PORT flash
```

書き込めない場合は、USB接続したまま緑のLEDが点滅するまで電源ボタンを長押しし、ダウンロードモードにしてください。

### 音声素材の生成

Gemini TTS で日本語・英語の素材(計30本)を `main/audio/` に生成します。

```sh
export GEMINI_API_KEY=...
python3 tools/gen_voice.py
idf.py reconfigure build
```

気に入らない素材は `--only ja_1` のように指定して作り直せます。

### 画面フォントの生成

文字は [BIZ UDPゴシック](https://github.com/google/fonts/tree/main/ofl/bizudpgothic)(SIL OFL 1.1、`main/font/OFL.txt`)から、使う文字だけを埋め込んでいます。`main/ui.cc` の表示文字列に新しい文字を足したときは作り直してください(Pillow が必要)。

```sh
python3 tools/gen_font.py FONT_DIR   # BIZUDPGothic-Regular.ttf と -Bold.ttf のあるフォルダ
```

### テスト

```sh
test/run.sh        # PC上の単体テスト
```

`idf.py menuconfig` の **B-Fox Receiver → Enable debug console** を有効にすると、`tools/debug_console.py` から模擬ビーコンの表示やスクリーンショットの取得ができます。
