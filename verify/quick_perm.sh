#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
export QPL_HOME="$PWD"
tmp=$(mktemp -d /tmp/qplXXXXXX)
trap 'rm -rf "$tmp"' EXIT
cp tests/quick_perm.pl "$tmp/sample.pl"
./qpl -r > "$tmp/build" <<PL
use_module(compiler).
compile_file('$tmp/sample.pl',c).
compile_file('$tmp/sample.pl',o).
halt.
PL
grep -Fq 'Smake_nondet(&&perm_2,' "$tmp/sample.c"
grep -Fq 'Smake_nondet(&&pick_3,' "$tmp/sample.c"
python3 - > "$tmp/expected" <<'PY'
from itertools import permutations
for items in ("", "a", "abc", "aab", "abcdef"):
    for seq in permutations(items):
        print("result([" + ",".join(seq) + "])")
PY
cat >> "$tmp/expected" <<'EXPECTED'
result(a,b)
result(b,a)
result(free)
result(restored)
EXPECTED
for ext in pl o; do
    timeout 30 ./qpl -r > "$tmp/log" <<PL
['$tmp/sample.$ext'].
nl,perm([],X),write(result(X)),nl,fail.
nl,perm([a],X),write(result(X)),nl,fail.
nl,perm([a,b,c],X),write(result(X)),nl,fail.
nl,perm([a,a,b],X),write(result(X)),nl,fail.
nl,perm([a,b,c,d,e,f],X),write(result(X)),nl,fail.
nl,perm([A,B],[a,b]),write(result(A,B)),nl,fail.
nl,(perm([A,A],[a,b]);A=free),write(result(A)),nl,fail.
nl,(perm([a,b,c],X),fail;X=restored),write(result(X)),nl,fail.
halt.
PL
    grep '^result(' "$tmp/log" > "$tmp/result"
    diff -u "$tmp/expected" "$tmp/result"
done
echo 'Quick-Prolog perm/2 passed'
