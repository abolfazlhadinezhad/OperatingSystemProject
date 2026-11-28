#!/usr/bin/env python3
"""Black-box acceptance, real hierarchy, bounded-capacity and barrier race tests."""
import argparse
import concurrent.futures
import contextlib
import os
from pathlib import Path
import re
import signal
import socket
import subprocess
import tempfile
import threading
import time

ROOT = Path(__file__).resolve().parents[1]

def eventually(predicate, timeout=5):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if predicate(): return
        time.sleep(.01)
    raise AssertionError('condition did not become true before deadline')

def request(port, message, fragmented=False):
    with socket.create_connection(('127.0.0.1', port), 8) as sock:
        sock.settimeout(8)
        payload = (message + '\n').encode()
        if fragmented:
            for part in [payload[:1], payload[1:5], payload[5:]]: sock.sendall(part)
        else: sock.sendall(payload)
        data = b''
        while b'\n' not in data:
            part = sock.recv(128)
            if not part: raise AssertionError('unexpected EOF')
            data += part
        return data.decode().strip()

def descendants(pid):
    result = set()
    for path in Path('/proc').glob('[0-9]*/stat'):
        try:
            stat = path.read_text(); tail = stat[stat.rfind(')')+2:].split()
            if int(tail[1]) == pid: result.add(int(path.parent.name))
        except (OSError, ValueError): pass
    return result

