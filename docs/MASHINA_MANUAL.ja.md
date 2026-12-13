# MASHINA SEQUENCER — ユーザーマニュアル

M-VAVE FM1用のサンプルベースのドラムマシン／MIDIシーケンサーです。1トラック、2レイヤーの16パッド、共用サンプルスロット16個、USERキット8個を備えます。v1.0のガイドです。MIDIタイミングや周辺機器との互換性は環境によって異なります。

## 1. はじめに

**ファームウェアをインストールするたびに、サンプル、パターン、ソング、LIVEの割り当て、シーケンサーのグローバル設定が消去されます。** 更新前にWeb Library > BACKUP > Read and save complete backupで保存し、インストール後に復元します。ユーザーサンプルは書き換え時に保持されません。シーケンスのバックアップに未対応の旧版ではテストデータと対応するバックアップツールを使用してください。

USER 01 STARTER KITを読み込みます。SEQでALGORITHMを回してパッド1、SELECTでステップ1を選び、K1をOFFからONにします。ステップ5、9、13や別のパッドにも入力します。PLAYで再生／停止、再生中の長押しで先頭から再生します。SAVEで名前入力：SELECTで位置、K1で文字、OCT+で確定、OCT−で取消。GLO + OCT−はパニック停止です。構造の変更や保存は停止中に行います。

## 2. サンプルとキット

ENV：SELECTで4ページ、PRESETでパッド1–16、ALGORITHMでレイヤーA/Bを選択。PAD MAP：MIDI NOTE、PAD ON、SAMPLE。MIX：LAYER ON、LEVEL、PAN、PITCH。VELOCITY：ベロシティ範囲、カーブ、時間オフセット。PERFORMANCE：リトリガーとチョーク。キットが音色とMIDIノートを決め、パターンはパッド番号だけを使うため、別のキットでも再生できます。FXとARPはエフェクト、ヒューマナイズ、交互発音、レイヤーバンク用です。

GLO MIXER：MIDI RX（ANYまたはCH1–16）、LEVEL、PAN、DJ FILTER。GLO BLUETOOTHでは対応するコントローラーを2台まで接続できます。キットの保存／読込はENVからSAVEを押し、USERでPRESET/K1によりスロットを選び、K4（SAVE）またはK2（LOAD）を回してOCT+で確定します。K3はERASEです。キットを移す際はサンプルのスロット番号を合わせてください。

## 3. パターン、録音、検索

SEQ：PRESETでパターン、ALGORITHMでパッド、SELECTでステップ。K1はOFF、ON（velocity 100）、1–127。K2はステップの±50%の時間ずれ、K3は±24半音、K4はBOTH/A/B。EDIT 1/2のK1で長さ1–32。短くしても後半のヒットは消去されず、非表示になります。K2 DUPLICATE、K3 CLEAR、K4 DELETEは回して選択しOCT+で確定。SAVEで保存します。

REC短押しで録音待機ON/OFF。長押しでクオンタイズ、INPUTまたは固定velocity 1–127、OVERDUB/REPLACE、レイヤーを設定。ループ中に演奏します。REPLACEは新規録音開始時に確認のうえ既存ヒットを消去します。

EDIT 2/2（SELECT）は保存済みパターンを8個ずつ2列に表示します。ALGORITHM：ID（番号順）、A–Z（全件アルファベット順）、A…Z、0–9、#。空の文字グループはスキップします。PRESETで1件、K1で±16件、K2で先頭／末尾、K3でALLまたは長さ1–32、K4でALLまたは使用パッドの種類数0–16。C / 16 / 2はCで始まり16ステップ、使用パッドがちょうど2種類のパターンです。長さ外のヒットは数えません。PLAYで試聴、OCT+で選択してSEQに戻り、OCT−で削除確認（OCT+確定、OCT−取消）。ソングやLIVEが参照しているパターンは削除できません。

## 4. ソング

LFO、SELECTでページ、PRESETでソングを選択。変更を保存してから切り替えます。

| ページ | K1 / K2 / K3 / K4 |
| --- | --- |
| ARRANGE 1/4 | パターン / 繰り返し / BPM（DEF） / 行移動 |
| SETTINGS 2/4 | BPM / USER KIT / ソング繰り返し（LOOP） / 音量 |
| TOOLS 3/4 | 複製 / アレンジ消去 / ソング削除 / — |
| PERFORMANCE 4/4 | 移調 / カウントイン回数 / カウントインパターン / ランダム |

