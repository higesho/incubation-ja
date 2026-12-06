# インキュベーション 日本語化MOD

GOG.com 版「Battle Isle Incubation」を日本語で遊べるようにする、非公式のファンメイドMODです。
本編「Incubation: Time Is Running Out」と追加作戦「The Wilderness Missions」の両方に対応しています。
開発元・販売元とは関係ありません。

- サイト（紹介・入れ方）: https://higesho.github.io/incubation-ja/
- ダウンロード: [リリース](https://github.com/higesho/incubation-ja/releases/latest) の `Incubation_JP.zip`
- 日本語化プロジェクトの一覧: https://higesho.github.io/ja/

## 入れ方

1. `Incubation_JP.zip` の中の `DPLAYX.dll` を、ゲームのフォルダ（`Incubation.exe` があるフォルダ）に置きます。
2. いつもどおり GOG Galaxy やショートカットから起動します。本編・追加作戦のどちらでも日本語になります。

最初に起動したとき、日本語の文章を `%LOCALAPPDATA%\IncubationJP` に用意します。ゲームのファイルは書き換えません。

外すときは、ゲームのフォルダの `DPLAYX.dll` を消せば英語版に戻ります（`%LOCALAPPDATA%\IncubationJP` も消してかまいません）。

ゲームが起動の途中で止まるときは、zip の「起動しないとき」フォルダの `audio.dll` と `sound.dll` に差し替えてください（元のファイルは控えておいてください）。

配布物には原作のプログラムやデータは入っていません。

## ご意見・誤訳の報告

誤訳や不自然な訳に気づいたら、Issues で教えてください。

## クレジット・権利

- 日本語の表示には、ゲームに入っている漢字の字体を使っています。
- ゲームの画像・文章の権利は原作の権利者にあります。
- `src/` の自作のプログラムは MIT ライセンスです（[LICENSE](LICENSE)）。
