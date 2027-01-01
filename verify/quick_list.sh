#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
export QPL_HOME="$PWD"
tmp=$(mktemp -d /tmp/qplXXXXXX)
trap 'rm -rf "$tmp"' EXIT
gcc -std=gnu11 -O2 -I. verify/quick_unify.c -o "$tmp/unify"
"$tmp/unify"
cat > "$tmp/lists.pl" <<'PL'
baz(X,Y,Z) :- X = [Y|Z].
bar(X) :- X = [1,2,3].
empty(X) :- X = [].
signed_list(X) :- X = [-2,0].
mixed(X) :- X = [a,[1]].
PL
./qpl -r > "$tmp/build" <<PL
use_module(compiler).
compile_file('$tmp/lists.pl',c).
compile_file('$tmp/lists.pl',o).
halt.
PL
grep -q 'Qmatch_pair(varX,varY,varZ,th)' "$tmp/lists.c"
grep -q 'Qmatch_list(varX,work_area,7,th)' "$tmp/lists.c"
grep -q '{Q_LIS,5}, {Q_INT,3}' "$tmp/lists.c"
for ext in pl o; do
    ./qpl -r > "$tmp/log" <<PL
['$tmp/lists.$ext'].
nl,baz([1,2,3],H,T),write(split(H,T)),nl,fail.
nl,baz(X,1,[2,3]),write(built(X)),nl,fail.
nl,baz(X,Y,Z),Y=f(a),Z=[2],write(shared(X)),nl,fail.
nl,baz([A|B],H,T),H=1,T=2,write(openpair(A,B)),nl,fail.
nl,(baz([1,2],V,[]);V=free),write(undo(V)),nl,fail.
nl,(baz([],A,B);baz(foo,A,B);baz([1|2],V,V)),write(unexpected),nl,fail.
nl,bar(X),write(X),nl,bar([1,Y,3]),write(Y),nl,bar([1,2,3]),empty([]),signed_list([-2,0]),mixed([a,[1]]),write(ok),nl,fail.
nl,(bar(Z),fail;Z=restored),write(Z),nl,fail.
nl,bar([H|T]),write(pair(H,T)),nl,fail.
nl,(bar([A,A,3]);A=free),write(alias(A)),nl,fail.
nl,(bar([B,2,4]);B=free),write(rollback(B)),nl,fail.
nl,bar(C),bar(C),write(reentry(C)),nl,fail.
nl,(bar([1,2,4]);bar([1,2]);bar([1,2,3,4]);bar([1,a,3])),write(unexpected),nl,fail.
halt.
PL
    grep -E '^(split.*|built.*|shared.*|openpair.*|undo.*|\[1,2,3\]|2|ok|restored|pair.*|alias.*|rollback.*|reentry.*|unexpected)$' "$tmp/log" > "$tmp/result"
    printf '%s\n' 'split(1,[2,3])' 'built([1,2,3])' 'shared([f(a),2])' 'openpair(1,2)' 'undo(free)' '[1,2,3]' 2 ok restored 'pair(1,[2,3])' 'alias(free)' 'rollback(free)' 'reentry([1,2,3])' | diff -u - "$tmp/result"
done
echo 'Quick-Prolog list equality passed'
