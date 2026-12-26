#!/bin/sh
# A final cut commits the callee but leaves the caller's alternatives intact.
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
ln -s "$root" scbm
export HOME="$tmp" SCBM_HOME="$root"
cat > scope.pl <<'PL'
:- use_module(extlib).
choice(a).
choice(b).
inner(Y) :- choice(Y), !.
outside(X,Y) :- choice(X), inner(Y).
follow(X,Y) :- choice(X), inner(Y), true.
pick(X,Y) :- choice(X), once(choice(Y)).
branch(Y) :- (choice(Y), ! ; Y = c).
branched(X,Y) :- choice(X), branch(Y).
descend([],Y) :- choice(Y), !.
descend([_|Xs],Y) :- descend(Xs,Y).
recursive(X,Y) :- choice(X), descend([1,2],Y).
metacut :- call(!).
via_call(X) :- choice(X), metacut.
PL
"$root/scbm" -r > build.log <<'PL'
use_module(compiler).
compile_file('./scope.pl').
halt.
PL
test -s scope.o || { cat build.log; exit 1; }
cat > expected <<'OUT'
answer(outside,a,a)
answer(outside,b,a)
answer(follow,a,a)
answer(follow,b,a)
answer(pick,a,a)
answer(pick,b,a)
answer(branch,a,a)
answer(branch,b,a)
answer(recursive,a,a)
answer(recursive,b,a)
answer(meta,a)
answer(meta,b)
answer(done)
OUT
status=0
for ext in pl o; do
    timeout 10 "$root/scbm" -r > "$ext.log" <<PL
reconsult('./scope.$ext').
outside(X,Y),write(answer(outside,X,Y)),nl,fail.
follow(X,Y),write(answer(follow,X,Y)),nl,fail.
pick(X,Y),write(answer(pick,X,Y)),nl,fail.
branched(X,Y),write(answer(branch,X,Y)),nl,fail.
recursive(X,Y),write(answer(recursive,X,Y)),nl,fail.
via_call(X),write(answer(meta,X)),nl,fail.
write(answer(done)),nl.
halt.
PL
    sed -n 's/^.*answer(/answer(/p' "$ext.log" > "$ext.out"
    diff -u expected "$ext.out" || { cat "$ext.log"; status=1; }
done
# The two chains fit separately in 64 slots, but not together. Keep
# alternatives on both sides of committed/2 while recycling the first chain.
cat > reclaim.pl <<'PL'
clibrary($-DLISTSIZE=64 -DOBJSIZE=64$).
option(a).
option(b).
chain(0).
chain(N) :- N > 0, M is N-1, chain(M).
committed(X,Y) :- chain(12), option(X), !, chain(12), option(Y).
outer(A,X,Y) :- option(A), committed(X,Y).
PL
"$root/scbm" -r > reclaim.log <<'PL'
use_module(compiler).
compile_file('./reclaim.pl').
halt.
PL
test -s reclaim.o || { cat reclaim.log; exit 1; }
timeout 10 "$root/scbm" -r > answers.log <<'PL'
['./reclaim.o'].
outer(A,X,Y),write(answer(A,X,Y)),nl,fail.
halt.
PL
sed -n 's/^.*answer(/answer(/p' answers.log > actual
cat > expected <<'OUT'
answer(a,a,a)
answer(a,a,b)
answer(b,a,a)
answer(b,a,b)
OUT
diff -u expected actual || { cat answers.log; exit 1; }
exit "$status"
