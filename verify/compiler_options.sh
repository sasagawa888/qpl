#!/bin/sh
# Log the actual GCC arguments without requiring optional external libraries.
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
export HOME="$tmp" SCBM_HOME="$root" PATH="$tmp:$PATH"
cat >gcc <<'EOF'
#!/bin/sh
echo "$*" >>gcc.log
EOF
chmod +x gcc
cat >one.pl <<'PL'
clibrary($-DLISTSIZE=64$).
clibrary($-DOBJSIZE=64$).
sample(a).
PL
cat >two.pl <<'PL'
clibrary($-DLISTSIZE=256$).
sample(b).
PL
echo 'sample(c).' >plain.pl
"$root/scbm" -r >build.log <<'PL'
use_module(compiler).
compile_file('./one.pl').
compile_file('./two.pl').
compile_file('./plain.pl').
compile_file('./one.pl',c).
compile_file('./two.pl',c).
halt.
PL
"$root/scbm" -r >>build.log <<'PL'
use_module(compiler).
compile_file('./one.pl',o).
compile_file('./two.pl',p).
halt.
PL
sed 's/.* -o //' gcc.log >actual
cat >expected <<'EOF'
./one.o ./one.c -DLISTSIZE=64 -DOBJSIZE=64
./two.o ./two.c -DLISTSIZE=256
./plain.o ./plain.c
./one.o ./one.c -DLISTSIZE=64 -DOBJSIZE=64
./two.o ./two.c -DLISTSIZE=256
EOF
diff -u expected actual || { cat build.log; exit 1; }
echo 'Compiler options regression passed'