ALGORITHMで行を選び、OCT+で現在のSEQパターンを挿入、OCT−で確認後に行削除。保存済みUSERキットを指定し、パターンを先に保存します。PLAYで再生、シアン色の行が実際の再生位置を示します。外部クロックはソングや各行のBPMに優先します。

## 5. LIVE PERFORMANCE

SEL：SELECTでPATTERNS/SETTINGS/MIDI MAP、PRESETでバンク01–16、ALGORITHMで16キーから選択。PATTERNSのK1で保存済みパターンを割り当て、K2で移動、OCT−で解除。MIDI MAPのK1でチャンネル、K2でノート（初期値CH16、36–51）。SETTINGSのBPM、LEVEL、DJ FILTER、TRANSPOSEは全バンク共通。停止中にSAVEでバンクと共通設定を保存します。割り当て変更後は保存してからバンクを切り替えます。

SEL長押しでLIVE待機。白鍵または割り当てたMIDIノートで再生／予約します。現在のパターンの終端で切り替わります。PRESETでバンクを変えても再生中・予約済みパターンは変わりません。SELで終端停止（クロック待機中・一時停止中は即時停止）。LIVEでまだパターンを選んでいない場合、外部STARTだけでは選択されません。キーまたはノートが必要です。

## 6. MIDIクロック同期とMIDI OUT

クロックはリズムを合わせ、トランスポートはStart/Stop/Continueを制御し、ノートは外部楽器を鳴らします。それぞれ独立した機能です。GLOのSELECTをCC MACROSの先、9/11まで回します。停止中に設定します。

| ノブ | SYNC 9/11 |
| --- | --- |
| K1 CLOCK IN | INT、USB、TRS、BT1、BT2：内蔵クロックまたは外部ソース1つ |
| K2 CLOCK OUT | OFF/USB：INT時に4分音符あたり24パルスを停止中も送信。外部クロック時は無効 |
| K3 TRANSPORT RX | OFF/ON：選択したソースからStart/Stop/Continueを受信 |
| K4 TRANSPORT TX | OFF/ON：INT時にUSBでStart/Stop送信。PLAY長押しで新しいStart |

外部クロックがローカルBPMすべてに優先します。ローカルPLAYや最初のLIVE起動は次のステップ境界（6パルス）を待ちます。RX ON時、STARTで開始／再開始、STOPで一時停止、CONTINUEで再開。ローカルPLAYで停止できます。ソングを最初のパルスから同期させるには、LFOで選んでPLAYで準備してからマスターを開始します。未準備の場合、キット／パターン読込のため次のステップ境界まで遅れることがあります。約0.5秒クロックが途絶える、または選択したBT接続が切れると停止します。

| ノブ | MIDI OUT 10/11 |
| --- | --- |
| K1 OUTPUT | OFF/USB：シーケンスのMIDIノート送信 |
| K2 CHANNEL | 1–16：共通の送信チャンネル |
| K3 LOCAL AUDIO | OFF/ON：シーケンスの内蔵サンプル発音。手動演奏とは別 |
| K4 NOTE GATE | 5–200 ms：ノートの長さ |

アクティブキットのMIDI NOTE、ヒットのvelocity（ON=100）とタイミングを使用。2レイヤーでも1ヒットは1ノート。内部ピッチ、レイヤー、エフェクトは個別送信されません。自動note-offと同音再発音前のnote-off、停止／パニック時の解放があります。受信ノートのエコーはしません。どちらかのMIDIページでSAVEすると両ページの設定を共通設定として保存します。初期値：INT、CLOCK OUT OFF、RX ON、TX OFF、OUTPUT OFF、CH10、LOCAL AUDIO ON、GATE 20 ms。

### 例 A — PC / DAWと同期

USBでFM1をPCに接続。DAWでFM1ポートへのクロック／トランスポート送信を有効にします。FM1はCLOCK IN USB、CLOCK OUT OFF、RX ON、TX OFF。パターンを選ぶかソングを準備。DAWのStartで同じテンポで開始、Stopで一時停止。RX OFFならDAWのクロックを受けながら独立してLIVE起動できます。音声ルーティングは別途行います。

