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
grep -Fq 'Smake_nondet(&&nrev_2,' "$tmp/sample.c"
sed -n '/^nrev_2_1:$/,/^nrev_2_2:$/p' "$tmp/sample.c" > "$tmp/recursive"
for pattern in 'Qmatch_pair(arg1,varH,varT,th)' 'goto nrev_2;' 'goto append_3;'; do
    grep -Fq "$pattern" "$tmp/recursive"
done
for ext in pl o; do
    ./qpl -r > "$tmp/log" <<PL
['$tmp/sample.$ext'].
nl,nrev([],X),write(result(X)),nl,fail.
nl,nrev([a],X),write(result(X)),nl,fail.
nl,nrev([a,b,c],X),write(result(X)),nl,fail.
nl,nrev([A,B],[a,b]),write(result(A,B)),nl,fail.
nl,nrev([a,[b,c],d],X),write(result(X)),nl,fail.
nl,nrev([a,b,c],X),nrev(X,Y),write(result(Y)),nl,fail.
nl,(nrev([A,A],[a,b]);A=free),write(result(A)),nl,fail.
nl,(nrev([a,b],X),fail;X=restored),write(result(X)),nl,fail.
halt.
PL
    grep '^result(' "$tmp/log" > "$tmp/result"
    diff -u - "$tmp/result" <<'EXPECTED'
result([])
result([a])
result([c,b,a])
result(b,a)
result([d,[b,c],a])
result([a,b,c])
result(free)
result(restored)
EXPECTED
done
echo 'Quick-Prolog nrev/2 passed'

# Exercise the actual test/0 -> top/0 -> nreverse/0 -> nreverse/2 path.
# Trace the first attempt at every CELL goal and reject legacy clause entry.
cp bench/nreverse.pl "$tmp/bench.pl"
./qpl -r > "$tmp/build" <<PL
use_module(compiler).
compile_file('$tmp/bench.pl',c).
halt.
PL
sed '
/^static int qrule_nreverse_2(QGoal \*goal,/a if (clause == 0) fputc(82,stderr);
 /^static int qrule_concatenate_3(QGoal \*goal,/a if (clause == 0) fputc(67,stderr);
 /^nreverse_2_[01]:$/a __builtin_trap();
 /^concatenate_3_[01]:$/a __builtin_trap();
' "$tmp/bench.c" > "$tmp/traced.c"
gcc -O2 -w -shared -fPIC -I. -o "$tmp/traced.o" "$tmp/traced.c"
./qpl -r -m 60 > "$tmp/log" 2> "$tmp/trace" <<PL
['$tmp/traced.o'].
measure(test).
halt.
PL
# Each reversal of 30 items uses 31 reversal and 1+...+30 join goals.
test "$(tr -cd R < "$tmp/trace" | wc -c)" -eq 31000
test "$(tr -cd C < "$tmp/trace" | wc -c)" -eq 465000
echo 'Compiled nreverse benchmark CELL dispatch passed'
