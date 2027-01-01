# Quick-Prolog アイディアメモ

SCBMの証明手順とバックトラックの仕組みを引き継ぎ、コンパイルしたコードが計算に使うデータをコンパイラ側で管理する。

本体のインタプリタは、すでに項をパースし、アトムや文字列などにセルを割り当てている。コンパイラ側ではそのセルのインデックスだけを持ち、実体は本体に任せる。

以下のCコードは設計を示す草案である。SCBMの制御については [SCBM.md](SCBM.md) を参照。

## セルの構造

1個の `CELL` は8バイト。前半の `info` にデータの種類と引数の個数を、後半の `entity` に値またはインデックスを格納する。

| フィールド | 型 | 内訳 |
|---|---|---|
| `info` | 符号なし32ビット整数 | `tag` 8ビット、`arity` 8ビット、`reserve` 16ビット |
| `entity` | 符号付き32ビット整数 | 値またはインデックス |

`arity` はファンクタの引数の個数（0〜255）を表す。`reserve` は将来の拡張用に空けておく。

`info` の下位8ビットをタグ、次の8ビットを引数の個数、上位16ビットを予約領域とする。

```c
#include <stdint.h>

typedef struct {
    uint32_t info;
    int32_t entity;
} CELL;

#define Qtag(x)   ((x).info & 0xffu)
#define Qarity(x) (((x).info >> 8) & 0xffu)
```

例えば小整数123は `(CELL){INT, 123}`、変数番号 i は `(CELL){VAR, i}` で表す。

| tag | 意味 | entity の内容 |
|---|---|---|
| `IDX` | 間接参照 | `work_area` 内の参照先の番地 |
| `FUN` | ファンクタ | 本体のファンクタのセル番号 |
| `INT` | 小整数 | 整数の即値 |
| `FLT` | 浮動小数点数 | 本体のセル番号 |
| `LNG` | longnum | 本体のセル番号 |
| `BIG` | bignum | 本体のセル番号 |
| `ATM` | アトム | 本体のセル番号 |
| `VAR` | 通常の変数 | `var_area` のインデックス |
| `ANON` | 無名変数 `_`（anonymous） | 単一化で読み捨てる場合は未使用 |
| `LIS` | リストのペア | `work_area` 内の CAR の番地 |
| `STR` | 文字列 | 本体のセル番号 |

## スレッドごとの作業領域

| 配列 | 管理用の変数 | 用途 |
|---|---|---|
| `work_area[THREADSIZE][WORKSIZE]` | `wp[th]` | 項を構成するセルを置く |
| `var_area[THREADSIZE][VARSIZE]` | `ac[th]` | 変数ごとに束縛先のタグと値を1個の `CELL` に格納する |
| `local_stack[THREADSIZE][STACKSIZE]` | `sp[th]` | 本体と同じスタック構造で変数の束縛を記録する |

作業領域の位置を示す変数もスレッドごとに持つ。

```c
int wp[THREADSIZE];
int ac[THREADSIZE];
int sp[THREADSIZE];
```

SCBMでは、スレッド `th` の再試行に備えて `wp[th]`、`ac[th]`、`sp[th]` を保存する。バックトラック時には、保存した `sp[th]` を基準に変数の束縛を取り消し、`ac[th]` と `wp[th]` を保存時の位置に戻す。他のスレッドの作業領域には触れない。

以下の例では、番地は各スレッドの `work_area` のインデックスを表す。`foo`、`a`、`b`、`NIL` は読みやすいように本体のセル番号を名前で示す。

### 変数の束縛

```c
CELL var_area[THREADSIZE][VARSIZE];
```

`VAR i` は `var_area[th][i]` を指す。例えば、変数 X を `VAR 0` とすると、X の束縛先は次のように表せる。

| 束縛 | `var_area[th][0]` の内容 |
|---|---|
| `X = 123` | `INT 123` |
| `X = a` | `ATM a` |
| `X = [1,2]` | `LIS p`（p は先頭ペアの CAR の番地） |
| `X = foo(a,b)` | `IDX p`（p は `FUN` の番地） |

### 未束縛変数の初期化と確保

SCBMの生成関数の冒頭で、述語に分岐する前に `wp[th]`、`sp[th]`、`ac[th]` を初期化する。入れ子の呼び出しでは、呼び出し元が使用中の領域と束縛を保持する。

