#!/bin/sh
# A unique compound prefix can be skipped, but its suffix remains searchable.
set -eu
cd "$(dirname "$0")/.."
export QPL_HOME="$PWD"
tmp=$(mktemp -d /tmp/qplXXXXXX)
trap 'rm -rf "$tmp"' EXIT
cat > "$tmp/dispatch.pl" <<'PL'
pick(one).
pick(two).
route(agaa(a),first).
route(agaa(a,b),binary).
route(pair(X,X),equal).
route(cc(a),c).
route(dd(a),d).
route(ee(a),e).
route(src(X),X) :- pick(X).
route(stop(a),committed) :- !.
route(_,other).
route(agaa(a),again).
source(agaa(a,b)).
source(unknown(b)).
via(Y) :- source(T),route(T,Y).
PL
./qpl -r > "$tmp/build" <<PL
use_module(compiler).
compile_file('$tmp/dispatch.pl',c).
compile_file('$tmp/dispatch.pl',o).
halt.
PL
grep -Fq 'Qfirst_shape(Jcar(arglist),th)' "$tmp/dispatch.c"
grep -Fq 'default: Sinc_choice(th); goto route_2_8;' "$tmp/dispatch.c"
# cafq and agaa have the same hash. The full head must still be checked.
cat > "$tmp/queries" <<'PL'
nl,findall(Y,route(agaa(a),Y),L),write(result(L)),nl,fail.
nl,findall(Y,route(agaa(a,b),Y),L),write(result(L)),nl,fail.
nl,findall(Y,route(agaa(a,b,c),Y),L),write(result(L)),nl,fail.
nl,findall(Y,route(cafq(a),Y),L),write(result(L)),nl,fail.
nl,findall(Y,route(pair(a,b),Y),L),write(result(L)),nl,fail.
nl,findall(Y,route(src(_),Y),L),write(result(L)),nl,fail.
nl,findall(Y,route(stop(a),Y),L),write(result(L)),nl,fail.
nl,findall(Y,route(_,Y),L),write(result(L)),nl,fail.
nl,findall(Y,via(Y),L),write(result(L)),nl,fail.
nl,route(pair(A,b),other),var(A),write(result(restored)),nl,fail.
nl,route([],other),route(1,other),route(a,other),route([a],other),write(result(scalars)),nl,fail.
halt.
PL
for ext in pl o; do
    { echo "['$tmp/dispatch.$ext']."; cat "$tmp/queries"; } | timeout 30 ./qpl -r > "$tmp/log"
    grep '^result(' "$tmp/log" > "$tmp/result"
    diff -u - "$tmp/result" <<'EXPECTED'
result([first,other,again])
result([binary,other])
result([other])
result([other])
result([other])
result([one,two,other])
result([committed])
result([first,binary,equal,c,d,e,one,two,committed])
result([binary,other,other])
result(restored)
result(scalars)
EXPECTED
done
echo 'Quick-Prolog compound prefix index passed'
