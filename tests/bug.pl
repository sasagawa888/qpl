% Quick-Prolog test

foo(X) :- write(X).

bar(X) :- X = [1,2,3].

baz(X,Y,Z) :- X = [Y|Z].

append([],Y,Y).
append([H|T],Y,[H|R]) :- append(T,Y,R).
