#!/bin/sh
# Run with the runtime fallback disabled so a missed CELL entry fails the test.
set -eu
cd "$(dirname "$0")/.."
export QPL_HOME="$PWD"
tmp=$(mktemp -d /tmp/qplXXXXXX)
trap 'rm -rf "$tmp"' EXIT
cat > "$tmp/relations.pl" <<'PL'
join([],B,B).
join([A|As],B,[A|Cs]) :- join(As,B,Cs).
rev([],[]).
rev([A|As],B) :- rev(As,C),join(C,[A],B).
backwards([A|As],B,[A|Cs]) :- backwards(As,B,Cs).
backwards([],B,B).
backrev([A|As],B) :- backrev(As,C),backwards(C,[A],B).
backrev([],[]).
fold([],B,B).
fold([A|As],B,C) :- fold(As,[A|B],C).
different([],B,B).
different([A|As],B,[B|Cs]) :- different(As,B,Cs).
PL
./qpl -r > "$tmp/build" <<PL
use_module(compiler).
compile_file('$tmp/relations.pl',c).
halt.
PL
test "$(grep -c 'Qstart(&cells, Q_JOIN' "$tmp/relations.c")" = 2
test "$(grep -c 'Qstart(&cells, Q_REVERSE' "$tmp/relations.c")" = 2
test "$(grep -c 'Qstart(&cells, Q_LINEAR' "$tmp/relations.c")" = 1
sed -n '/^static int qrule_.*QGoal \*goal,/,/^}/p' "$tmp/relations.c" > "$tmp/rules"
grep -q 'next\[1\].rule = qrule_join_3;' "$tmp/rules"
grep -Fq 'Qunify_nil(goal->arg[0],th)' "$tmp/rules"
grep -Fq 'Qunify_var(goal->arg[1],' "$tmp/rules"
grep -Fq 'Qunify_pair(goal->arg[0],Qcons_cell(' "$tmp/rules"
if grep -Eq 'Qunify_gen|Junify|Jmakevariant|Jwlistcons|Jcar|Jcdr|Qmatch_pair' "$tmp/rules"; then exit 1; fi
sed 's/return(user_scbm(.*th,NULL));/return NO;/' "$tmp/relations.c" > "$tmp/only.c"
if grep -q 'th,NULL));' "$tmp/only.c"; then exit 1; fi
gcc -O2 -w -shared -fPIC -I. -o "$tmp/only.o" "$tmp/only.c"
./qpl -r > "$tmp/log" <<PL
['$tmp/only.o'].
nl,join(X,Y,[a,b]),rev(Y,R),write(result(X,R)),nl,fail.
nl,backwards(X,Y,[a,b]),write(result(X,Y)),nl,fail.
nl,backrev([1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30],R),write(result(R)),nl,fail.
nl,backrev([1,2,3],_),write(result(anonymous)),nl,fail.
nl,fold([a,b,c],[d],R),write(result(R)),nl,fail.
nl,join([A],[A],R),A=3,write(result(R)),nl,fail.
nl,join(X,Y,[a,b,c]),write(result(X,Y)),nl,fail.
nl,join([A|As],[c],[a,b,c]),write(result(A,As)),nl,fail.
nl,join([A,A],[],[a,b]),write(result(unexpected)),nl,fail.
nl,join([A,A],[],Z),A=7,write(result(Z)),nl,fail.
nl,join(X,Y,[a,b]),X=[a],write(result(Y)),nl,fail.
nl,rev([[X],2,a],R),X=b,write(result(R)),nl,fail.
nl,rev([X,Y,Z],[1,2,3]),write(result(X,Y,Z)),nl,fail.
nl,(rev([X,X],[a,b]);X=free),write(result(X)),nl,fail.
mt_create(2).
nl,mt_and([rev([1,2,3],X),rev([a,b,c],Y)]),write(result(X,Y)),nl.
mt_close.
halt.
PL
grep '^result(' "$tmp/log" > "$tmp/result"
diff -u - "$tmp/result" <<'EXPECTED'
result([],[b,a])
result([a],[b])
result([a,b],[])
result([a,b],[])
result([a],[b])
result([],[a,b])
result([30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1])
result(anonymous)
result([c,b,a,d])
result([3,3])
result([],[a,b,c])
result([a],[b,c])
result([a,b],[c])
result([a,b,c],[])
result(a,[b])
result([7,7])
result([b])
result([a,2,[b]])
result(3,2,1)
result(free)
result([3,2,1],[c,b,a])
EXPECTED
echo 'SCBM CELL calls passed'

# Leave space for one small reversal. Failed import and reservation must
# both restore the saved positions before the next CELL call.
gcc -O2 -w -shared -fPIC -DQ_WORKSIZE=22 -I. -o "$tmp/tiny.o" "$tmp/only.c"
./qpl -r > "$tmp/tiny.log" <<PL
['$tmp/tiny.o'].
nl,(rev([a,b,c,d,e,f,g,h,i,j,k,l],_);rev([a,b],_);rev([a],R)),write(result(R)),nl,fail.
halt.
PL
test "$(grep '^result(' "$tmp/tiny.log")" = 'result([a])'

# A conventional SCBM caller needs its own choice and continuation after
# returning from a CELL proof. Open first arguments can have several answers.
cat >> "$tmp/relations.pl" <<'PL'
wrap(X,Y) :- rev(X,R),join(R,[d],Y).
wrap(_,alt).
split(X,Y) :- join(X,Y,[a,b,c]).
retry(X) :- rev([X,b],[b,a]),fail.
retry(free).
pick(a).
pick(b).
outer(X,R) :- pick(X),rev([X,2],R).
mixed(X,Y) :- (rev([a,b],X);rev([c,d],X)),join(X,[e],Y).
PL
./qpl -r > "$tmp/build" <<PL
use_module(compiler).
compile_file('$tmp/relations.pl',c).
compile_file('$tmp/relations.pl',o).
halt.
PL
for ext in pl o; do
    ./qpl -r > "$tmp/log" <<PL
['$tmp/relations.$ext'].
nl,wrap([a,b,c],R),write(result(R)),nl,fail.
nl,wrap([f(a),b],R),write(result(R)),nl,fail.
nl,split(X,Y),write(result(X,Y)),nl,fail.
nl,retry(X),write(result(X)),nl,fail.
nl,outer(X,R),write(result(X,R)),nl,fail.
nl,mixed(X,Y),write(result(X,Y)),nl,fail.
halt.
PL
    grep '^result' "$tmp/log" > "$tmp/$ext.results"
done
test "$(wc -l < "$tmp/pl.results")" -eq 13
diff -u "$tmp/pl.results" "$tmp/o.results"
echo 'Mixed SCBM and CELL continuation tests passed'
