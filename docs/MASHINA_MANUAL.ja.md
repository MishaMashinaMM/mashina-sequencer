# MASHINA DRUMS — ユーザーマニュアル

M-VAVE FM1 をフィンガードラムとライブ打楽器演奏に特化させるファームウェア。4 MIDI トラック、各16パッド、各パッドに独立した2レイヤー。ソングシーケンサーやメロディーシンセはありません。

## 1. 接続と操作

TRS MIDI またはホスト経由の USB MIDI でコントローラーを接続します。パッドは指定ノートで鳴り、オクターブごとには繰り返しません。起動時は GLO → MIXER。ALGORITHM でトラック、K1 RX でチャンネル1–16または ANY、K2 音量、K3 パン。同じチャンネルのトラックは同時に鳴ります。丸印は MIDI 受信表示です。

パッド画面では PRESET がパッド1–16、ALGORITHM がレイヤー A/B、SELECT がページ、K1–K4 が表示項目です。OFF のレイヤーも編集できます。HOME 短押しでシステムメニュー開閉。GLO + OCT− はパニック停止。

| ボタン | 機能 |
| --- | --- |
| SEL | ノート、パッド、エンジン、音色 |
| EDIT | エンジン別パラメーター |
| ENV | ミックス、ベロシティ、演奏設定 |
| FX | レイヤー送信量と共通エフェクト |
| LFO | レイヤー変調 |
| ARP | HUMANIZE と ALTERNATE |
| SEQ | バンク所属設定 |
| PLAY | ライブバンク切替 |
| REC | CC マクロとセクション呼出 |
| GLO | ミキサー・全体設定 |
| SAVE | キット・プロジェクト・現在状態 |
| HOME | システムメニュー |

## 2. キット作成

SEL → PAD MAP：K1 MIDI NOTE 0–127、K2 PAD ON（両レイヤー）、K3 ENGINE、K4 SOUND（選択レイヤー）。複数パッドに同一ノートを割り当てられます。ENV → MIX：K1 LAYER ON、K2 LEVEL 0–127、K3 PAN −64～+64、K4 PITCH ±24半音。バンク切替で OFF のパッドやレイヤーが有効になることはありません。

各レイヤーに7種類のエンジンを独立して選択できます。EDIT で合成パラメーター、SELECT でページを選びます。

| エンジン | 音色 |
| --- | --- |
| DRUM-X | 電子的な8音、モーフ、チューン、トーン、ディケイ、ノイズ、FM、フィルター |
| DRUM-LAB | 合成打楽器12音、pitch、sweep、body、snap、noise、tone、drive、wires、weight、metal |
| DRUM-AC | アコースティック風12音、tune、damp、body、hit、wires、bright、metal、ring |
| DRUM-IND | インダストリアル12音、grain、decay、weight、strike、motion、air、crunch、tail |
| DRUM-808 | クラシック電子打楽器16音 |
| DRUM-909 | シンバルなどを含むクラシック16音 |
| DRUM-SMP | 全トラック共通の交換可能なユーザーサンプル16スロット |

両クラシックエンジンは TUNE、DECAY、ATTACK、TONE、BODY、SNAP、DRIVE、GRAIN を備えます。ユーザーサンプルの読み込み機能ではありません。

SEL の K3 で DRUM-SMP、K4 でサンプルスロットを選びます。サンプルと合成音、または別のサンプルを重ねられます。ENV、FX、ベロシティ範囲、チョーク、リトリガー、タイミング、BANK MODE、HUMANIZE（TONE を除く）、ALTERNATE は通常どおり使用できます。DRUM-SMP では EDIT、LFO、V>S は使用できません。空のスロットは無音です。

## 3. ベロシティ・タイミング・奏法

ENV → VELOCITY：K1 VEL MIN、K2 VEL MAX（1–127、両端を含む）、K3 CURVE（LINEAR、SOFT、HARD、FIXED）、K4 OFFSET（レイヤーごと0–100 ms）。範囲を分けると強弱で切替、重ねると同時発音。トラック遅延0–50 ms が加算されます。

