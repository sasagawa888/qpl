perm([],[]).
perm(Xs,[X|Ys]) :-
    pick(X,Xs,Rest),
    perm(Rest,Ys).

pick(X,[X|Xs],Xs).
pick(X,[Y|Ys],[Y|Zs]) :- pick(X,Ys,Zs).
