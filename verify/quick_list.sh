#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
export QPL_HOME="$PWD"
tmp=$(mktemp -d /tmp/qplXXXXXX)
trap 'rm -rf "$tmp"' EXIT
gcc -std=gnu11 -O2 -pthread -I. verify/quick_unify.c -o "$tmp/unify"
"$tmp/unify"
cat > "$tmp/lists.pl" <<'PL'
baz(X,Y,Z) :- X = [Y|Z].
bar(X) :- X = [1,2,3].
empty(X) :- X = [].
signed_list(X) :- X = [-2,0].
repeat_int(X) :- X = [1,1,3].
colors(X) :- X = [red,blue,red].
codes(X) :- X = [red,-2,blue,0].
nil_element(X) :- X = [red,[],blue].
numeric_constant(X) :- X = [red,pi].
variable_list(X,Y) :- X = [red,Y,blue].
same_values(X,Y) :- X = [red,Y,Y].
prefix_values(X,Y,T) :- X = [red,Y|T].
linked_values(X,Y) :- X = [Y,blue|Y].
wild_values(X) :- X = [_,red,_].
shapes(X,A,B) :- X = [foo(A),bar(B),A].
shape_tail(X,A,B,T) :- X = [f(A,B)|T].
deep_shapes(X,A) :- X = [red,f(g(A),2),h(A),-1].
mixed(X) :- X = [a,[1]].
matrix(X,A,B,C) :- X = [[A,B],[C,A]].
row([[A,B],[C,A]],A,B,C).
rowtail([[A|T],A|S],A,T,S).
embedded(X,A,T) :- X = [foo(A,[A,2]),[red,A|T]].
ints([1,2,3]).
choice([[a,b],c],first).
choice([[a,d],c],second).
PL
# Exercise more distinct input variables than Q_CAPACITY.
numbers=$(seq -s, 1 33)
variables=$(seq -s, -f 'X%g' 1 33)
echo "many(X) :- X = [$numbers]." >> "$tmp/lists.pl"
./qpl -r > "$tmp/build" <<PL
use_module(compiler).
compile_file('$tmp/lists.pl',c).
compile_file('$tmp/lists.pl',o).
halt.
PL
grep -q 'Qmatch_pair(varX,varY,varZ,th)' "$tmp/lists.c"
grep -Fq 'Qmatch_int_list(varX,values,3,th)' "$tmp/lists.c"
grep -Fq 'static const int32_t values[] = {1,2,3};' "$tmp/lists.c"
grep -Fq 'Junify_nil(varX,th)' "$tmp/lists.c"
grep -Fq 'Qmatch_scalar_list(varX,values,3,th)' "$tmp/lists.c"
grep -Fq 'Qmatch_scalar_list(varX,values,4,th)' "$tmp/lists.c"
grep -Fq '{Q_ATM,NIL}' "$tmp/lists.c"
grep -Fq '[1]={Q_REF,varY},[2]={Q_REF,varY}' "$tmp/lists.c"
grep -Fq 'Qmatch_open_list(varX,values,2,varT,th)' "$tmp/lists.c"
grep -Fq 'Qmatch_open_list(varX,values,2,varY,th)' "$tmp/lists.c"
grep -Fq '[0]={Q_IDX,3},[3]={Q_FUN' "$tmp/lists.c"
grep -Fq '[5]={Q_IDX,7},[7]={Q_FUN' "$tmp/lists.c"
grep -Fq 'Qmatch_open_list(varX,values,1,varT,th)' "$tmp/lists.c"
grep -Fq 'Qmatch_literal_list(arg1,NULL,(const CELL[]){[0]={Q_LIS,2}' "$tmp/lists.c"
grep -Fq 'Qmatch_int_list(arg1,(const int32_t[]){1,2,3},3,th)' "$tmp/lists.c"
test "$(grep -c 'Qmatch_scalar_list(' "$tmp/lists.c")" -eq 11
for ext in pl o; do
    ./qpl -r > "$tmp/log" <<PL