ENV → PERFORMANCE：K1 CHOKE（パッド・トラックごと OFF または1–7）、K2 RETRIGGER（パッドごと OVERLAP/RESTART）、K3 V>S（レイヤーごと0–127、強弱による音色変化）、K4 CHANNEL（トラック RX に加えてパッドごと ANY または1–16）。CHOKE は同グループの先行音を停止、RESTART は同パッドの先行音を停止します。

## 4. 変調とライブバリエーション

LFO → MODULATION：K1 DESTINATION（LEVEL、PAN、PITCH、TONE、DIST、CHORUS、DELAY、REVERB）、K2 WAVE / MODE（正弦、三角、矩形、のこぎり、ランダム、FREE または TRIG）、K3 RATE 0.1–16 Hz、K4 DEPTH OFF–100%。FREE は連続、TRIG は打撃で再始動。808/909 の PITCH は発音時に適用され、他の対象は発音中に変調します。

ARP → HUMANIZE 1/2：K1 ON/OFF、K2 DEPTH 1–100%、K3 TARGET（ALL、PITCH、VELOCITY、TIMING、TONE）。保存値を変更せず各打撃をランダムに変化させます。100% で約 ±1半音、±20% ベロシティ、0–20 ms 追加遅延、±32トーン値。ゾーン判定は元のベロシティ。初期値 OFF、25%。

ARP → ALTERNATE 2/2：K1 HIT 1 A、K2 HIT 1 B、K3 HIT 2 A、K4 HIT 2 B。元のレイヤーゲインの0–100%、初期値は全て100%。100/0 と0/100 で交互、100/25 と25/100 で混合比を交互に変更。パッド単位の設定で選択レイヤーには依存しません。カウンターはパッドごと、キット/プロジェクト呼出で1打目に戻ります。0はレイヤーを発音させず、無音の打撃も進む場合があります。

SEQ → BANK MODE：K1 MODE、K2 BANK A、K3 BANK B、各レイヤー ON/OFF。MODE OFF はバンク無視、MODE ON は有効なバンクのみ発音。PLAY ON 直後は未選択、OCT− で A、OCT+ で B、選択した OCT のみ点灯。PLAY OFF で元に戻ります。4トラックを同時切替、OFF のレイヤーとゾーンは尊重。ミュートされた発音は短くフェードし、待機中の打撃は取り消します。所属はキットに保存、再起動時 PLAY OFF。SAVE、REC、ダイアログの専用操作は維持されます。

## 5. ミキサー、FX、接続

GLO は MIXER（RX、LEVEL、PAN、受信）、PAD MIXER（16音量、PRESET で4つずつ）、TUNING（±36半音、±50セント、0–50 ms）、SENDS（chorus、delay、reverb、dist）、EQ（3バンド ±15 dB、ON/OFF）、SYSTEM（負荷、CPU、発音数）、BLUETOOTH。ポリフォニーは全トラック共有で動的。音切れ時は負荷設定を下げてください。

4トラックの共有ポリフォニーは音色やエフェクトの負荷に応じて変化します。多層キットでは320 MHz、2コアを推奨します。新しい打音のために長いシンバルの余韻が打ち切られる場合があります。SYSTEM の負荷と発音数を確認し、必要に応じて LOAD を下げてください。

FX → PAD FX でレイヤー別 chorus、delay、reverb、dist 0–100%。他の FX ページは共通プロセッサー。SELECT でページ、ALGORITHM でエフェクトグループ。

GLO → BLUETOOTH：最大2コントローラー。K1 RADIO、K2 SCAN、ALGORITHM で選択、K4 右で接続、左で切断。LINKED を確認します。有線 MIDI も併用可能。エミュレーターは模擬接続です。

## 6. MIDI マクロとセクション呼出

REC 短押しで32 CC マクロを開閉。OCT+ でキャプチャ待機、コントローラーから CC を送り、対応するパラメーターへ移動してノブを回します。SELECT でマクロ選択、ALGORITHM で有効化、K1 連続/トグル、K2/K3 範囲、K4 反転。OCT− 削除要求、OCT+ 確定、OCT− 取消。プロジェクトと現在状態に保存。

REC 長押しで Live Recall。FX/SEL/ENV/LFO が選択中プロジェクトの A/B/C/D を呼び出します。再度長押しで終了。空セクションを選ぶと有効なセクションを呼ぶまで無音になる場合があります。

