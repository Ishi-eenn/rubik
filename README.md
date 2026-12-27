# rubik

3x3x3 ルービックキューブを **少ない手数で** 解くプログラム。
Kociemba の 2 フェーズ法を C++17 で実装し、ランダムな 30 手スクランブルを
**平均約 19.5 手・約 1 秒** で解きます（課題の合格ライン: 平均 50 手以下・3 秒以内）。

アルゴリズムの詳しい説明（図つき）は [docs/ALGORITHM.md](docs/ALGORITHM.md) を参照してください。

## ビルド

```bash
make        # ./rubik を作る
make test   # 単体テストを実行 (OpenGL 不要)
make re / make clean / make fclean
```

### デモ

```bash
make demo       # 下のデモのあと、3D 表示を開く (q で終了)
make demo-cli   # ターミナルだけのデモ
make visual     # 3x3x3 を解いて 3D 表示 (ステップ表示つき)
make visual-2x2 # 2x2x2 を最短で解いて 3D 表示
make visual VIS_LEN=30 VIS_SEED=7 VIS_ALGO=thistlethwaite   # 長さ・シード・アルゴリズムを変更
make demo DEMO_N=50 DEMO_LEN=40 DEMO_SEED=7   # 個数・長さ・シードを変更
```

`make demo-cli` は次の順に実行します:
課題の例 (`| cat -e`) → 25 手スクランブルの解と `wc -w` → ランダムな 30 手スクランブル 10 個の統計
→ エラー処理（不正な手・引数なし）→ ステップ分割表示（`-s`）。

- 必要なもの: C++17 コンパイラ、OpenGL + GLUT（3D 表示用）
- macOS: OS 標準の `OpenGL.framework` / `GLUT.framework` を使うので追加インストール不要
- Linux: `freeglut` などの GLUT 実装が必要（`-lGL -lGLU -lglut`）

## 使い方

```bash
./rubik "<スクランブル>"
```

```console
$ ./rubik "F R U2 B' L' D'" | cat -e
D L B U2 R' F'$
$ ./rubik "R2 D' B' D F2 R F2 R2 U L' F2 U' B' L2 R D B' R' B2 L2 F2 L2 R2 U2 D2" | wc -w
19
```

- 記法は標準の `F R U B L D` と修飾子 `'`（反時計回り）・`2`（180度）。
- 手は 1 個以上の空白で区切る。スライス (`M E S`) と持ち替え (`x y z`) は不可。
- 出力は 1 行の解法。手数は HTM（90度も180度も 1 手）で、`wc -w` がそのままスコア。
- 不正な入力は `Error: ...` を標準エラーに出して終了コード 1。

### オプション（ボーナス）

オプションは `-` で始まり、スクランブルより前に置きます。

| オプション | 内容 |
|---|---|
| `-v`, `--visual` | スクランブルと解法を 3D でアニメーション表示 |
| `-s`, `--steps` | 解法を 2 ステップ（向き → 位置）に分けて、1 手ごとの進み具合を表示 |
| `-g`, `--generate <len>` | 長さ `<len>` のランダムなスクランブルを生成して解く |
| `-n`, `--count <n>` | `-g` と併用: `<n>` 個まとめて解いて統計を表示 |
| `--seed <n>` | `-g` と併用: 乱数のシード（同じ値なら同じスクランブル） |
| `-t`, `--time <ms>` | 1 キューブあたりの探索時間（既定: 起動から合計 1000ms） |
| `-a`, `--algo <name>` | アルゴリズムの選択: `kociemba`（既定）/ `thistlethwaite` / `best`（両方解いて短い方） |
| `--2x2` | 2x2x2（ポケットキューブ）を最短手数で解く。`-g` `-n` `-v` と併用可 |

```bash
./rubik -v "R U R' U'"          # 3D 表示
./rubik -s "R U R' U' F2 D"     # ステップ分割表示
./rubik -g 25 -v -s             # 生成したスクランブルを解いて、説明つきで 3D 表示
./rubik -g 30 -n 50             # 50 個解いて平均手数・最大時間を表示
./rubik -a thistlethwaite -s "R U R' U' F2 D"   # 4 フェーズ法で解いて 4 ステップ表示
./rubik -a best "R U R' U' F2 D"                # 2 つのアルゴリズムの短い方
./rubik --2x2 -v "R U R' F2 L D"                # 2x2x2 を最短で解いて 3D 表示
```

#### 3D 表示の操作

| キー / マウス | 動作 |
|---|---|
| `space` | 一時停止 / 再開 |
| `n` | 1 手だけ進める |
| `r` | 最初から再生 |
| `+` / `-` | 速度を変える |
| ドラッグ | 視点を回す |
| `q` / `Esc` / ウィンドウのばつボタン | 終了 |

#### ステップ分割表示（`-s`）の例

```text
Step 1/2: Orient  (12 moves, any face turn)
    move   corners   edges  middle   (oriented / in middle layer)
    start      4/8      4/12      2/4
    ...
    B          8/8     12/12      4/4
Step 2/2: Permute  (7 moves, U D R2 L2 F2 B2 only)
    move   corners   edges           (in home position)
    ...
    F2         8/8     12/12
Solved in 19 moves (12 + 7).
```

## 性能

ランダムな 30 手スクランブル 100 個（探索 850ms/個）での解の長さ:

| 手数 | 17 | 18 | 19 | 20 | 21 |
|---|---|---|---|---|---|
| 個数 | 2 | 8 | 31 | 52 | 7 |

平均 19.54 手。表の生成は約 0.15 秒、1 回の実行は約 1.0 秒です。

| アルゴリズム | 平均手数 (30 手スクランブル) | 時間 |
|---|---|---|
| `kociemba`（既定） | 約 19.5 手 | 約 1.0 秒（時間いっぱい短縮を続ける） |
| `thistlethwaite` | 約 31 手 | 約 0.01 秒 |
| `--2x2`（2x2x2, 最短） | 約 8.7 手（最大 11 手） | 表の生成込みで約 0.2 秒 |

## ファイル構成

```text
include/  src/
  Move          手の番号付け・パース・文字列化
  CubieCube     キューブの内部表現 (コーナー/エッジの置換と向き)
  Coord         キューブ <-> 整数座標の変換
  Tables        移動表・枝刈り表の生成
  Solver        2 フェーズ法の探索
  Thistlethwaite  4 フェーズ法 (-a thistlethwaite)
  Pocket        2x2x2 の最短解ソルバー (--2x2)
  Explain       ステップ分割と進み具合の計測 (-s)
  Scramble      ランダムスクランブル生成 (-g)
  CubeModel     3D 描画用の幾何モデル (OpenGL 非依存)
  Viewer        GLUT による 3D 表示 (-v)
  main.cpp      引数処理
tests/test_cube.cpp   単体テスト
docs/ALGORITHM.md     アルゴリズムの解説
```
