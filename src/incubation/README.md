# インキュベーション 日本語化 ソース

GOG 版 Battle Isle Incubation 用の `DPLAYX.dll`（ゲームのフォルダに置くと、文章を日本語にする）と、いまの Windows で起動できるようにする `audio.dll` / `sound.dll` / `Launcher.exe`、訳から配布用のデータを作る道具です。

- `dll/` … DPLAYX.dll の本体。本物の DirectPlay へはすべて素通しし、ゲームを日本語モードに切り替えて、文書ファイルを開く呼び出しを訳のフォルダへ振り替えます。`tools/build.py` で作った `dll/pack.bin`（訳の文書ファイルの束）を資源として埋め込み、`build.bat`（Visual Studio の x86 の cl）で組み立てます。`build.bat test` は試験用の仕組み（`INCJP_TEST`）を入れた版を作ります（配布しません）
- `audio/` … audio.dll / sound.dll の代わり。CD 音楽の命令（MCI の cdaudio）をまねて、ゲームのフォルダの `music\*.ogg` を libvorbisfile-3.dll で鳴らします。ほかの winmm の関数は system の winmm.dll へ素通しします。あわせて、起動の引数 `-addon` / `-base` で本編・追加作戦をメモリ上で切り替え、256 色の画面に要る互換モード（DWM8And16BitMitigation）が無ければ付けて起動し直します
- `launcher/` … GOG の Launcher.exe の代わり。Incubation.exe のファイルを書き換えず、`-addon` か `-base` を付けて起動します
- `tools/textlib.py` … ゲームの文書ファイル（.lcl / .txt）の読み書きと、訳す文の切り出し
- `tools/dump.py` … 英文を抜き出す
- `tools/batch.py` … 英文を組に分け、訳を検査してまとめる（記号・文字コード・長さ）
- `tools/build.py` … 訳から日本語の文書ファイル（Shift-JIS）と `dll/pack.bin` を作る
- `tools/make_dist.py` … 配布用の zip を作る
- `tools/win.py` … 試験版の DLL を入れたゲームを動かして撮影・操作する

必要なもの: Python 3（Pillow）、Visual Studio。
ゲーム本体（GOG 版）と訳のファイルは各自で用意してください。