### ライブキット変化と MIDI チャンネル切替（CC85–90）

この6つの CC は専用コマンドとして予約され、REC マクロには割り当てられません。

| MIDI CC | コマンド | チャンネル |
| --- | --- | --- |
| CC85 | 軽いキット変化（10–30%） | CH13 → T1、CH14 → T2、CH15 → T3 |
| CC86 | 大きなキット変化（30–60%） | CH13 → T1、CH14 → T2、CH15 → T3 |
| CC87 | 元の音色に戻す | CH13 → T1、CH14 → T2、CH15 → T3 |
| CC88 | T1：127 → CH1、0 → CH2 | 任意 |
| CC89 | T2：127 → CH1、0 → CH2 | 任意 |
| CC90 | T3：127 → CH1、0 → CH2 | 任意 |

CC85–87 にはモーメンタリーボタン（押すと127、離すと0）を使います。64–127 で実行し、0–63 で次の入力を受け付けます。リリースなしの高い値の連続入力は120 ms以上の間隔で受理されます。毎回元の音色から新しい変化を作り、変化を累積させません。軽い変化は有効な合成音レイヤーごとに対象 EDIT パラメーター2個、大きな変化は最大4個を変更します。割合はパラメーターの全範囲に対する値で、有効な刻みに丸めます。チューニング、セレクター、パッド・レイヤーの有効状態、音量、パン、FX、MIDI マッピング、DRUM-SMP、その他の演奏設定は変更しません。発音中の余韻は残り、次の打音から変化します。HUMANIZE は独立して動作します。手動 EDIT は元の値にも反映されます。CC87 で元に戻り、キットやプロジェクトの呼出で変化は解除されます。RESTORE LAST、SAVE ALL、現在の演奏設定のバックアップ、プロジェクト保存には一時的な変化ではなく元の音色が使われます。変化を残したいときは USER に明示的にキットを保存してください。

CC88–90 にはトグルボタンを使います。64–127 は CH1、0–63 は CH2 を直接設定します。コマンドの送信チャンネルと演奏チャンネルは独立しています。GLO > MIXER に有効な RX が表示され、パッド個別のチャンネル制限も維持されます（ALL はトラック RX に従います）。発音中の余韻はそのままです。一時的な RX 切替はプロジェクトや演奏設定の呼出で解除され、GLO で手動設定するとそのトラックの一時設定が解除されます。6つのコマンドは T4 に影響しません。

## 7. キット、プロジェクト、Web Library

16 USER（001–016）、16 LIBRARY（017–032）、8プロジェクト各 A–D。キットには16パッド×2レイヤーの設定を保存。セクションは1〜4キットのスロットを参照し、ミキサー、FX、マクロを別途保存。共有キットの変更は参照する全セクションに反映されます。

SAVE → USER：ALGORITHM トラック、PRESET/K1 スロット、K2 LOAD、K3 ERASE、K4 SAVE、OCT+ 確定。上書き確認と命名に従い、SELECT/ALGORITHM カーソル、PRESET/K 文字、OCT+ 確定、OCT− 取消。SAVE → PRESETS で両バンク選択、K3 LOAD、OCT+。パネルからは編集済みキットを USER に保存。

プロジェクトセクションはキット参照に加え、ミキサー、グローバル EQ、FX、マクロを保存します。確定した SAVE、LOAD、ERASE は処理前に発音を停止し、参照されているキットを保護します。命名時の文字選択は空白を含めて両方向に循環します。

SAVE → PROJECTS でプロジェクト/セクション、SECTIONS で A–D。K3 LOAD、K4 SAVE、OCT+。使用するキットは先に USER に保存。未割当トラックは呼び出し時に無音となります。割当済みキットの変更はセクション保存前に保存してください。TOOLS は現在状態の保存/復元。

HOME → CONTROLS → RESTORE LAST（初期値 ON）は変更も発音もない状態が10秒以上続くと現在の演奏設定を自動保存します。成功した保存後の自動書込みは1分に1回までです。起動時は未保存のキット変更も復元します。電源を切る前に自動保存を待つか SAVE ALL を使用してください。OFF は自動保存・復元を無効にし、LOAD ALL は利用できます。SAVE ALL と自動保存は同じスナップショットを共有します。画面はスリープしません。 自動保存を待つ間は HOME を閉じてください。

