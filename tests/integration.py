#!/usr/bin/env python3
import argparse, pathlib, signal, socket, subprocess, tempfile, time
root = pathlib.Path(__file__).parents[1]
def wait_port(port, timeout=5):
    end=time.time()+timeout
    while time.time()<end:
        try:
            with socket.create_connection(('127.0.0.1', port), .2): return
        except OSError: time.sleep(.03)
    raise RuntimeError('port not ready')
def scenario(root_dir):
    d=root_dir/'scenario'; d.mkdir()
    (d/'client.txt').write_text('Register\nRegister_book Book_A\nLend Book_A\nReturn Book_A\n')
    return d
def run_phase(exe, phase):
    with tempfile.TemporaryDirectory(prefix='library-test-') as tmp:
        td=pathlib.Path(tmp); scen=scenario(td); log=td/f'p{phase}.log'
        proc=subprocess.Popen([str(exe),'--scenario-dir',str(scen),'--log-file',str(log)],cwd=root,text=True,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
        out,err=proc.communicate(timeout=20)
        assert proc.returncode == 0, (phase, proc.returncode, out, err, log.read_text() if log.exists() else '')
        data=log.read_text(); assert 'REQUEST_COMPLETE' in data and 'RESULT' in data and 'STOP' in data
def raw_protocol(exe):
    with tempfile.TemporaryDirectory(prefix='library-server-') as tmp:
        td=pathlib.Path(tmp); ready=td/'ready'; log=td/'server.log'
        proc=subprocess.Popen([str(exe),'--server-only','--ready-file',str(ready),'--log-file',str(log),'--port','0'],cwd=root)
        end=time.time()+10
        while not ready.exists() and time.time()<end: time.sleep(.02)
        assert ready.exists(), 'readiness file missing'
        port=int(ready.read_text().split()[0]); wait_port(port)
        def request(msg):
            with socket.create_connection(('127.0.0.1',port),2) as s:
                payload=(msg+'\n').encode(); s.sendall(payload[:2]); time.sleep(.01); s.sendall(payload[2:])
                return s.recv(128).decode().strip()
        assert request('register_book Wire_Book') == 'success'
        assert request('register_book Wire_Book') == 'failure'
        assert request('register_user wire_user').startswith('success ')
        assert request('bad request') == 'failure'
        proc.send_signal(signal.SIGTERM); assert proc.wait(timeout=10) in (0, 130)
        assert 'REQUEST_COMPLETE' in log.read_text()
def main():
    p=argparse.ArgumentParser(); p.add_argument('--build-dir',default=str(root/'build')); a=p.parse_args()
    for phase in (1,2):
        exe=pathlib.Path(a.build_dir)/f'library_phase{phase}'
        run_phase(exe,phase); print(f'phase {phase} smoke: PASS')
        raw_protocol(exe); print(f'phase {phase} partial TCP + malformed request: PASS')
if __name__=='__main__': main()
