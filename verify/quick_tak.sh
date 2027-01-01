#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
export QPL_HOME="$PWD"
tmp=$(mktemp -d /tmp/qplXXXXXX)
trap 'rm -rf "$tmp"' EXIT
# Exercise the arithmetic and recursion without the SoX audio calls.
sed '/use_module(sox)/d; /sox_play/d' tests/tak.pl > "$tmp/sample.pl"
./qpl -r > "$tmp/build" <<PL
use_module(compiler).
compile_file('$tmp/sample.pl',c).
compile_file('$tmp/sample.pl',o).
halt.
PL
grep -Fq 'Smake_nondet(&&tak_4,' "$tmp/sample.c"
cat > "$tmp/queries" <<'PL'
nl,tak(1,2,9,X),write(result(X)),nl,fail.
nl,tak(2,2,-1,X),write(result(X)),nl,fail.
nl,tak(3,2,1,X),write(result(X)),nl,fail.
nl,tak(6,4,2,X),write(result(X)),nl,fail.
nl,tak(9,6,3,X),write(result(X)),nl,fail.
nl,tak(12,8,4,X),write(result(X)),nl,fail.
nl,(tak(3,2,1,X),fail;X=free),write(result(X)),nl,fail.
halt.
PL
printf 'result(%s)\n' 9 -1 2 3 6 5 free > "$tmp/expected"
status=0
for ext in pl o; do
    { echo "['$tmp/sample.$ext']."; cat "$tmp/queries"; } | timeout 30 ./qpl -r > "$tmp/log"
    grep '^result(' "$tmp/log" > "$tmp/result"
    diff -u "$tmp/expected" "$tmp/result"
    if [ "${1:-}" = --large ]; then
        for args in 12,6,0 18,12,6; do
            echo "$ext tak($args,X)"
            timeout 30 ./qpl -r <<PL > "$tmp/log"
['$tmp/sample.$ext'].
nl,tak($args,X),write(result(X)),nl.
halt.
PL
            case "$args" in
                12,6,0) expected=1 ;;
                18,12,6) expected=7 ;;
            esac
            grep -Fx "result($expected)" "$tmp/log" || { cat "$tmp/log"; status=1; }
        done
    fi
done
[ "$status" = 0 ] || exit 1
echo 'Quick-Prolog tak/4 passed'
