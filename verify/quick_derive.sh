#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
export QPL_HOME="$PWD"
tmp=$(mktemp -d /tmp/qplXXXXXX)
trap 'rm -rf "$tmp"' EXIT
cp bench/derive.pl "$tmp/sample.pl"
./qpl -r > "$tmp/build" <<PL
use_module(compiler).
compile_file('$tmp/sample.pl',c).
compile_file('$tmp/sample.pl',o).
halt.
PL
grep -Fq 'Smake_nondet(&&d_3,' "$tmp/sample.c"
grep -Fq 'Qfirst_shape(Jcar(arglist),th)' "$tmp/sample.c"
grep -Fq "Qmatch_compound(arg1," "$tmp/sample.c"
grep -F "Qmatch_compound(arg3," "$tmp/sample.c" | grep -Fq "{Q_IDX,"
cat > "$tmp/queries" <<'PL'
nl,d(x,x,D),write_canonical(result(D)),nl,fail.
nl,d(7,x,D),write_canonical(result(D)),nl,fail.
nl,d(x+y,x,D),write_canonical(result(D)),nl,fail.
nl,d(y-x,x,D),write_canonical(result(D)),nl,fail.
nl,d(x*x,x,D),write_canonical(result(D)),nl,fail.
nl,d(x/y,x,D),write_canonical(result(D)),nl,fail.
nl,d(^(x,3),x,D),write_canonical(result(D)),nl,fail.
nl,d(-x,x,D),write_canonical(result(D)),nl,fail.
nl,d(exp(log(x)),x,D),write_canonical(result(D)),nl,fail.
nl,d(x*x,x,A*x+x*A),write_canonical(result(A)),nl,fail.
nl,(d(x+y,x,A+A);A=free),write_canonical(result(A)),nl,fail.
nl,top,write(result(ok)),nl,fail.
PL
# Retain the benchmark expressions but collect each derivative.
sed -n -E 's/^(ops8|log10|divide10) :- d\((.*),x,_\)\.$/nl,d(\2,x,D),write_canonical(tree(\1,D)),nl,fail./p' bench/derive.pl >> "$tmp/queries"
echo 'halt.' >> "$tmp/queries"
for ext in pl o; do
    { echo "['$tmp/sample.$ext']."; cat "$tmp/queries"; } | timeout 30 ./qpl -r > "$tmp/log"
    grep '^result(' "$tmp/log" > "$tmp/result"
    diff -u - "$tmp/result" <<'EXPECTED'
result(1)
result(0)
result(+(1,0))
result(-(0,1))
result(+(*(1,x),*(x,1)))
result(/(-(*(1,y),*(x,0)),^(y,2)))
result(*(*(1,3),^(x,2)))
result(-(1))
result(*(exp(log(x)),/(1,x)))
result(1)
result(free)
result(ok)
EXPECTED
    grep '^tree(' "$tmp/log" > "$tmp/$ext.trees"
    [ "$(wc -l < "$tmp/$ext.trees")" -eq 3 ]
done
diff -u "$tmp/pl.trees" "$tmp/o.trees"
echo 'Quick-Prolog derive passed'
