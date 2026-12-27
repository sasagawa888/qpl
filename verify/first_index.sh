#!/bin/sh
# Indexed calls select one head, but its body can still have several answers.
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
mkdir library
cp "$root/library/compiler.pl" library/
ln -s "$root" scbm
export HOME="$tmp" SCBM_HOME="$tmp"

cat > probe.pl <<'PL'
pick(1).
pick(2).
route(agaa(a),first).
route(bb(a),b).
route(cc(a),c).
route(dd(a),d).
route(ee(a),e).
route(ff(a),f).
route(gg(a),g).
route(hh(X),X) :- pick(X).
source(bb(a)).
source(hh(_)).
via(X) :- source(T), route(T,X).

% agaa and cafq have the same hash. Keep both in the sequential path.
fallback(agaa(a),1).
fallback(cafq(a),2).
fallback(cc(a),3).
fallback(dd(a),4).
fallback(ee(a),5).
fallback(ff(a),6).
fallback(gg(a),7).
fallback(hh(a),8).

mixed(aa(a),1).
mixed(_,2).
mixed(cc(a),3).
mixed(dd(a),4).
mixed(ee(a),5).
mixed(ff(a),6).
mixed(gg(a),7).
mixed(hh(a),8).
PL
"$root/scbm" -r > compile.log <<'PL'
use_module(compiler).
compile_file('./probe.pl',c).
compile_file('./probe.pl',o).
halt.
PL
test -s probe.o
test "$(grep -c 'Jfirst_key(' probe.c)" -eq 1
cat > queries <<'PL'
findall(Y,route(agaa(a),Y),L),write(first(L)),nl,fail.
findall(Y,route(agaa(b),Y),L),write(mismatch(L)),nl,fail.
findall(Y,route(cafq(a),Y),L),write(collision(L)),nl,fail.
findall(Y,route(unknown(a),Y),L),write(missing(L)),nl,fail.
findall(Y,route(hh(_),Y),L),write(last(L)),nl,fail.
findall(Y,route(_,Y),L),write(ordered(L)),nl,fail.
findall(Y,via(Y),L),write(bound(L)),nl,fail.
findall(Y,fallback(cafq(a),Y),L),write(fallback(L)),nl,fail.
findall(Y,mixed(hh(a),Y),L),write(mixed(L)),nl,fail.
halt.
PL
{ echo "['./probe.o']."; cat queries; } | "$root/scbm" -r > result.log
for expected in 'first([first])' 'mismatch([])' 'collision([])' 'missing([])' \
    'last([1,2])' 'ordered([first,b,c,d,e,f,g,1,2])' 'bound([b,1,2])' \
    'fallback([2])' 'mixed([2,8])'; do
    grep -Fq "$expected" result.log || { cat result.log; exit 1; }
done