コンパイル側では未束縛の変数は自分自身を指す。新しい問い合わせで作業領域を初期化するときは、全スロットを自己参照にしておく。

```c
wp[th] = 0;
sp[th] = 0;
ac[th] = 0;
for (int i = 0; i < VARSIZE; ++i)
    var_area[th][i] = (CELL){VAR, i};
```

コンパイラは必要な変数の数が残り容量に収まることを確認するコードを生成する。確保は次の2行で済むため、専用の `Qmakevariant` は設けない。

```c
int i = ac[th]++;
CELL x = {VAR, i};
```

この方式では、再利用するスロットが必ず自己参照に戻っている必要がある。再試行時は `Qunbind(saved_sp, th)` で束縛を取り消してから `ac[th]` を戻す。

## ファンクタと引数

`foo(a,b)` では、`FUN` の直後に引数を順番に置く。

```text
番地  tag  arity  entity
  0   FUN    2    foo
  1   ATM    -    a
  2   ATM    -    b
```

ファンクタの番地を p とすると、第 n 引数の番地は p + n になる。引数は1から数える。

### 複合項を引数に持つ場合

`foo(bar(a),b)` では、引数ごとに1セルを確保し、`bar(a)` の本体を別の場所に置く。第1引数の `IDX` は `bar/1` の `FUN` を指す。

```text
番地  tag  arity  entity
  0   FUN    2    foo
  1   IDX    -    3
  2   ATM    -    b
  3   FUN    1    bar
  4   ATM    -    a
```

これで第2引数は番地2のままになる。リストの CAR や CDR にも、`FUN` とその引数からなる項を格納するときは同じ規則を使う。

#### 現在の実装範囲

`library/compiler.pl` は節頭の複合項と、決定的な単独の等式 `X = 複合項` に対して、照合用の `const CELL[]` を生成する。先頭の `Q_FUN` にファンクタと引数の個数を持たせ、入れ子の複合項は配列先頭からの添字 `Q_IDX` で参照する。小整数は `Q_INT`、変数やリストなど本体の項は `Q_REF` に格納する。

`jump.h` の `Qmatch_compound` は `Qfollow_binding` で変数の束縛だけをたどり、入力の複合項を元の位置で照合する。`Jderef_tail` はリスト以外の複合項を再帰的にコピーするため、変数テーブルを利用できない旧ローダーとの互換用に限ってこの照合で使う。

束縛をたどった先がアトムや数値なら照合は失敗し、匿名変数なら束縛せずに成功する。どちらの場合も作業セルを確保しない。未束縛変数に複合項を渡すときだけ `Qbuild_compound` でその部分を本体の項に変換する。配列へのポインタは束縛に残さず、変数の共有と失敗時の復元は従来の SCBM に任せる。一般の述語呼び出しの引数やリスト内の複合項は、引き続き本体の表現を使う。

## リストはペアの入れ子で表す

`[H|T]` を `.(H,T)` というペアとして扱う。各ペアの CAR（頭部 H）と CDR（尾部 T）を隣り合う2セルに置く。`LIS` の `entity` を p とすると、次のように参照できる。

| 部分 | セル |
|---|---|
| CAR | `work_area[th][p]` |
| CDR | `work_area[th][p + 1]` |

### `[1,2|3]` の配置

`.(1,.(2,3))` では、外側のペアの CDR が内側のペアを指す。

```text
番地  tag  entity
  0   LIS  1       外側のペアを指す
  1   INT  1       CAR
  2   LIS  3       CDR → 内側のペアを指す
  3   INT  2       内側の CAR
  4   INT  3       内側の CDR
```

### 末尾の違い

最後の CDR（番地4）を変えるだけで、次の3通りを表現できる。

| 項 | ペアによる表記 | 番地4のセル |
|---|---|---|
| `[1,2\|3]` | `.(1,.(2,3))` | `INT 3` |
| `[1,2]` | `.(1,.(2,[]))` | `ATM NIL` |
| `[1,2\|X]` | `.(1,.(2,X))` | `VAR` と X の `var_area` インデックス |

通常のリストは最後の CDR が空リスト `[]` になる。CAR にある `ATM NIL` は要素としての `[]` を表すので、終端専用のタグは要らない。

### `[1,2]` の先頭に b をコンスする

