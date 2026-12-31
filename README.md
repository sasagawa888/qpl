# Quick-Prolog　A small Prolog implementation

license is modified BSD.

![qpl](qpl.png)

## Goals of Quick-Prolog

The goal of Quick-Prolog is to implement a fast and simple Prolog system by retaining the SCBM compilation mechanism while redesigning its data structures to better suit Prolog.

Based on SCBM-Prolog, Quick-Prolog aims to achieve this goal by optimizing the generated code.

SCBM (Sasagawa Continuation Backtracking Model) is a new computational model for Prolog, based on an approach fundamentally different from the Warren Abstract Machine (WAM).

By returning to the original principles of SLD resolution, SCBM aims to combine logical clarity with practical execution performance.

SCBM is also more than just a computational model. It is an attempt to reconsider and simplify the Prolog language specification itself.

One of its primary goals is to establish a Prolog language specification that is **easy to understand and implement, even for amateur programmers and hobbyists**.

The language design is based on DEC-10 Prolog and ARITY/PROLOG, while deliberately simplifying or excluding features that rely too heavily on procedural control. The emphasis is on preserving the simplicity and elegance of logic programming.

Features that introduce excessive implementation complexity are also subject to reasonable restrictions. For example, constructs such as disjunction are supported with limitations on nesting depth, rather than allowing arbitrarily complex nested expressions.

At the same time, SCBM selectively incorporates useful features from modern ISO Prolog.

The goal of SCBM is not simply to reproduce existing Prolog implementations.

**It is to create a modern, simple Prolog that is easy to build, easy to understand, and capable of delivering practical performance.**

Another important objective of this project is to offer a new approach for students, hobbyists, and anyone interested in understanding the fundamental principles of Prolog and building their own Prolog implementation.

## Installation
From the Quick-Prolog source directory, run

```sh
sudo apt install libncurses-dev
make
make prolog  # optional
sudo make install
```

To run directly from the source tree, use `QPL_HOME="$PWD" ./qpl`.
For a custom installation prefix, pass the same `PREFIX` to both build and install.

# Supported OS:

- Raspberry Pi OS
- Ubuntu
- Linux Mint

- Use of other operating systems is at your own discretion.
Unsupported Operating Systems
Operating systems other than the officially supported ones (Raspberry Pi OS, Ubuntu, Mint) are not officially supported, as I do not have the hardware or sufficient experience to properly test them.
If you wish to run this project on an unsupported OS, please feel free to adapt the code on your own.
If your modifications are successful, we encourage you to publish a branch so that others can benefit from your work.


## File Path Resolution in Quick-Prolog

When loading files, Quick-Prolog automatically resolves file paths based on the following rules:

1. Absolute paths and paths beginning with `./` or `../` are used directly.
2. Other paths are relative to `QPL_HOME`. The default is `$HOME/qpl` if available, otherwise the installed data directory (normally `/usr/local/share/qpl`).
3. Quick-Prolog appends `.pl` if the file name contains no dot.

## Uninstall
On Linux type "sudo make uninstall" on terminal.


# invoke
To invoke qpl, enter command from terminal

```
qpl

-c option is for start up file.

e.g.
qpl -c init.pl

-r option is for Not editable REPL mode.
Default, REPL is editable.
```

SCBM uses double quotes for strings by default (e.g. `"abc"`). Use `-a` to enable ARITY/PROLOG string syntax.

Other options

```
$ qpl -h
List of options:
-a          -- use ARITY/PROLOG string syntax (default: "abc").
-c filename -- NPL starts after reading the file.
-f          -- NPL treats undefined errors as fail.
-h          -- display help.
-l          -- display Lisp like S.
-m N        -- allocate N million cells (10 to 60, default 30).
-n          -- NPL runs with network mode.
-r          -- NPL does not use editable REPL.
-s filename -- NPL runs file with script mode.
-v          -- dislplay version number.
```

SCBM defaults to 30 million cells. On memory-constrained systems such as
a Raspberry Pi, try `qpl -m 10` for small workloads. For the Boyer benchmark,
run `./qpl -m 60 -c bench/boyer.pl` from the repository root and enter `top.`.
See the [memory settings](document/MANUAL.md#cell-allocation) and
[benchmark results](document/BENCH.md).

## Goal
Quick-Prolog aims to enjoy the experience of DEC10-Prolog from the 1980s.

## Video 
[N-Prolog in 1 minute Tutorials](https://www.youtube.com/watch?v=w51nbR98cA8&list=PLZJFIgVbFOoJoQR0JjDsMcqpR_qiQ7cIU)

## Libraries

Load [stdlib](document/SUPERSET.md#standard-library) for common predicates such as
`length/2` and `append/3`. Load [extlib](document/SUPERSET.md#extension-library)
for `maplist/2`, `maplist/3`, `forall/2` and other extensions.
Each library works independently. See [Modules](document/MODULE.md) for migration examples.

## example
```prolog
?- use_module(stdlib).
yes
?- length([1,2,3],X).
X = 3
yes


?- X is 2^1000.
X = 107150860718626732094842504906000181056140481170553360744375038837035105112493612249319837881569585812
7594672917553146825187145285692314043598457757469857480393456777482423098542107460506237114187795418215304
6474983581941267398767559165543946077062914571196477686542167660429831652624386837205668069376
yes

?- append(X,Y,[1,2,3]).
X = []
Y = [1,2,3];
X = [1]
Y = [2,3];
X = [1,2]
Y = [3];
X = [1,2,3]
Y = [];
no
?- 
?- ['tests/queens.pl'].
yes
?- test.
....
[9,7,2,4,1,8,5,3,6]
[9,7,3,8,2,5,1,6,4]
[9,7,4,2,8,6,1,3,5]
no
?- 



?- halt.
- good bye -

```

# Editable REPL
key-bindings are as follows:

- → move right
- ← move left 
- ↑ recall history older
- ↓ recall history newer
- return insert end of line
- back-space  backspace
- Esc Tab completion

# unicode
You can use unicode.

```

動物(人間).
人間(ジョー).

動物(X) :- 人間(X).

?- ['tests/animal.pl'].
yes
?- 動物(ジョー).
yes
?- 動物(X).
X = 人間 .
yes

```