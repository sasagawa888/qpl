#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
export QPL_HOME="$PWD"
# The compiler treats the first dot as the file extension.
tmp=$(mktemp -d /tmp/qplXXXXXX)
trap 'rm -rf "$tmp"' EXIT
echo 'foo(X) :- write(X).' > "$tmp/foo.pl"
./qpl -r > "$tmp/build" <<PL
use_module(compiler).
compile_file('$tmp/foo.pl',c).
compile_file('$tmp/foo.pl',o).
halt.
PL
grep -q 'compiling foo/1 det' "$tmp/build"
grep -q 'Qunify_var(' "$tmp/foo.c"
./qpl -r > "$tmp/output" <<PL
['$tmp/foo.o'].
nl,foo(123),nl,foo(abc),nl,X=123,foo(X),nl,foo(-42),nl,foo(f(a)),nl,foo([1,2]),nl,fail.
halt.
PL
printf '%s\n' 123 abc 123 -42 'f(a)' '[1,2]' > "$tmp/expected"
sed -n '/^123$/,/^\[1,2\]$/p' "$tmp/output" > "$tmp/actual"
diff -u "$tmp/expected" "$tmp/actual"
echo 'Quick-Prolog write/1 passed'