元のリストの先頭ペアを新しいペアの CDR から参照する。番地0〜4はそのまま使い、番地5〜7を追加する。

```text
番地  tag  entity
  0   LIS  1       [1,2]
  1   INT  1
  2   LIS  3
  3   INT  2
  4   ATM  NIL
  5   LIS  6       [b,1,2]
  6   ATM  b       新しい CAR
  7   LIS  1       新しい CDR → 元の先頭ペア
```

番地0と番地7の `LIS` はどちらも番地1を指す。これで元のリストのペアをすべて共有できる。

## 変数の単一化とバックトラック

1. x または y のタグが `ANON` なら、束縛もスタックへの記録も行わずに `YES` を返す。`_` は出現ごとに独立している。`_X` のように名前がある変数には `VAR` を使う。
2. コンパイラ側で本体の `IS_ALPHA` に相当する判定は、セルのタグが `VAR` かどうかで行う。`VAR i` の場合は `entity` の値 i をそのまま使って `var_area[th][i]` を参照する。`cell_size` を引く必要はない。
3. `VAR` は変数への参照を表す。束縛済みかどうかは参照先の `CELL` を調べて判断する。

### 変数の参照をたどる Qderef

`VAR i` の参照先が同じ `VAR i` なら、その変数は未束縛なので返す。別の変数ならさらにたどる。`LIS` や `IDX` など、変数以外のセルはそのまま返す。リストや複合項の内部は展開しない。

```c
static inline CELL Qderef(CELL x, int th)
{
    while (Qtag(x) == VAR) {
        CELL next = var_area[th][x.entity];
        if (Qtag(next) == VAR && next.entity == x.entity)
            return x;
        x = next;
    }
    return x;
}
```

例えば `X → Y → 123` なら `Qderef(X, th)` は `INT 123` を返す。途中の `X → Y` は書き換えないので、`Qunbind` で Y の束縛だけを取り消すと、次の呼び出しでは未束縛の Y が返る。

### Qunify_var で変数を単一化する

引数は `CELL` で渡す。x は任意の項、y は `VAR` または `ANON` とする。複合項の本体は `IDX` で参照する。`Qtag` は `info` からタグを取り出す。

```c
int Qunify_var(CELL x, CELL y, int th)
{
    if (Qtag(x) == ANON || Qtag(y) == ANON)
        return YES;

    if (Qtag(x) == VAR)
        x = Qderef(x, th);
    y = Qderef(y, th);

    if (Qtag(x) == VAR) {
        /* 同じ未束縛変数なら束縛も記録も不要。 */
        if (Qtag(y) == VAR && x.entity == y.entity)
            return YES;

        Qpush_stack(x.entity, th);
        var_area[th][x.entity] = y;
        return YES;
    }

    if (Qtag(y) == VAR) {
        Qpush_stack(y.entity, th);
        var_area[th][y.entity] = x;
        return YES;
    }

    /* 両方とも値が決まっているので、一般の単一化に渡す。 */
    return Qunify_gen(x, y, th);
}
```

`Qpush_stack(i, th)` は新たに束縛する変数のインデックス i を記録する。バックトラック時には、記録を逆順に取り出して `var_area[th][i]` を `VAR i` に戻す。既存の変数間の参照は書き換えない。


### 束縛の記録と取り消し

`saved_sp` は同じスレッドで保存したスタック位置で、`0 <= saved_sp <= sp[th]` を前提とする。この草案では `info` の下位8ビットをタグとし、`VAR` セルの残りのビットは0とする。

```c
void Qpush_stack(int x, int th)
{
    if (sp[th] >= STACKSIZE)
	local_stack_overflow(th);
    local_stack[th][sp[th]++] = x;
}

int Qpop_stack(int th)
{
    return (local_stack[th][--sp[th]]);
}

void Qunbind(int saved_sp, int th)
{
    while (sp[th] > saved_sp) {
        int i = Qpop_stack(th);
        var_area[th][i] = (CELL){ .info = VAR, .entity = i };
    }
}
```

## 本体との接続

起動時に本体のセル配列の先頭番地を取得する。コンパイル側からはセル番号で本体のアトムや文字列を参照し、分解などの処理には従来の `subr` を利用する。

### 本体の引数を CELL に変換する

引数を本体側の `deref` でたどり、結果に応じて変換する。解を表示するため、元の問い合わせ変数との対応も保持する。

