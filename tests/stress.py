#!/usr/bin/env python3
import argparse, pathlib, subprocess, tempfile, time
root=pathlib.Path(__file__).parents[1]
def main():
    p=argparse.ArgumentParser(); p.add_argument('--build-dir',default=str(root/'build')); p.add_argument('--clients',type=int,default=10); a=p.parse_args()
    with tempfile.TemporaryDirectory(prefix='library-stress-') as tmp:
        td=pathlib.Path(tmp); scen=td/'scenarios'; scen.mkdir()
        for i in range(a.clients): (scen/f'client_{i:03d}.txt').write_text('Register\nLend Shared_Stress\nReturn Shared_Stress\n')
        (scen/'seed.txt').write_text('Register_book Shared_Stress\n')
        for phase in (1,2):
            log=td/f'phase{phase}.log'; start=time.monotonic()
            r=subprocess.run([str(pathlib.Path(a.build_dir)/f'library_phase{phase}'),'--scenario-dir',str(scen),'--log-file',str(log)],cwd=root,text=True,capture_output=True,timeout=60)
            elapsed=time.monotonic()-start; data=log.read_text()
            lines=data.splitlines()
            complete=sum('REQUEST_COMPLETE' in line for line in lines)
            success=sum('REQUEST_COMPLETE' in line and 'result=success' in line for line in lines)
            errors=sum('[CLIENT] ERROR' in line or '[LIBRARY] ERROR' in line for line in lines)
            print(f'phase={phase}, clients={a.clients}, requests={complete}, successes={success}, unexpected_errors={errors}, seconds={elapsed:.3f}, returncode={r.returncode}')
            if r.returncode: raise SystemExit(r.stderr+r.stdout)
if __name__=='__main__': main()