['$tmp/lists.$ext'].
nl,baz([1,2,3],H,T),write(split(H,T)),nl,fail.
nl,baz(X,1,[2,3]),write(built(X)),nl,fail.
nl,baz(X,Y,Z),Y=f(a),Z=[2],write(shared(X)),nl,fail.
nl,baz([A|B],H,T),H=1,T=2,write(openpair(A,B)),nl,fail.
nl,(baz([1,2],V,[]);V=free),write(undo(V)),nl,fail.
nl,(baz([],A,B);baz(foo,A,B);baz([1|2],V,V)),write(unexpected),nl,fail.
nl,bar(X),write(X),nl,bar([1,Y,3]),write(Y),nl,bar([1,2,3]),empty([]),signed_list([-2,0]),mixed([a,[1]]),write(ok),nl,fail.
nl,(bar(Z),fail;Z=restored),write(Z),nl,fail.
nl,bar([H|T]),write(pair(H,T)),nl,fail.
nl,(bar([A,A,3]);A=free),write(alias(A)),nl,fail.
nl,(bar([B,2,4]);B=free),write(rollback(B)),nl,fail.
nl,bar(C),bar(C),write(reentry(C)),nl,fail.
nl,empty(E),empty(E),write(reentry(E)),nl,fail.
nl,repeat_int([R,R|S]),write(shared(R,S)),nl,fail.
nl,bar([1,2,3|End]),write(pair(end,End)),nl,fail.
nl,bar([1|_]),signed_list([I,J]),write(pair(I,J)),nl,fail.
nl,(bar([V|V]);V=free),write(alias(V)),nl,fail.
nl,(bar([B,2,3|bad]);B=free),write(rollback(B)),nl,fail.
nl,many([$variables]),write(pair(X1,X33)),nl,fail.
nl,(many([${variables%,X33},X1]);X1=free),write(rollback(X1)),nl,fail.
nl,colors([C,blue,C]),write(alias(C)),nl,fail.
nl,codes([H|T]),write(pair(H,T)),nl,fail.
nl,codes(L),codes(L),write(reentry(L)),nl,fail.
nl,nil_element([red,E,blue]),write(alias(E)),nl,fail.
nl,variable_list([red,green,blue],Y),write(alias(Y)),nl,fail.
nl,same_values([red,f(A),f(b)],Y),write(shared(A,Y)),nl,fail.
nl,same_values([red|T],Y),Y=[a],write(built(T)),nl,fail.
nl,prefix_values([red,b,c,d],Y,T),write(pair(Y,T)),nl,fail.
nl,prefix_values(X,b,c),write(built(X)),nl,fail.
nl,linked_values([A,blue,b,c],Y),write(shared(A,Y)),nl,fail.
nl,wild_values([a,red,b]),write(alias(wild)),nl,fail.
nl,(same_values([red,f(A),g(b)],Y);Y=free),write(rollback(Y)),nl,fail.
nl,(prefix_values([red,b|bad],Y,[c]);Y=free),write(rollback(Y)),nl,fail.
nl,(same_values([red,a,b],_);linked_values([a,blue|b],_)),write(unexpected),nl,fail.
nl,(colors([C,C,red]);C=free),write(rollback(C)),nl,fail.
nl,(codes([C,-2,blue|bad]);C=free),write(rollback(C)),nl,fail.
nl,(colors([red,blue,0]);codes([red,-2,red,0]);codes([red,blue,blue,0])),write(unexpected),nl,fail.
nl,shapes([foo(a),bar(b),a],A,B),write(pair(A,B)),nl,fail.
nl,shapes([foo(R)|S],c,d),write(shared(R,S)),nl,fail.
nl,shape_tail([f(a,b),c,d],A,B,T),write(split(A,B,T)),nl,fail.
nl,shape_tail(L,a,b,last),write(built(L)),nl,fail.
nl,deep_shapes(L,a),write(built(L)),nl,fail.
nl,deep_shapes([red,F,h(a),-1],A),write(shared(F,A)),nl,fail.
nl,(deep_shapes([red,f(g(V),2),h(b),0],a);V=free),write(rollback(V)),nl,fail.
nl,(shapes([foo(a),bar(b),c],_,_);shapes([foo(a,b),bar(b),a],_,_);deep_shapes([red,f(k(a),2),h(a),-1],_)),write(unexpected),nl,fail.
nl,matrix([[1,B]|T],1,2,3),write(pair(B,T)),nl,fail.
nl,row(X,a,b,c),write(built(X)),nl,fail.
nl,rowtail([[a,b,c],a,d],A,T,S),write(split(A,T,S)),nl,fail.
nl,embedded(X,b,[c]),embedded(X,b,[c]),write(reentry(X)),nl,fail.
nl,embedded([foo(a,[a,2]),[red,a|tail]],V,T),write(pair(V,T)),nl,fail.
nl,ints([1|T]),write(built(T)),nl,fail.
nl,choice([[a,V],c],Which),write(pair(V,Which)),nl,fail.
nl,(row([[a,B],[c,b]],_,_,_);B=free),write(rollback(B)),nl,fail.
nl,(row([[a,b],[c,a]],a,b,d);mixed([a,1]);matrix([[a|b],[c,a]],_,_,_)),write(unexpected),nl,fail.
nl,(empty([1]);empty(0);empty(foo)),write(unexpected),nl,fail.
nl,(bar([1,2,4]);bar([1,2]);bar([1,2,3,4]);bar([1,a,3])),write(unexpected),nl,fail.
halt.
PL
    grep -E '^(split.*|built.*|shared.*|openpair.*|undo.*|\[1,2,3\]|2|ok|restored|pair.*|alias.*|rollback.*|reentry.*|unexpected)$' "$tmp/log" > "$tmp/result"
    printf '%s\n' 'split(1,[2,3])' 'built([1,2,3])' 'shared([f(a),2])' 'openpair(1,2)' 'undo(free)' '[1,2,3]' 2 ok restored 'pair(1,[2,3])' 'alias(free)' 'rollback(free)' 'reentry([1,2,3])' 'reentry([])' \
        'shared(1,[3])' 'pair(end,[])' 'pair(-2,0)' 'alias(free)' 'rollback(free)' \
        'pair(1,33)' 'rollback(free)' 'alias(red)' 'pair(red,[-2,blue,0])' \
        'reentry([red,-2,blue,0])' 'alias([])' 'alias(green)' \
        'shared(b,f(b))' 'built([[a],[a]])' 'pair(b,[c,d])' 'built([red,b|c])' \
        'shared([b,c],[b,c])' 'alias(wild)' 'rollback(free)' 'rollback(free)' \
        'rollback(free)' 'rollback(free)' 'pair(a,b)' 'shared(c,[bar(d),c])' \
        'split(a,b,[c,d])' 'built([f(a,b)|last])' 'built([red,f(g(a),2),h(a),-1])' \
        'shared(f(g(a),2),a)' 'rollback(free)' 'pair(2,[[3,1]])' 'built([[a,b],[c,a]])' \
        'split(a,[b,c],[d])' 'reentry([foo(b,[b,2]),[red,b,c]])' 'pair(a,tail)' 'built([2,3])' \
        'pair(b,first)' 'pair(d,second)' 'rollback(free)' | diff -u - "$tmp/result"
done
echo 'Quick-Prolog list equality passed'
