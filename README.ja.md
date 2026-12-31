<h1 align="center">Aster Expression</h1>

<p align="center"><a href="README.md">English</a> · <a href="README.zh-CN.md">简体中文</a> · <strong>日本語</strong></p>

<p align="center"><strong>小さなロボットに、表情豊かな目を。</strong><br>ブラウザでまばたきを試し、同じ C++ エンジンで RGB565 画面に描画できます。</p>

<p align="center"><a href="https://aster-online.github.io/aster-expression/"><strong>Studio を開く ↗</strong></a> · <a href="https://aster-online.github.io/aster-expression/k151-classic.mp4">映像を見る</a> · <a href="docs/integration.md">組み込みガイド</a></p>

<p align="center">
  <a href="https://aster-online.github.io/aster-expression/k151-classic.mp4"><picture>
    <source media="(prefers-reduced-motion: reduce)" srcset="docs/aster-expression.svg">
    <img src="docs/k151-hero.gif" width="100%" alt="Classic の表情で目覚めてウインクする K151。クリックで音声付きの 16 秒の映像を再生。">
  </picture></a>
</p>

## 同じしぐさを 3 種類のスキンで

[頭をなでる](https://aster-online.github.io/aster-expression/#cuddle/pixel)と、右上にハートが現れます。一時停止してからスキンを切り替えると、同じ瞬間の目の形を比べられます。インストールも実機も不要です。

<p align="center">
  <a href="docs/skins.gif"><img src="docs/skins-poster.png" width="100%" alt="3 種類のスキンで見比べる好奇心の表情。クリックで同時再生。"></a>
</p>

[Pixel](https://aster-online.github.io/aster-expression/#wall/pixel) · [Classic](https://aster-online.github.io/aster-expression/#wall/classic) · [Amber](https://aster-online.github.io/aster-expression/#wall/amber) · [会話デモ](docs/dialogue.gif)

表情一覧には **43 種類のアニメーションと 3 種類の設定画面** があります。タイルを選んで時間軸を動かすか、**Play dialogue** で接続から割り込みまでの 7.4 秒間を再生できます。

<details>
<summary>3 種類のアニメーション一覧を表示</summary>

[![Pixel の表情一覧](docs/pixel-wall.gif)](https://aster-online.github.io/aster-expression/#wall/pixel)

[![Classic の表情一覧](docs/classic-wall.gif)](https://aster-online.github.io/aster-expression/#wall/classic)

[![Amber の表情一覧](docs/amber-wall.gif)](https://aster-online.github.io/aster-expression/#wall/amber)

</details>

## 画面に合わせて配置する

[接続中の表情](https://aster-online.github.io/aster-expression/#connecting/classic)を **10 種類の画面レイアウト** で試せます。両目の縦横比を保ち、インジケーター、字幕、ステータスの領域を個別に確保します。円形画面の端や切り欠きも確認できます。

<p align="center">
  <a href="docs/display-profiles.png"><img src="docs/display-profiles.png" width="100%" alt="128 × 128 の AtomS3R から 412 × 412 の Watcher までの 10 レイアウト。"></a>
</p>

[画面プロファイル](docs/display-adaptation.md) · [表情を作る](studio/README.md#make-an-expression) · [描画方式を比べる](studio/README.md#compare-eye-renderers)

## ファームウェアに組み込む

[engine/](engine) をプロジェクトにコピーします。必要な言語規格は **C++17 以上** です。C++20 の設定もそのまま使えます。CMake のターゲット名が `robot` の場合は次の行を追加します。

```cmake
include("${CMAKE_CURRENT_LIST_DIR}/engine/sources.cmake")
target_sources(robot PRIVATE ${ASTER_EXPRESSION_SOURCES})
target_include_directories(robot PRIVATE "${ASTER_EXPRESSION_INCLUDE_DIR}")
target_compile_features(robot PRIVATE cxx_std_17)
```

[組み込みガイド](docs/integration.md)に沿って単調増加する時計、タイルバッファ、画面への書き込みコールバックを用意します。エンジンが表情の遷移と変更領域の再描画を担当します。

<details>
<summary>パソコンで 1 フレームを描画する</summary>

CMake 3.18 以上と C++17 以降のコンパイラを使用し、リポジトリのルートで実行します。

```sh
cmake -S . -B build/native
cmake --build build/native
build/native/aster-preview k151 pixel curious 540 build/curious.ppm
```

`build/curious.ppm` で 540 ミリ秒時点の表情を確認できます。

</details>

[Studio をローカルでビルド](studio/README.md#build-studio-offline) · [設計](docs/architecture.md) · [ビルド状況](https://github.com/aster-online/aster-expression/actions/workflows/studio.yml)

## ライセンス

コード、表情の定義、実行時のアセットには [MIT ライセンス](LICENSE) が適用されます。ブランドマークおよびデモ画像、映像、音楽を含むプロモーション素材に関する権利はすべて留保されています。

Dennis Hoelscher 氏の [FluxGarage RoboEyes](https://github.com/FluxGarage/RoboEyes) に感謝します。目の形、まばたき、視線の表現から着想を得て、レイアウトと描画処理は Aster が独自に実装しました。