### 例 B — FM1を2台同期

2台をPCまたは対応USB MIDIホスト／ルーターに接続します。USBケーブルで直接つなぐだけでは動作しません。Aの出力をBの入力に一方向でルーティング。A：INT、CLOCK OUT USB、TX ON。B：USB、RX ON、CLOCK OUT OFF、TX OFF。パターンを準備しAのPLAYで両方を開始。独立起動ならAのTX OFF、BのRX OFF。キットとパターン長は別々で構いません。

### 例 C — 外部ハードウェアシーケンサー／ドラムマシン

適切なケーブル／アダプターでマスターのMIDI OUTをFM1のTRS MIDI INにつなぎ、マスターのクロック出力を有効にします。CLOCK IN TRS、RX ON/OFFは用途に応じて設定。USBホスト経由も可能。FM1のTRSは入力専用です。

### 例 D — 外部シンセ／キーボードを演奏

PCまたはUSB MIDIホスト経由でFM1のUSB MIDIを楽器へルーティング。OUTPUT USB、CHANNELは受信楽器と同じにし、LOCAL AUDIO OFFで外部音のみ、ONで内蔵音と重ねます。ENV PAD MAPでMIDI NOTEを指定（キック36、スネア38、シンセなら60/64/67など）。打楽器はGATE 20 ms、長めの音なら100 ms。PLAYで再生。外部クロックに同期しながらノート送信も可能です。FM1へのMIDIエコーは無効にします。

### 例 E — キーボード、JP-1 / SMC-PAD

キーボードのMIDI OUT → TRS IN、またはGLO BLUETOOTHでペアリング。USBコントローラーにはホストが必要。MIDI RXとPAD MAPを合わせます。RECで打音を録音、CH16の36–51（または独自のSEL MIDI MAP）でLIVEパターンを起動。DAWからUSBクロックを受けながらBT/TRSで演奏できます。コントローラーをマスターにするには継続してF8を送信できる必要があります。Note Repeat/tap tempoだけでは不十分。対応していれば接続先をCLOCK INに設定します。2台同期には同じクロックを両方に送れる必要があり、純正JP-1/SMC-PADでは未確認です。この版はFM1同士の直接Bluetooth接続やBluetooth MIDI/クロック出力に非対応です。

WAITING CLOCKの場合はソース、BTスロット、ケーブル、ルーティングを確認。手動演奏はINT。テンポが同じで開始位置が違う場合は共通STARTを使い、ソングを準備します。クロックマスターの重複とMIDIループを避けてください。実機のタイミングは今後のテストが必要です。

## 7. 保存、Web Library、インストール

SEQ/EDIT 1/2またはLFOでSAVE、名前を入力しOCT+。SELやMIDIページではバンク／グローバル設定を保存します。参照するパターンを先に保存してください。保存確認は再インストールではなく電源再投入で行います。

対応するテストインストーラー内のWeb Library、または個別のsequencer-starter-web-libraryを使用します。展開してローカルサーバーを起動し、Chrome/EdgeでFM1を1台USB接続します。

### 完全バックアップ

再生と外部MIDIソースを停止し、LIVEを終了。編集したパターン、ソング、LIVEバンクとグローバルLIVE/SYNC/MIDI OUT設定を保存します。BACKUP → **Read and save complete backup**で読み込み・検証し、JSONをPCに保存します。8 USERスロット、現在のperformance（ミキサー、FX、パッド、CCマクロ）、サンプル、保存済みパターン、ソング、LIVEバンク、共通設定を含みます。BTペアリングと機器固有のシステム設定は含みません。インストール後に接続し、Open complete backupでファイルを選び、概要を確認してWrite complete backupを確定します。含まれないオブジェクト・サンプルは削除され、IDを保持し、現在のperformanceを保存します。DJ FILTERが異なる場合、保存済みLIVE設定が優先されます。検証終了後に電源を入れ直してください。全体の復元は一括の原子的処理ではなく、中断で一部だけ復元されたりサンプルが失われたりします。JSONを保持し、再試行前に機器を読み込んでください。

### 個別コレクション

