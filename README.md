# c-projects

C17 のサンプルをビルドし、VS Code で変数を見ながら実行できる環境です。最初は `hello` で動作を確認し、次の 2 本で並列加算と Compare-and-Swap（CAS）を試せます。

## 端末で実行する

Linux（x86_64、aarch64）向けの Nix flake に Clang、OpenMP、CMake、Ninja、clangd、LLDB をまとめています。`flake.lock` でツールのバージョンを固定しています。

```sh
git clone https://github.com/hjosugi/c-projects.git
cd c-projects
nix develop
cmake --workflow --preset debug
./build/debug/hello
./build/debug/lost_update
OMP_NUM_THREADS=4 ./build/debug/parallel_sum
```

`cmake --workflow --preset debug` は構成、ビルド、テストを順に実行します。Nix で flakes が無効な場合は `nix --extra-experimental-features 'nix-command flakes' develop` でシェルを開けます。既に C17 と OpenMP に対応する GCC または Clang、CMake 3.25 以降、Ninja がある場合は、`nix develop` を省略して同じ手順を使えます。

## VS Code でビルド・デバッグする

1. 上の開発シェルで `code .` を実行します。起動済みの VS Code が Nix のツールを見つけられない場合は、すべてのウィンドウを閉じてから開発シェルで起動し直してください。
2. 拡張機能ビューで `@recommended` を検索し、このワークスペースの推奨拡張をインストールします。入力補完と保存時の整形に clangd、プリセット選択とテスト表示に CMake Tools、デバッガーに LLDB DAP を使います。 [clangd](https://marketplace.visualstudio.com/items?itemName=llvm-vs-code-extensions.vscode-clangd) · [CMake Tools](https://marketplace.visualstudio.com/items?itemName=ms-vscode.cmake-tools) · [LLDB DAP](https://marketplace.visualstudio.com/items?itemName=llvm-vs-code-extensions.lldb-dap)
3. `Ctrl+Shift+B` で Debug ビルドします。clangd はこのとき生成される `build/debug/compile_commands.json` を参照します。CMake Tools で構成プリセットを聞かれたら `debug` を選びます。
4. 「実行とデバッグ」で `hello`、`lost_update`、`parallel_sum` のいずれかを選び、F5 を押します。例えば `parallel_sum.c` の `atomic_compare_exchange_weak_explicit` の行にブレークポイントを置くと、`expected` と `delta` を確認できます。

「タスクの実行」からは `C: run sample` でサンプルを選んで実行でき、`CTest: test (debug)` でテストを一括実行できます。どちらも先に Debug ビルドを行います。設定はすべて [.vscode](.vscode) にあります。

## 並列加算で見るところ

| サンプル | 実行すると分かること |
| --- | --- |
| [hello.c](examples/hello.c) | `Hello, C!` が表示されれば、コンパイルと実行ができています。 |
| [lost_update.c](examples/lost_update.c) | 2 スレッドが同じ 0 を読み、バリアを通ってから両方が 1 を書きます。読み書きはそれぞれアトミックでも、2 回の加算のうち 1 回が失われます。 |
| [parallel_sum.c](examples/parallel_sum.c) | 100 万個の値（3 と −1 を交互に配置）を逐次、OpenMP の `critical`、C17 の CAS、OpenMP の `reduction` で合計します。4 方式とも期待値は 1,000,000 です。 |

CAS のループでは共有の合計を `atomic_load_explicit` で読みます。比較に失敗すると `expected` に観測値が入るので、次の試行で `expected + delta` を計算し直します。この例でスレッド間に共有する更新は合計 1 個だけなので、`memory_order_relaxed` で足ります。出力の `CAS retries` は全スレッドの再試行回数です。weak CAS では値が一致していても失敗する場合があります。実行環境の `atomic_int` がロックフリーかどうかも表示します。 [C の compare-exchange](https://en.cppreference.com/w/c/atomic/atomic_compare_exchange.html)

実行時間を見るときは Release ビルドでスレッド数を変え、数回ずつ実行してください。計測には OpenMP のスレッド起動や CAS の再試行集計も含まれます。スレッド数や競合の度合いで各方式の順位は変わります。

```sh
cmake --workflow --preset release
OMP_NUM_THREADS=1 ./build/release/parallel_sum
OMP_NUM_THREADS=4 ./build/release/parallel_sum
```

並列加算の題材は Liu, An-Chi（劉安齊）氏の記事を参考にしています。 [Compare-and-Swap でロックフリーを実現する](https://tigercosmos.xyz/ja/post/2020/10/system/cas-lock-free/)
