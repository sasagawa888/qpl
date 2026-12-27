#!/bin/sh
# A clean first predicate must not hide warnings in later predicates.
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
mkdir library
cp "$root/library/compiler.pl" library/
cp "$root/library/checker.pl" .
ln -s "$root" scbm
export HOME="$tmp" SCBM_HOME="$tmp"

cat > sample.pl <<'PL'
ok(a).
ok(b).
foo(X,Y) :- write(1,2,X).
bar(Z) :- write(Z).
PL
cat > probe.pl <<'PL'
names(X) :- n_reconsult_predicate(X).
via(X) :- call(n_reconsult_predicate(X)).
either(X) :- (n_reconsult_predicate(X); X=end).
first(X) :- n_reconsult_predicate(X), !.
pair(X,Y) :- n_reconsult_predicate(X), n_reconsult_predicate(Y).
ind(X) :- current_predicate(X).
PL
for file in checker probe; do
    "$root/scbm" -r > compile.log <<PL
use_module(compiler).
compile_file('./$file.pl',c).
compile_file('./$file.pl',o).
halt.
PL
    test -s "$file.o" || { cat compile.log; exit 1; }
done

for ext in pl o; do
    "$root/scbm" -r > "$ext.log" <<PL
['./checker.$ext'].
check_file('./sample.pl').
write(full_mode),nl.
check_file('./sample.pl',full).
halt.
PL
    awk '/full_mode/ {full=1} /detect / {
        sub(/^.*detect /,"detect ")
        print
        if (full) detailed++; else basic++
    } END {exit (basic != 2 || detailed != 4)}' "$ext.log" > "$ext.warnings"
done
diff -u pl.warnings o.warnings

"$root/scbm" -r > result <<'PL'
['./probe.o'].
reconsult('./sample.pl').
findall(X,names(X),L),write(names(L)),nl,fail.
findall(X,via(X),L),write(via(L)),nl,fail.
findall(X,either(X),L),write(either(L)),nl,fail.
findall(X,first(X),L),write(first(L)),nl,fail.
findall(X,pair(X,bar),L),write(retry(L)),nl,fail.
findall(P,ind(P/A),L),write(ind(L)),nl,fail.
findall(A,ind(foo/A),L),write(arity(L)),nl,fail.
findall(X,pair(X,missing),L),write(empty(L)),nl,fail.
halt.
PL
for item in 'names([ok,foo,bar])' 'via([ok,foo,bar])' 'either([ok,foo,bar,end])' \
    'first([ok])' 'retry([ok,foo,bar])' 'ind([ok,foo,bar])' 'arity([2])' 'empty([])'; do
    grep -Fq "$item" result || { cat result; exit 1; }
done
