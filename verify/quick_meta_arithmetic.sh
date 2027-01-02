#!/bin/sh
# Compare generated tests, arithmetic and meta calls with interpreted answers.
set -eu
cd "$(dirname "$0")/.."
export QPL_HOME="$PWD"
tmp=$(mktemp -d /tmp/qplXXXXXX)
trap 'rm -rf "$tmp"' EXIT
cat > "$tmp/probe.pl" <<'PL'
class(X,yes) :- atomic(X), !.
class(_,no).
calc(X,Y,A,B,C) :- A is X+Y, B is X-Y, C is X*Y, !.
calc(_,_,_,_,_) :- fail.
item(a).
item(b).
pair(f(X,X),X).
pair(f(a,b),different).
invoke(G) :- call(G).
nested(X,Y) :- invoke((item(X),pair(f(X,X),Y))).
retry(X,Y) :- invoke(((X=a;X=b),pair(f(X,b),Y))).
PL
./qpl -r > "$tmp/build" <<PL
use_module(compiler).
compile_file('$tmp/probe.pl',c).
compile_file('$tmp/probe.pl',o).
halt.
PL
grep -q 'Qatomic(' "$tmp/probe.c"
grep -q 'Qis_binary(.*Jplus)' "$tmp/probe.c"
grep -q 'Qis_binary(.*Jminus)' "$tmp/probe.c"
grep -q 'Qis_binary(.*Jmult)' "$tmp/probe.c"
grep -q 'callpred = Qfollow_binding' "$tmp/probe.c"
for ext in pl o; do
    ./qpl -r > "$tmp/log" <<PL
['$tmp/probe.$ext'].
nl,class([],A),class(foo,B),class(f(1),C),class([a],D),class(X,E),write(ans(A,B,C,D,E)),nl,fail.
nl,class(-2,A),class(1.5,B),class(1234567890123,C),write(ans(A,B,C)),nl,fail.
nl,calc(3,5,A,B,C),write(ans(A,B,C)),nl,fail.
nl,calc(50000,50000,A,B,C),write(ans(A,B,C)),nl,fail.
nl,calc(2+3,4,A,B,C),write(ans(A,B,C)),nl,fail.
nl,calc(2,3,9,_,_),write(ans(mismatch)),nl,fail.
nl,nested(X,Y),write(ans(X,Y)),nl,fail.
nl,retry(X,Y),write(ans(X,Y)),nl,fail.
halt.
PL
    grep '^ans(' "$tmp/log" > "$tmp/actual"
    diff -u - "$tmp/actual" <<'EXPECTED'
ans(yes,yes,no,no,no)
ans(yes,yes,yes)
ans(8,-2,15)
ans(100000,0,2500000000)
ans(9,1,20)
ans(a,a)
ans(b,b)
ans(a,different)
ans(b,b)
EXPECTED
done
echo 'Meta call and arithmetic tests passed'
