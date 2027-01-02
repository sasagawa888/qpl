# Quick-Prolog 1.10 と SWI-Prolog 9.0.4 の比較

2027年1月2日計測。表は各7回の CPU 時間の中央値で、値が小さいほど高速です。

| 問題 | 反復回数 | Quick-Prolog（ms） | SWI-Prolog（ms） | 速かった処理系と倍率 |
|---|---:|---:|---:|---|
| derive | 1,000 | 10.987 | 3.178 | SWI 3.46倍 |
| devide10 | 1,000 | 7.478 | 1.432 | SWI 5.22倍 |
| log10 | 1,000 | 6.220 | 0.642 | SWI 9.68倍 |
| nreverse | 1,000 | 26.692 | 14.626 | SWI 1.82倍 |
| ops8 | 1,000 | 6.826 | 1.155 | SWI 5.91倍 |
| bench/qsort.pl | 1,000 | 32.708 | 32.152 | SWI 1.02倍 |
| serialize | 1,000 | 56.618 | 17.343 | SWI 3.26倍 |
| times10 | 1,000 | 7.105 | 1.273 | SWI 5.58倍 |
| Boyer | 1 | 293.314 | 33.129 | SWI 8.85倍 |
| 9-Queens | 16 | 135.473 | 330.972 | Quick 2.44倍 |
| tests/bench.pl の qsort | 10,000 | 48.867 | 330.312 | Quick 6.76倍 |

2種類の qsort は入力と節の構成が異なります。`tests/bench.pl` では Quick-Prolog の小整数リスト用 CELL 処理が働きます。

## 計測条件

- AMD Ryzen 5 5600G の論理 CPU 2 に固定し、両処理系の実行順を交互に入れ替えました。毎回新しいプロセスを起動し、起動、コンパイル、読み込み、検算の時間は除外しました。
- **Quick-Prolog** は全プログラムを再コンパイルし、`-m 60` と `measure/1` を使用しました。
- **SWI-Prolog** は `swipl -q -f none` でソースを読み込み、`statistics(cputime, T)` の差を取りました。`use_module(stdlib)` と Boyer の `clibrary/1` 指定を除き、`between/3` は組み込み、`ifthenelse/3` は Quick-Prolog の標準ライブラリと同じ2節を使用しました。
- 最初の8本は `bench/` の `test/0`、Boyer は `top/0`、9-Queens は `tests/queens.pl` の `test16/0`、最後の qsort は `run(qsort,10000)` を実行しました。

## 検算

微分、反転、整列、番号付けの結果と、9-Queens の352解および出現順序は両処理系で一致しました。

Boyer の `verify/0` は両処理系で単独実行に成功しました。Quick-Prolog では同じ問い合わせで `top,verify.` と続けると、`top/0` の成功後に変数領域が不足しました。