| 本体での参照結果 | コンパイル側に渡す CELL |
|---|---|
| 小整数 n | `INT n`（整数の即値） |
| アトム a | `ATM a`（本体のセル番号） |
| 初めて渡す未束縛変数 | `i = ac[th]++` で確保した `VAR i` |
| すでに対応付けた未束縛変数 | 同じ `VAR i` を再利用 |

例えば `X = 123, foo(X)` では `INT 123` を渡す。`foo(X,X)` では X に対して一度だけ番号を確保し、両方の引数に同じ `VAR i` を渡す。

本体の変数アトム x の `AUX` は変数判定用の `VAR` のまま保つ。コンパイル側との対応は次のように記録する。

| 操作 | 意味 |
|---|---|
| `SET_VAR(x, UNBIND)` | 対応なし |
| `SET_VAR(x, i)` | スレッド th の `var_area[th][i]` に対応する。0も有効 |
| `GET_VAR(x)` | 対応する変数番号を読み出す |

対応付けと束縛は別の操作である。`SET_VAR(x, i)` の直後に `var_area[th][i]` が `VAR i` なら、変数はまだ未束縛である。

### REPLで解を表示する

本体が変数名と ` = ` を表示し、値の表示を振り分ける。コンパイル側の変数は、番号とスレッド番号を受け取ったコンパイル側が自分の作業領域を参照して表示する。本体から `var_area` を直接読む必要はない。

例えば `X = 123` という解を表示するとき、対応先が3であれば次の経路をたどる。

```text
本体             X → GET_VAR(X) → 3
コンパイル側     Qprint_answer(3, th)
                 → Qderef(VAR 3, th) → INT 123
                 → Qprint で 123 を表示
```

以下は本体側の振り分け案。x は元の変数アトムで、対応の有効期間とスレッドが確認済みとする。

```c
int i = GET_VAR(x);
if (i != UNBIND)
    Qprint_answer(i, th);
else
    printanswer(deref(x, th));
```

コンパイル側では `Qderef` で値を取得し、タグ別の表示を `Qprint` に任せる。

```c
void Qprint_answer(int i, int th)
{
    CELL value = Qderef((CELL){VAR, i}, th);
    Qprint(value, th);
}
```

最初は `Qprint` で小整数とアトムを扱う。コンパイルした `write/1` でも値の表示処理を共用できる。REPLで必要な引用処理は本体の `printanswer` に合わせる。

### 本体と接続する際の確認事項

- **問い合わせごとの初期化**　本体の [init_repl()](../main.c) では、各スレッドの `variables` リストにある変数の `CAR`、`CDR`、`VAR` をすべて `UNBIND` に戻す。これにより、前の問い合わせで割り当てたコンパイル側の変数番号が `VAR` に残るのを防ぐ。
- **初期値と用途**　現行の [makevar](../cell.c) は `SET_VAR(y, NIL)` で初期化する。`NIL` は0なので、このままでは変数番号0と区別できない。[CLP(FD)](../clp.c) も同じフィールドを使うため、上の振り分けを使う前に用途を区別する必要がある。
- **対応の寿命**　同じ変数番号でもスレッドが違えば別の変数を指す。解の表示が終わるまで対応を保ち、バックトラックなどで番号を再利用する前に古い対応を解除または復元する。`Qunbind` が戻すのはコンパイル側の束縛だけである。
- **表示対象の選別**　[builtin.c](../builtin.c) は `printanswer` の呼び出し前に本体の束縛を調べる。コンパイル側だけで値が決まった変数も選べるようにし、対応付けただけの未束縛変数とは区別する。

## 最初の実験

`jump.h` 末尾の Quick-Prolog のコメント以降に、セルと作業領域、単一化の処理を置く。まず引数を受け取る経路を確認し、次に解を本体へ返す経路を確認する。

```prolog
foo(X) :- write(X).
answer(123).
```

| 問い合わせ | 確認すること |
|---|---|
| `foo(123).` | `write/1` が即値の 123 を表示する |
| `foo(abc).` | 本体のセル番号からアトム abc を表示する |
| `X = 123, foo(X).` | 本体で束縛済みの X を整数として渡す |
| `answer(X).` | コンパイル側で束縛した値を REPL が `X = 123` と表示する |
