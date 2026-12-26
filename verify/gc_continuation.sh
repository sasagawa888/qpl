#!/bin/sh
# A GC must retain the caller's remaining goals across sweeps and workers.
set -eu
cd "$(dirname "$0")/.."
export SCBM_HOME="$PWD"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
timeout 30 ./scbm -r >"$tmp/log" <<'PL'
gc(full),gc(full),write(saved(twice)),nl.
mt_create(2).
mt_prove(2,gc(full)),write(saved(worker)),nl.
mt_and([gc(full)]),write(saved(and_goal)),nl.
mt_or([gc(full)]),write(saved(or_goal)),nl.
mt_prove(1,(gc(full),gc(full))),gc(full),write(saved(repeated)),nl.
gc(on).
mt_and([(gc(full),X=a),(Y=b,gc(full))]),write(saved(X,Y)),nl,fail.
gc(off).
mt_close.
gc(full),gc(full),write(saved(closed)),nl.
halt.
PL
sed -n 's/^.*saved(/saved(/p' "$tmp/log" >"$tmp/actual"
cat >"$tmp/expected" <<'OUT'
saved(twice)
saved(worker)
saved(and_goal)
saved(or_goal)
saved(repeated)
saved(a,b)
saved(closed)
OUT
diff -u "$tmp/expected" "$tmp/actual" || { cat "$tmp/log"; exit 1; }
# Both requests in the same two-worker batch should trigger one sweep.
test "$(grep -c 'enter GBC' "$tmp/log")" = 1 || { cat "$tmp/log"; exit 1; }
echo 'GC continuation regression passed'
