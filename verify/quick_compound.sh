#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
export QPL_HOME="$PWD"
tmp=$(mktemp -d /tmp/qplXXXXXX)
trap 'rm -rf "$tmp"' EXIT
cat > "$tmp/sample.pl" <<'PL'
shape(foo(bar(X),b),X).
build(T,X) :- T = foo(bar(X),b).
twice(node(f(X),g(X,2),[X]),X).
PL
./qpl -r > "$tmp/build" <<PL
use_module(compiler).
compile_file('$tmp/sample.pl',c).
compile_file('$tmp/sample.pl',o).
halt.
PL
grep -Fq 'Qmatch_compound(arg1,' "$tmp/sample.c"
grep -Fq 'Qmatch_compound(varT,' "$tmp/sample.c"
grep -Fq '[1]={Q_IDX,3}' "$tmp/sample.c"
grep -Fq '[2]={Q_IDX,6}' "$tmp/sample.c"
for ext in pl o; do
    timeout 30 ./qpl -r > "$tmp/log" <<PL
['$tmp/sample.$ext'].
nl,shape(foo(bar(a),b),X),write(result(X)),nl,fail.
nl,shape(T,1),write(result(T)),nl,fail.
nl,build(T,2),write(result(T)),nl,fail.
nl,build(foo(Y,b),3),write(result(Y)),nl,fail.
nl,shape(_,4),write(result(anonymous)),nl,fail.
nl,(shape(a,X);shape(-1,X);shape(1.5,X);build(foo(a,b),X)),write(result(unexpected)),nl,fail.
nl,twice(T,X),X=a,write(result(T)),nl,fail.
nl,twice(node(f(Y),g(a,2),[a]),X),write(result(Y,X)),nl,fail.
nl,(twice(node(f(Y),g(a,3),[a]),X);Y=free),write(result(Y)),nl,fail.
nl,(shape(foo(bar(A),c),X);A=restored),write(result(A)),nl,fail.
nl,(shape(foo(bar(a)),X);shape(foo(bar(a),b,c),X);shape(foo(baz(a),b),X);shape([foo,a,b],X);shape(1,X)),write(result(unexpected)),nl,fail.
halt.
PL
    grep '^result(' "$tmp/log" > "$tmp/result"
    diff -u - "$tmp/result" <<'EXPECTED'
result(a)
result(foo(bar(1),b))
result(foo(bar(2),b))
result(bar(3))
result(anonymous)
result(node(f(a),g(a,2),[a]))
result(a,a)
result(free)
result(restored)
EXPECTED
done
echo 'Quick-Prolog compound passed'
