#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
export QPL_HOME="$PWD"
tmp=$(mktemp -d /tmp/qplXXXXXX)
trap 'rm -rf "$tmp"' EXIT
# Compile the library predicates in isolation, without module renaming.
awk '/^(append|qsort|partition)\(/{keep=1} keep{print} /\.[[:space:]]*$/{keep=0}' library/list.pl > "$tmp/sample.pl"
./qpl -r > "$tmp/build" <<PL
use_module(compiler).
compile_file('$tmp/sample.pl',c).
compile_file('$tmp/sample.pl',o).
halt.
PL
grep -Fq 'Smake_nondet(&&qsort_2,' "$tmp/sample.c"
grep -Fq 'Qmatch_pair(arg1,varPivot,varRest,th)' "$tmp/sample.c"
python3 - "$tmp" <<'PY'
from pathlib import Path
import sys, re
root = Path(sys.argv[1])
bench = Path("bench/qsort.pl").read_text().split("qsort([",1)[1].split("]",1)[0]
numbers = list(map(int, re.findall(r'\d+', bench)))
assert len(numbers) == 50
cases = [[], [1], [1,2,3], [3,2,1], [3,1,2,3,-2,0], [4]*5, numbers]
def term(xs):
    return str(xs).replace(" ", "")
with (root/"queries").open("w") as q, (root/"expected").open("w") as e:
    for xs in cases:
        print(f"nl,qsort({term(xs)},X),write(result(X)),nl,fail.",file=q)
        print(f"result({term(sorted(xs))})",file=e)
PY
cat >> "$tmp/queries" <<'PL'
nl,partition(2,[3,2,1,4],L,R),write(result(L,R)),nl,fail.
nl,qsort([2,3,1],[1,X,3]),write(result(X)),nl,fail.
nl,(qsort([2,3,1],[X,3,2]);X=free),write(result(X)),nl,fail.
halt.
PL
cat >> "$tmp/expected" <<'EXPECTED'
result([2,1],[3,4])
result(2)
result(free)
EXPECTED
for ext in pl o; do
    { echo "['$tmp/sample.$ext']."; cat "$tmp/queries"; } | timeout 30 ./qpl -r > "$tmp/log"
    grep '^result(' "$tmp/log" > "$tmp/result"
    diff -u "$tmp/expected" "$tmp/result"
done
echo 'Quick-Prolog qsort/2 passed'