USERは8キット。SAMPLES → Read FM1 → Save collectionでサンプルを別保存。Add audio files、8/11.025/16/22.05/32 kHzを選択、メモリーとスロットを確認してWrite to FM1。Open collectionでJSONを開きます。モノラル。キットとサンプルのスロット番号を合わせてください。

SEQUENCES → Read FM1で保存済みデータを読み込み、名前/ID検索、Pattern、Song、LIVE、Settingsで絞り込み。名前を直接編集し、複数選択・準備中リストから削除できます。Save selected + dependenciesはソング/LIVEに必要なパターンも保存。Save collectionは全件を保存。Open collectionは準備リストを置換、Merge collectionは他IDを保持し一致IDの置換を確認します。同じIDのパターン置換は参照先すべてに影響します。ソング/LIVEには対応するキットとサンプルも復元します。Read FM1で現状を読み込み、Write sequence collectionで確認・書込み、含まれないオブジェクトは削除。Discard changesは最後の読込状態に戻します。参照は保護され、不完全なソングは公開されません。容量不足になる場合があります。BACKUP下部はキット/performanceのみ。復元したperformanceを永続化するにはFM1でSAVE ALLを使用します。

**毎回のインストールでサンプルとシーケンスが消去されます。** 更新前に完全バックアップを保存します。旧MASHINA/DRUMSは非互換。テストインストーラーを展開しpy -m http.server 8000、Chrome/Edgeでhttp://localhost:8000を開きREAD-ME-FIRST.txtを読みます。対応FM1を1台のみ接続し復旧用ファームウェアを用意。書込みを中断しないでください。実機でのバックアップ検証は今後必要です。

### Android

公開HTTPS Web LibraryをChromeで開きます（アプリ内ブラウザーではなくChrome本体）。USBデータ/OTGケーブルでFM1を接続（必要なら給電ハブ）、MIDI/SysExを許可しConnect FM1。SAMPLES → Read FM1、サンプルレートを選び、対象スロットのReplaceからFilesの音声を選択、コレクション保存後Write to FM1。JSONは通常Downloadsに保存されます。USERはチェックボックス、Rename、書込先/キューで操作でき、ドラッグ不要です。転送中はChromeを表示し画面をオンにしてください。可能な場合wake lockを要求します。書込中にアプリ切替・USB切断しないでください。Bluetooth転送非対応。LANのHTTPではなくHTTPSを使用。実機AndroidでのUSB/SysExは未検証です。

### USBサンプルバンク — GLO USB STORAGE (11/11)

Web Library > SAMPLES で16スロットを準備し、**Export USB sample bank** を選択します。FAT32 USBメモリのルートに `MASHINA-SEQUENCER` フォルダを作り、.SMPファイルをコピーします。808.SMP、INDUSTRIAL.SMPなど自由に命名できます。表示用に23文字以内の異なる名前を推奨します。番号付きフォルダは不要です。

外部給電対応のUSB-C OTGアダプターを接続します。LIVE PERFORMANCEを終了し、GLO > USB STORAGE (11/11)でOCT+、PRESETで選択、OCT+で読み込みます。OCT−で閲覧を中止できます。再生は停止し、音は消えます。**空きスロットを含む全16スロットを追加確認なしで置き換えます。** キット、パターン、ソング、LIVE割り当ては保持されます。パッドはファイル名ではなくスロットを参照し、空きスロットは無音です。書き込み中はUSBを外したりキーを押し続けたりしないでください。消去後に失敗するとバンクが空になることがあります。元の.SMPを保管してください。

検証後は再起動せずGLOに戻ります。USBメモリを接続したまま繰り返せます。実機ではサイズに応じて約5〜8秒でした。BT/TRS MIDI入力は一時的に無視され、完了後に利用できます。外部Startが必要な場合があり、自動再生再開はしません。ホストモード中はUSB MIDI/audioとWeb Libraryを利用できません。USB STORAGEでOCT−、アダプターを外し、再度OCT−でデバイスモードに戻ります。起動時OCT+のローダーも同じフォルダを使います。FAT32、512バイトセクター、直接接続のUSBマスストレージ対応。exFAT、GPT、任意のハブは非対応です。

## 8. クレジット

MASHINA DRUMS、Jiant、Feluccaをベースにしています。ライセンスと原著作権表示はリポジトリを参照してください。
