#!/bin/sh
# Compare the order of all nine-queen solutions and mid-scan fallback.
set -eu
cd "$(dirname "$0")/.."
export QPL_HOME="$PWD"
tmp=$(mktemp -d /tmp/qplXXXXXX)
trap 'rm -rf "$tmp"' EXIT
cp tests/queens.pl "$tmp/sample.pl"
./qpl -r -m 60 > "$tmp/build" <<PL
use_module(compiler).
compile_file('$tmp/sample.pl',c).
compile_file('$tmp/sample.pl',o).
halt.
PL
grep -Fq 'Qsmall_int(arg2' "$tmp/sample.c"
for ext in pl o; do
    ./qpl -r -m 60 > "$tmp/$ext.log" <<PL
['$tmp/sample.$ext'].
test.
nodiag([1|T],5,1),!,write(open_tail(T)),nl,fail.
nodiag([1,2.0],5,1),write(float_ok),nl,fail.
nodiag([1,3.0],5,1),write(unexpected),nl,fail.
nodiag([1,7],5,1),write(unexpected),nl,fail.
nodiag([1,3],5,1),write(unexpected),nl,fail.
nodiag([1,2],5,1073741823),write(limit_ok),nl,fail.
halt.
PL
    grep -oE '\[[1-9](,[1-9]){8}\]' "$tmp/$ext.log" > "$tmp/$ext.answers"
    test "$(wc -l < "$tmp/$ext.answers")" -eq 352
    grep -Fq 'open_tail([])' "$tmp/$ext.log"
    grep -Fq float_ok "$tmp/$ext.log"
    grep -Fq limit_ok "$tmp/$ext.log"
    ! grep -q unexpected "$tmp/$ext.log" || exit 1
done
cmp "$tmp/pl.answers" "$tmp/o.answers"
