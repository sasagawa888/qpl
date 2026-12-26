#!/bin/sh
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
cp "$root"/*.c "$root"/*.h "$root/makefile" .
cp -R "$root/compat" .
export HOME="$tmp" SCBM_HOME="$tmp"
make -s scbm CFLAGS='-O0 -fsanitize=bounds -fno-sanitize-recover=bounds'
# More bindings than THREADSIZE, with and without a worker pool.
cat > gc.pl <<'PL'
probe(A,B,C,D,E,F,G,H,I,J,K,L) :- gc(full),write(result(A,L)),nl.
PL
timeout 15 ./scbm -r -c ./gc.pl >gc.log <<'PL'
probe(a,b,c,d,e,f,g,h,i,j,k,l).
mt_create(1).
probe(a,b,c,d,e,f,g,h,i,j,k,l).
mt_prove(1,probe(a,b,c,d,e,f,g,h,i,j,k,l)).
mt_close.
halt.
PL
test "$(grep -c 'result(a,l)' gc.log)" = 3 || { cat gc.log; exit 1; }
# Exercise the editable REPL at column zero on a real terminal interface.
timeout 20 python3 - <<'PY'
import fcntl, os, pty, struct, subprocess, termios

def read_until(fd, marker):
    data = bytearray()
    while marker not in data:
        data.extend(os.read(fd, 4096))
    return data

for char in ('é', 'あ', '𠮷'):
    master, slave = pty.openpty()
    fcntl.ioctl(slave, termios.TIOCSWINSZ, struct.pack('HHHH', 24, 80, 0, 0))
    proc = subprocess.Popen(['./scbm'], stdin=slave, stdout=slave, stderr=slave)
    os.close(slave)
    try:
        read_until(master, b'?- ')
        os.write(master, (char + '.\n').encode())
        output = read_until(master, b'?- ')
        assert char.encode() in output and b'runtime error' not in output, output
        os.write(master, b'halt.\n')
        assert proc.wait(timeout=3) == 0
    finally:
        if proc.poll() is None:
            proc.kill()
            proc.wait()
        os.close(master)
PY
echo 'GC and editable input bounds regression passed'