HOME → CONTROLS → AUDIO OUT（K2）で STEREO（初期値）または MONO を選択します。MONO は左右の信号をそれぞれ半分のゲインで合成し、両方のアナログ出力に同じ信号を送ります。USB オーディオはステレオのままです。設定はキットやプロジェクトとは独立して保存されます。LED の明るさは HIGH 固定です。

HOME → CONTROLS → KNOB SPEEDUP（K4、初期値 ON）は広い数値範囲で速く回すと変化量を増やします。GLO のミキサー、チューニング、センド、EQ、SEL、ENV、EDIT、FX、LFO、ARP、REC の範囲設定、SAVE の長いリストに対応。ゆっくり回すと細かく調整でき、OFF は1クリック1ステップです。スイッチや短い選択リストは精密なままです。

MONO でミキサーの1入力を使用する場合はステレオ TRS から2本の TS に分岐するケーブルの片側を接続します。モノプラグで他方の出力を短絡しないでください。

[DRUMS Web Library](https://mishamashinamm.github.io/mashina-drums-fw/web-library/). CONNECT FM1 は USB MIDI でデータを検証します。USER/LIBRARY は JSON コレクション、名前編集、複数選択、ドラッグによる任意スロットへの割当、ファクトリー復元、書込みキューの確定に対応。PROJECTS は依存キット付きセクションのコレクションを保存し、書込み前に参照先を割り当てます。BACKUP は完全バックアップ、オフライン編集、復元、USER 001–016 のエクスポートに対応。確定するまで書き込まず、各書込みを検証します。Bluetooth ペアリングや全システム設定は含まれません。旧 MASHINA の96スロット管理ツールと Web Editor は使用しないでください。

**SAMPLES:** 共通16スロット、228,864 バイト（223.5 KiB）の8ビットモノラル音声。読み込み時に 8、11.025、16、22.05、32 kHz を選択できます。低いレートほど長い音声を保存できます（8 kHz で合計28.61秒、11.025 kHz で20.76秒）。Add audio files で追加し、個別に交換、試聴、名前変更、削除ができます。スロット番号は全キット共通です。Open collection と Save collection で JSON コレクションを開く・保存することができます。Read FM1 で本体のサンプルを取得します。Write to FM1 の前に外部シーケンサーや演奏を停止してください。FM1 は PANIC MODE に入り、ノートを無視し、書き込み・検証後に再起動せず即時に使用できます。中断するとコレクションが消える場合があるため、新旧両方を保存してください。BACKUP にサンプルは含まれません。更新前に旧 Web Library で別途保存し、必要に応じて再読み込みしてください。旧32+32バックアップはコレクションとして読み込み、旧2バンク版のサンプルは更新前に書き出してください。

## 8. エミュレーターとインストール

ブラウザーで[エミュレーター](https://mishamashinamm.github.io/mashina-drums-fw/emu/)を開き、Switch on の後、MIDI テストまたはコントローラーで演奏します。版変更前にデータを書き出してください。

Chrome または Edge で[ウェブインストーラー](https://mishamashinamm.github.io/mashina-drums-fw/webapp/installer/)を使用します。旧ファームウェアのツールでキット、プロジェクト、サンプルを保存してください。USB 接続は FM1 1台のみ。インストール中は切断・電源オフしないでください。非互換データは消去されます。DRUMS と MASHINA のバックアップは分けてください。

## 9. クレジット

MASHINA DRUMS：Misha Mashina。JIANT（Juan Ignacio Antonucci / Juan Jiant）、Felucca（Hügelton Instruments）がベース。クラシックエンジンは Charles Vestal の X0X、Bluetooth MIDI は Melodee / Optimist に基づきます。GPL-3.0-only、元のライセンスと著作権表示を保持。

**CPU クロック:** 新規インストールの初期値は 320 MHz です。360 MHz は一部の FM1 で、特に 2 コアと Bluetooth の併用時に不安定になる場合があります。クラッシュする場合は 320 MHz または 1 コアを使用してください。保存済み設定は維持され、クロックの変更は電源の入れ直し後に反映されます。1 コアへの自動復帰は維持されます。
