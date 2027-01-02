#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
export QPL_HOME="$PWD"
tmp=$(mktemp -d /tmp/qplXXXXXX)
trap 'rm -rf "$tmp"' EXIT
cp tests/bench.pl "$tmp/sample.pl"
./qpl -r > "$tmp/build" <<PL
use_module(compiler).
compile_file('$tmp/sample.pl',c).
compile_file('$tmp/sample.pl',o).
halt.
PL
grep -Fq 'Qtail_sort(' "$tmp/sample.c"
grep -Fq 'Qtail_partition(' "$tmp/sample.c"
for ext in pl o; do
    ./qpl -r > "$tmp/log" <<PL
['$tmp/sample.$ext'].
nl,list50(X),qsort(X,R,[]),write(result(R)),nl,fail.
nl,qsort([],R,t),write(result(R)),nl,fail.
nl,qsort([3,-1,3,0],R,T),T=[z],write(result(R)),nl,fail.
nl,partition([3,2,0,2,-1,5],2,L,R),write(result(L,R)),nl,fail.
nl,qsort([3,1,2],[1,X,3],[]),write(result(X)),nl,fail.
nl,(qsort([3,2],R,[]),fail;R=free),write(result(R)),nl,fail.
nl,partition([1,2],2,X,X),write(result(X)),nl,fail.
nl,qsort([2,1.5,0],R,[]),write(result(R)),nl,fail.
halt.
PL
    grep '^result(' "$tmp/log" > "$tmp/$ext.results"
done
diff -u "$tmp/pl.results" "$tmp/o.results"
test "$(wc -l < "$tmp/o.results")" -eq 7
grep -Fxq 'result([-1,0,3,3,z])' "$tmp/o.results"
grep -Fxq 'result([0,-1],[3,2,2,5])' "$tmp/o.results"
grep -Fxq 'result(free)' "$tmp/o.results"
