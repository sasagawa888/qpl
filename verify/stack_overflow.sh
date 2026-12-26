#!/bin/sh
# Exercise the actual binding limit without exhausting the C stack or variants.
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cp "$root"/*.c "$root"/*.h "$root/makefile" "$tmp/"
cp -R "$root/compat" "$tmp/"
cd "$tmp"
export HOME="$tmp" SCBM_HOME="$tmp"
make -s scbm CFLAGS='-O0 -DSTACKSIZE=32 -fsanitize=bounds -fno-sanitize-recover=bounds'
# Wait for each prompt because error recovery purges buffered input.
timeout 20 python3 - <<'PY'
import subprocess

def prompt(proc):
    data = bytearray()
    while not data.endswith(b'?- '):
        byte = proc.stdout.read(1)
        if not byte:
            raise RuntimeError(data)
        data.extend(byte)
    return bytes(data)

def query(proc, goal):
    proc.stdin.write(goal + b'.\n')
    proc.stdin.flush()
    return prompt(proc)

with subprocess.Popen(['./scbm', '-r'], stdin=subprocess.PIPE,
                      stdout=subprocess.PIPE) as proc:
    try:
        prompt(proc)
        bindings = b','.join(b'X%d=a' % i for i in range(32))
        result = query(proc, bindings + b',write(full),nl,fail')
        assert b'full' in result, result
        for _ in range(2):
            result = query(proc, bindings + b',Y=b,write(unexpected),nl,fail')
            assert result.count(b'Resource error [] "local stack size"') == 1, result
            assert b'unexpected' not in result, result
            result = query(proc, b'X0=ok,write(recovered(X0)),nl,fail')
            assert b'recovered(ok)' in result, result
        proc.communicate(b'halt.\n')
        assert proc.returncode == 0, proc.returncode
    finally:
        if proc.poll() is None:
            proc.kill()
PY
echo 'Binding stack overflow regression passed'
