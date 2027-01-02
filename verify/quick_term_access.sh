#!/bin/sh
# Compare generated compound access with the interpreter, including retries.
set -eu
cd "$(dirname "$0")/.."
export QPL_HOME="$PWD"
tmp=$(mktemp -d /tmp/qplXXXXXX)
trap 'rm -rf "$tmp"' EXIT
cat > "$tmp/access.pl" <<'PL'
pick(I,T,X) :- arg(I,T,X), !.
shape(T,F,N) :- functor(T,F,N), !.
probe(T,X) :- functor(T,F,2), arg(1,T,X), X=F.
probe(_,fallback).
PL
./qpl -r > "$tmp/build" <<PL
use_module(compiler).
compile_file('$tmp/access.pl',c).
compile_file('$tmp/access.pl',o).
halt.
PL
grep -q 'Qread_arg(' "$tmp/access.c"
grep -q 'Qread_functor(' "$tmp/access.c"
for ext in pl o; do
    ./qpl -r > "$tmp/log" <<PL
['$tmp/access.$ext'].
nl,pick(2,f(a,g(b),c),X),write(result(X)),nl,fail.
nl,pick(1,f(A,A),B),B=ok,write(result(A)),nl,fail.
nl,pick(1,f([],b),X),write(result(X)),nl,fail.
nl,pick(0,f(a),_),write(result(zero)),nl,fail.
nl,pick(2,f(a),_),write(result(past)),nl,fail.
nl,pick(1,f(a),b),write(result(mismatch)),nl,fail.
nl,shape(f(a,b),F,N),write(result(F,N)),nl,fail.
nl,shape(T,f,3),T=f(a,b,c),write(result(T)),nl,fail.
nl,shape(a,F,N),write(result(F,N)),nl,fail.
nl,shape([a,b],'.',2),write(result(list)),nl,fail.
nl,probe(f(f,b),X),write(result(X)),nl,fail.
nl,probe(f(a,b),X),write(result(X)),nl,fail.
halt.
PL
    grep '^result(' "$tmp/log" > "$tmp/actual"
    diff -u - "$tmp/actual" <<'EXPECTED'
result(g(b))
result(ok)
result([])
result(f,2)
result(f(a,b,c))
result(a,0)
result(list)
result(f)
result(fallback)
result(fallback)
EXPECTED
done
echo 'Compound argument and functor tests passed'
