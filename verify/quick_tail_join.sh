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
grep -Fq 'compiling concatenate/3 tail' "$tmp/build"
test "$(grep -c 'Qtail_join(' "$tmp/sample.c")" -eq 1
for ext in pl o; do
    ./qpl -r > "$tmp/log" <<PL
['$tmp/sample.$ext'].
concatenate([a,1,-2],T,R),T=[z],write(joined(R)),nl,fail.
concatenate([],T,R),R=x,write(empty(T)),nl,fail.
(concatenate([a],[b],R),fail;R=c),write(restored(R)),nl,fail.
concatenate([X,b,X],[c],[a,b,a,c]),write(shared(X)),nl,fail.
concatenate([a|T],[],[a,b]),write(open_tail(T)),nl,fail.
concatenate([a,b],[c],[a,x,c]),write(unexpected),nl,fail.
nreverse([a,b,c],R),write(reversed(R)),nl,fail.
halt.
PL
    grep -Fq 'joined([a,1,-2,z])' "$tmp/log"
    grep -Fq 'empty(x)' "$tmp/log"
    grep -Fq 'restored(c)' "$tmp/log"
    grep -Fq 'shared(a)' "$tmp/log"
    grep -Fq 'open_tail([b])' "$tmp/log"
    grep -Fq 'reversed([c,b,a])' "$tmp/log"
    ! grep -q unexpected "$tmp/log" || exit 1
done
