#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
export QPL_HOME="$PWD"
tmp=$(mktemp -d /tmp/qplXXXXXX)
trap 'rm -rf "$tmp"' EXIT
cp tests/bug.pl "$tmp/sample.pl"
./qpl -r > "$tmp/build" <<PL
use_module(compiler).
compile_file('$tmp/sample.pl',c).
compile_file('$tmp/sample.pl',o).
halt.
PL
grep -Fq 'Smake_nondet(&&append_3,' "$tmp/sample.c"
grep -Fq 'Qmatch_pair(arg1,varH,varT,th)' "$tmp/sample.c"
grep -Fq 'Qmatch_pair(arg3,varH,varR,th)' "$tmp/sample.c"
for ext in pl o; do
    ./qpl -r > "$tmp/log" <<PL
['$tmp/sample.$ext'].
nl,append([a,b],[c],Z),write(result(Z)),nl,fail.
nl,append(X,Y,[a,b]),write(result(X,Y)),nl,fail.
nl,append([A|T],[c],[a,b,c]),write(result(A,T)),nl,fail.
nl,append([X,X],[],[a,b]),write(result(unexpected)),nl,fail.
nl,(append([X,b],[],[a,c]);X=free),write(result(X)),nl,fail.
halt.
PL
    grep '^result(' "$tmp/log" > "$tmp/result"
    diff -u - "$tmp/result" <<'EXPECTED'
result([a,b,c])
result([],[a,b])
result([a],[b])
result([a,b],[])
result(a,[b])
result(free)
EXPECTED
done
echo 'Quick-Prolog append/3 passed'
