# ファイル操作用 Shell Extension

[![Open in GitHub Codespaces](https://github.com/codespaces/badge.svg)](https://codespaces.new/echoview2/EchoviewShellEx)

## 開発のきっかけ

20年ほど前, 1990年代とある製品のために, 「エクスプローラーからファイルを選んで暗号化する」機能を実装することになりました。
その時にシェルエクステンションという機能を使ってインプリメントしました。この機能を使えば日頃面倒だと思っているファイルに関する操作が楽になるのでは? と思いシェルエクステンションを作ったのがきっかけです。

## シェルエクステンションとは?

エクスプローラを拡張するCOMです。.NETの機能が使えないので昔ながらの C++ で [標準ライブラリ(STL)](https://learn.microsoft.com/ja-jp/cpp/standard-library/cpp-standard-library-reference?view=msvc-170)を使って実装しています。

### 実装イメージ

OLEの作法に従って, DLLを使いシェルエクステンションのインターフェスを実装します。 ずいぶんと昔のことなので詳細は忘れてしまいました。__

![シェルエクステンション](./images/shell-extension.drawio.png)


## 開発の歴史

* 1990年代 : ファイルパス取得(GpShx)シェルエクステンションの初期バージョン作成
* 2000年代 
  * ファイル名変更(UpdateShx)シェルエクステンションの初期バージョン作成
  * 32bit -> 64bitへ変更
  * コンパイラのバージョンアップ変更(メモリオーバーランし易い関数の廃止)
  * [Shell API対応](https://learn.microsoft.com/ja-jp/windows/win32/shell/shell-entry)
* 2010年代
  * 日付付きファイル/フォルダ作成(DffShx)エクステンションの作成
* 2020年代
  * DLL登録用のインターフェイスの実装
  * Visual Studio を使用したインストーラの作成

当時を振り返ると...
* UNICODEベースのライブラリを作るのは稀だったり
* コンパイラを買うためにお金を出したり
* シェルエクステンションに関する情報入手に苦労したり(今も変わっていない?)
* ...

1990年代に作成したDLLがそれほど大きな変更をしなくても動くあたりが, 良くも悪くもマイクロソフトのI/Fだなーと思います。

> [!NOTE]
> 上記の年代は記憶を頼りに適当に書いているので現実と異なる可能性があります。

## シェルエクステンションの紹介

### GpShx(ファイル名取得エクステンション)

ファイル名をドキュメントやビルドのスクリプトに転機するのが煩わしくて仕方ありません。そこで, ファイル名を選択してパスを取得するエクステンションを作成しました。

![ファイル名を取得する](./images/GpShx.png)

* `MS-DOS style` = パスセパレータにバックスラッシュを使用したパスが取得できます。
* `UNIX style` = パスセパレータにスラッシュを使用したパスが取得できます。Javaのプロパティファイルにパスを指定するときに使うと良いかも(バックスラッシュをクォートしたり, 置き換えるのが面倒)。
* `as URL` = ファイルパスを URLで取得したいときに使用します。漢字は UTF-8 + Base64 エンコードします(最近は使ったことありません)。
* `File name only` = ファイルの名前だけを取得します。ファイル名の一覧が欲しい時などパスが不要なときによく使います(パス名削除するの面倒ですから)。

#### MS-DOS Style
```
C:\Users\nacsx\source\repos\GpShx
C:\Users\nacsx\source\repos\DffShx
C:\Users\nacsx\source\repos\EchoviewShellEx
```

#### UNIX style
```
C:/Users/nacsx/source/repos/GpShx
C:/Users/nacsx/source/repos/DffShx
C:/Users/nacsx/source/repos/EchoviewShellEx
```

### as URL
```
file:///D:/OneDrive/%E6%B7%BB%E4%BB%98%E3%83%95%E3%82%A1%E3%82%A4%E3%83%AB
file:///D:/OneDrive/%E3%83%87%E3%82%B9%E3%82%AF%E3%83%88%E3%83%83%E3%83%97
file:///D:/OneDrive/%E6%A5%BD%E8%AD%9C
```
### File name only
```
aosagi-small.jpg
aogera.jpg
aoji.jpg
aoji2.jpg
aoji3.JPG
aoji3-small.jpg
aosagi.jpg
```

> [!NOTE]
> いつの頃からエクスプローラでもShiftキーを押しながら右クリックを押すと「Copy as path」というメニューが表示されるようになりました。
> でも, ""(ダブルクォートがつくのはちょっと面倒だなと思います。


### DffShx(日付付きファイル/フォルダ作成シェルエクステンション)

ファイル/フォルダを作るとき, 日付を付けたいことがあります。でも今日が何月の何日だったか思い出すのは大変面倒です。なので, 日付付きのフォルダ/ファイルを作るエクステンションを作りました。

![日付付きファイル/フォルダ作成](./images/DffShx.png)

* `Folder(prefix)` = フォルダを作成します。日付が先頭に付与されます(例: 2024-03-20-New Folder)。 
* `Folder(postfix)` = フォルダを作成します。日付が末尾に付与されます(例: New Folder-2024-03-20)。
* `Folder` = 日付のフォルダを作成します。(例: 2024-03-20)
* `Microsoft Word Document` : ファイル名に日付を付与してファイルを作成します。設定(レジストリ)に拡張子を指定しておくと, その拡張子分だけメニューに追加されます。アイコンやファイル名の情報はレジストリから取得するようにインプリメントしています(多分)
* 以下略

日付のフォーマットはレジストリに %Y-%m-%d とか %Y%m%d とかを指定して生成するようにしています。
ファイル/フォルダは作成後に選択状態(F2キーを押したように)になってその場でリネームできます。面倒ですから。

![DffShxのレジストリ](./images/DffShx-registry.png)


### UpdateShx

DffShxなどや手入力で日付が付与されたファイルの日付だけを更新することができます。週報ファイルなど日付付きファイルを更新したいときに使います。

![日付を更新](./images/UpdateShx.png)

* `Up-to-date` = ファイルに含まれる日付(のパターン)を見つけると今日の日付に**変更**します。(例: 〇〇報告-2024-03-20.doc -> 〇〇報告-2024-03-21.doc)
* `insert date into file` = ファイルの先頭に今日の日付を挿入します。 (例: 〇〇報告.doc -> 2024-03-20-〇〇報告.doc)
* `Append date to file` = ファイルの末尾に今日の日付を挿入します。 (例: 〇〇報告.doc -> 〇〇報告-2024-03-20.doc)
* `Just Now` = 日付がついたファイルはそのままでを今日の日付に変更して**コピー**します。 (例:〇〇報告-2024-03-20.doc -> 〇〇報告-2024-03-21.doc)
* 以下略

DffShxと同じく日付のフォーマットはレジストリに `%Y-%m-%d` とか `%Y%m%d` とかを指定して生成するようにしています。
またShell APIを使っているので, ファイル名の変更やファイルのコピーはUNDOできます。

## 既知の不具合

* [GpShx] ショートカットファイル1つだけ選択すると正しくパスを取得することができますが, 複数のショートカットファイルを選ぶとマウスポインタのあるファイル名しか取得できません。
* [DffShx] メニューが表示されない場所があります。 どこで出ないかは忘れてしまいました。
* [UpdateShx] 既存のファイルに含まれる数字を誤って日付と解釈してしまうことがあります。日付の正規表現をかなり甘くしているので。

## 今後のリリース計画

今日までにフリーウェアとして公開のつもりでしたが多忙でできませんでした。以下がある程度完成したら GitHubで公開したいと思います。
今はプライベートリポジトリだったりします。

* [x] ソースコードの整理: 重複コード/ファイルを削除
* [x] インストーラへの各エクステンションのプロジェクトを統合
* [ ] コード署名(証明書発行料金が安ければ)
* [x] ライセンスの決定(Apache?)
* [ ] GitHub Actions を使ったCI/CD

できれば...
* [ ] ちょこまかとした改善(ファイル名のソートとか)
* [ ] レジストリカスタマイズのアプリケーションの作成

## 参考資料
* [runner-images/images/windows/Windows2022-Readme.md](https://github.com/actions/runner-images/blob/5a88360f2a860a404b3aa18a4346443b4ab4bf3b/images/windows/Windows2022-Readme.md)
* [実行時ファイルのパスを設定する方法](https://stackoverflow.com/questions/60169752/how-to-update-the-path-in-a-github-action-workflow-file-for-a-windows-latest-hos)
* [GitHub Actions でビルド時に環境変数を設定する方法](https://docs.github.com/en/actions/writing-workflows/choosing-what-your-workflow-does/workflow-commands-for-github-actions#environment-files)
