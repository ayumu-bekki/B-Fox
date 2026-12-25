[English documentation is available here](./README.en.md)

# B-Fox
![B-Fox logo](./docs/logo.svg)

# B-Fox App Store (iOS)
[![B-Fox Receiver for iOS](./docs/appstore.png)](https://apps.apple.com/jp/app/b-fox-receiver/id6759365457)

https://apps.apple.com/jp/app/b-fox-receiver/id6759365457

# B-Fox Beacon Control Panel
https://ayumu-bekki.github.io/B-Fox/bfox_beacon/web_client/

## 概要
B-Fox は、Bluetooth Low Energy (BLE) を利用し、Foxハンティングの遊びを再現・実現するためのオープンソースプロジェクトです。
導入・参加の障壁を下げ、「電波の強弱で隠し場所を探す」という無線方向探索のコアな楽しさを手軽に実現することを目指しています。

このプロジェクトを始めるにあたり、既存のFoxハンティング・ARDFに以下のような課題があり手軽でないと感じていました。
- 送信機・受信機のコストが高い
- 運用(ビーコン設置)に免許が必要
- アマチュア無線の帯域を利用するため、商用利用が不可 
- ARDFは競技のため厳格なルールがある

そこで、誰でも免許なしに利用できるBLEを利用して手軽に遊べる無線方向探索の遊びを実現します。

## 運用について
基本遊びだが発展としてARDF競技があるという位置付けを想定し、パークARDFを参考にルールを緩くする方向で運用資料(草案)を作成しました。
[B-Fox 運用・ルール案](./operation/OPERATION.md)

## 送信機・受信機について
[送受信機デバイスドキュメント](./docs/README.md) を参考にしてください。
このプロジェクトには、プログラム一式と、PCB・3Dプリンタで出力できるデータが含まれています。

プロトコルにiBeacon (BLE)を利用しているため、LightBlue (https://punchthrough.com/lightblue/) などをインストールすれば遊ぶことができます。

また、iOS向けに専用受信アプリを用意しています。
![B-Fox Receiver for iOS](./docs/ios_app.png)

### M5Stack StopWatch版 受信機
市販の [M5Stack StopWatch](https://docs.m5stack.com/en/core/StopWatch) にプログラムを書き込むだけで、受信機として使えます。基板やケースの製作は不要です。

![B-Fox Receiver for M5Stack StopWatch](./docs/stopwatch_app.png)

- **レーダー**: 最も強いビーコンを中央に表示し、円の大きさと外周のゲージで電波強度を示します
- **リスト**: 検出中のビーコンを強い順に表示します
- **設定**: MajorID（0〜9）や表示、案内の設定を本体だけで変更できます
- **音声・振動による案内**: ビーコンの番号と電波強度を、読み上げと振動で定期的に知らせます（日本語 / 英語）

操作方法や書き込み手順は [M5Stack StopWatch版のドキュメント](./BFoxM5StackStopwatch/README.md) を参考にしてください。

※ カメラがないため、次のQRコードによる設定には対応していません。UUIDはB-Foxの標準値に固定です。

### QRコードによるビーコン設定
iOS受信アプリでは、QRコードを読み取ってビーコンターゲット（UUID + MajorID）を設定できます。

**QRコードフォーマット:**
```
BFOX:<UUID>:<MajorID>
```

| 要素 | 説明 | 制約 |
|------|------|------|
| `BFOX` | 固定プレフィックス（大文字小文字不問） | 必須 |
| `UUID` | iBeaconのUUID | 標準的なUUID形式 |
| `MajorID` | iBeaconのMajor ID | 整数 0〜65535 |

**例:**
```
BFOX:C65B2C5D-9E53-46EC-8B8E-54D9E2F21188:100
```

### 比較
 
|                    | ARDF                                          | B-Fox                |
| ------------------ | --------------------------------------------- | -------------------- |
| 受信機             | 専用もしくはAM受信機が必要                    | スマートフォンでも可 |
| 資格               | 受信機設置に第3級アマチュア無線技士以上が必要 | 不要                 |
| 無線局免許         | 必要                                          | 不要                 |
| 探知方法           | 音・Sメーター                                 | dBm値                |
| 競技性             | 競技として確立し世界大会がある                | 遊び                 |
| 受信アンテナの自作 | 可能                                          | 基本的に不可         |
| 利用する周波数     | 3.5MHz / 144MHz                               | 2.4GHz               |
| 空中線出力         | 3.5MHz(3-5W) / 144MHz(0.25-1.5W)程度          | 0.06-8mW             |
| 活動範囲           | 数キロメートル                                | 数百メートル         |

## リポジトリ内容説明
送信機・受信機のプログラムと機械設計・運用方法が含まれています。

- bfox_receiver
  - 受信機プログラム一式
- bfox_beacon
  - 送信機プログラム一式
- BFoxReceiverForIOS
  - iOS向け受信用アプリ
- BFoxM5StackStopwatch
  - M5Stack StopWatch向け受信機プログラム
- docs
  - 技術資料・PCB・ケース(3Dプリンタ用)
- operation
  - 運用キット

## ライセンス

このプロジェクトは **CERN-OHL-P v2** (CERN Open Hardware Licence Version 2 - Permissive) の下で公開されています。詳細については、[LICENSE](./LICENSE) ファイルを参照してください。

Copyright (c) 2025 Ayumu Bekki