@contextlib.contextmanager
def server(exe, hold=0):
    with tempfile.TemporaryDirectory(prefix='library-acceptance-') as tmp:
        td = Path(tmp); ready = td/'ready'; log = td/'server.log'
        process = subprocess.Popen([str(exe), '--server-only', '--ready-file', str(ready), '--port', '0', '--log-file', str(log), '--test-hold-ms', str(hold)], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        try:
            eventually(ready.exists, 10)
            port, library_pid, creator_pid = map(int, ready.read_text().split())
            yield port, library_pid, creator_pid, log
        finally:
            if process.poll() is None: process.send_signal(signal.SIGTERM)
            try: out, err = process.communicate(timeout=10)
            except subprocess.TimeoutExpired:
                process.kill(); process.communicate(); raise AssertionError('shutdown hung')
            if process.returncode not in (0, 130): raise AssertionError((process.returncode, out, err))
            if 'port' in locals():
                eventually(lambda: not Path(f'/proc/{library_pid}').exists())
                with socket.socket() as sock:
                    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
                    sock.bind(('127.0.0.1', port))

def functional(exe):
    with server(exe) as (port, lib, creator, log):
        checks = 0
        def eq(message, expected):
            nonlocal checks
            actual = request(port, message); assert actual == expected, (message, actual, expected); checks += 1
        u = request(port, 'register_user first').split()[1]
        v = request(port, 'register_user second').split()[1]; assert u != v
        eq('register_user first', 'failure')
        eq('register_book Book', 'success'); eq('register_book Book', 'failure')
        eq(f'lend_book {u} Missing', 'failure')
        eq('lend_book 0 Book', 'failure'); eq('lend_book 999999 Book', 'failure')
        eq(f'lend_book {u} Book', 'success'); eq(f'lend_book {v} Book', 'failure')
        eq(f'return_book {u} Missing', 'failure'); eq('return_book 999999 Book', 'failure')
        eq(f'return_book {v} Book', 'failure'); eq(f'return_book {u} Book', 'success')
        eq(f'return_book {u} Book', 'failure'); eq(f'lend_book {v} Book', 'success')
        for malformed in ['', 'unknown', 'register_user', 'register_user x extra', 'lend_book -1 Book', 'auth 1']:
            eq(malformed, 'failure')
        assert request(port, 'register_book Fragmented', fragmented=True) == 'success'
        with socket.create_connection(('127.0.0.1', port), 2) as sock: sock.sendall(b'incomplete')
        eq('register_book After_Disconnect', 'success')
        with socket.create_connection(('127.0.0.1', port), 2) as sock:
            sock.settimeout(5); sock.sendall(b'x'*1100)
            try: assert sock.recv(16) == b''
            except ConnectionResetError: pass
        with socket.create_connection(('127.0.0.1', port), 2) as sock:
            sock.settimeout(5); assert sock.recv(16) == b''  # idle peer deadline
        eq('register_book After_Timeout', 'success')
        for line in log.read_text().splitlines():
            assert re.match(r'^\[\d{4}-\d\d-\d\d .*\.\d{3}\] \[PHASE[12]\] \[PID=\d+\] \[PPID=\d+\] \[TID=\d+\] \[[A-Z_]+\] ', line), line
    return checks + 6

def race(exe):
    with server(exe) as (port, lib, creator, log):
        count = 12; barrier = threading.Barrier(count)
        def register(i): barrier.wait(); return request(port, f'register_user race_{i}').split()[1]
        with concurrent.futures.ThreadPoolExecutor(count) as pool: ids = list(pool.map(register, range(count)))
        assert len(set(ids)) == count
        assert request(port, 'register_book Race') == 'success'
        barrier = threading.Barrier(count)
        def lend(uid): barrier.wait(); return request(port, f'lend_book {uid} Race')
        with concurrent.futures.ThreadPoolExecutor(count) as pool: results = list(pool.map(lend, ids))
        assert results.count('success') == 1, results
        winner = ids[results.index('success')]
        assert request(port, f'return_book {winner} Race') == 'success'
        assert request(port, f'lend_book {ids[-1]} Race') == 'success'
        assert request(port, f'return_book {ids[-1]} Race') == 'success'
    return 3

def capacity(exe, phase, evidence):
    with server(exe) as (port, lib, creator, log):
        sockets = [socket.create_connection(('127.0.0.1', port), 2) for _ in range(3)]
        try:
            eventually(lambda: 'active=3' in log.read_text())
            children = descendants(lib)
            if phase == 1: assert len(children) == 5, children
            else:
                assert not children
                assert len(list(Path(f'/proc/{lib}/task').iterdir())) == 4
            fourth = socket.create_connection(('127.0.0.1', port), 2); fourth.settimeout(.15)
            sockets.append(fourth); fourth.sendall(b'unknown\n')
            try: fourth.recv(32); raise AssertionError('fourth request bypassed capacity')
            except socket.timeout: pass
            snapshot = '\n'.join(subprocess.check_output(cmd, text=True) for cmd in [['pstree','-p',str(creator)], ['ps','-eLf'], ['ss','-ltnp']])
            # Keep only application-owned ps/socket rows plus pstree; exclude unrelated processes.
            snapshot = '\n'.join(line for line in snapshot.splitlines() if 'library_phase' in line or line.startswith('State'))
            snapshot = snapshot.replace(str(ROOT), '$PROJECT')
            snapshot = re.sub(r'/tmp/library-acceptance-[^/\s]+', '<temporary-run>', snapshot)
            snapshot = re.sub(r'^\S+(\s+\d+\s+\d+\s+\d+\s)', r'user\1', snapshot, flags=re.MULTILINE)
            snapshot = '\n'.join(line.rstrip() for line in snapshot.splitlines()) + '\n'
            evidence.mkdir(parents=True, exist_ok=True); (evidence/f'phase{phase}-hierarchy.txt').write_text(snapshot)
            for sock in sockets[:3]: sock.sendall(b'unknown\n'); sock.settimeout(5); assert sock.recv(32).strip() == b'failure'
            fourth.settimeout(5); assert fourth.recv(32).strip() == b'failure'
        finally:
            for sock in sockets: sock.close()
        eventually(lambda: log.read_text().count('REQUEST_COMPLETE') == 4)
        values = [int(x) for x in re.findall(r'HANDLER_START .*active=(\d+)', log.read_text())]
        assert max(values) == 3 and all(x <= 3 for x in values)
        if phase == 1: eventually(lambda: len(descendants(lib)) == 2)
    return 4

def client_files(exe, phase):
    with tempfile.TemporaryDirectory(prefix='library-files-') as tmp:
        td=Path(tmp); scen=td/'s'; scen.mkdir(); log=td/'log'
        (scen/'alice.txt').write_bytes(b'\r\n# comment\r\nRegister\r\nRegister_book File_Book\r\nLend File_Book\r\nSleep 0.15\r\nReturn File_Book\r\n')
        start=time.monotonic()
        result=subprocess.run([str(exe),'--scenario-dir',str(scen),'--port','0','--log-file',str(log)],capture_output=True,text=True,timeout=10)
        assert result.returncode == 0, result.stdout+result.stderr
        assert time.monotonic()-start >= .15
        assert 'Total requests: 4' in result.stdout and 'Successful requests: 4' in result.stdout
        (scen/'alice.txt').write_text('Lend File_Book\nSleep -1\nSleep nan\nSleep inf\nSleep no\nSleep\nFoo\nLend\nRegister_book\n')
        result=subprocess.run([str(exe),'--scenario-dir',str(scen),'--port','0','--log-file',str(log)],capture_output=True,text=True,timeout=10)
        assert result.returncode != 0 and log.read_text().count('[CLIENT] ERROR') == 8
        assert 'response=failure' in log.read_text()
        for i in range(3): (scen/f'client_{i}.txt').write_text('Register\nSleep 5\n')
        (scen/'alice.txt').unlink()
        proc=subprocess.Popen([str(exe),'--scenario-dir',str(scen),'--port','0','--log-file',str(log)],stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True)
        owned=set()
        try:
            eventually(lambda: log.exists() and log.read_text().count('[CLIENT] START') == 3)
            direct=descendants(proc.pid); assert len(direct) == (4 if phase == 1 else 2), direct
            owned.update(direct)
            for pid in direct: owned.update(descendants(pid))
            if phase == 2:
                clients=[pid for pid in direct if len(list(Path(f'/proc/{pid}/task').iterdir())) == 4]
                assert len(clients) == 2  # three server workers / three client threads, each plus main
        finally:
            proc.send_signal(signal.SIGTERM); proc.communicate(timeout=10)
        eventually(lambda: all(not Path(f'/proc/{pid}').exists() for pid in owned))
    return 5

def main():
    parser=argparse.ArgumentParser(); parser.add_argument('--build-dir',default=str(ROOT/'build')); parser.add_argument('--evidence-dir'); args=parser.parse_args()
    count=0
    for phase in [1,2]:
        exe=(Path(args.build_dir)/f'library_phase{phase}').resolve()
        evidence=Path(args.evidence_dir) if args.evidence_dir else Path(args.build_dir)/'evidence'
        for name, fn in [('functional T01-T16,T20-T24',lambda: functional(exe)), ('barrier-driven registration/lend race',lambda: race(exe)), ('capacity + actual hierarchy',lambda: capacity(exe,phase,evidence)), ('files T17-T19 + signals + client hierarchy',lambda: client_files(exe,phase))]:
            n=fn(); count+=n; print(f'PASS Phase {phase}: {name} ({n} assertions)',flush=True)
    print(f'ACCEPTANCE PASS: {count} grouped assertions; 2 phases; 0 failures')
if __name__=='__main__': main()
