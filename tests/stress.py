#!/usr/bin/env python3
"""Deterministic scenario generator; CSV metrics are from actual shared log entries."""
import argparse
import csv
import json
from pathlib import Path
import platform
import random
import re
import statistics
import subprocess
import tempfile
import time

ROOT=Path(__file__).resolve().parents[1]
def generate(directory, clients, seed=4041):
    rng=random.Random(seed)
    for i in range(clients):
        (directory/f'client_{i:03d}.txt').write_text(f'Register\nRegister_book Own_{i}\nRegister_book Shared\nLend Own_{i}\nSleep {rng.uniform(.001,.005):.5f}\nReturn Own_{i}\nLend Shared\nReturn Shared\nLend Missing\nReturn Own_{i}\n')

def main():
    p=argparse.ArgumentParser(); p.add_argument('--build-dir',default=str(ROOT/'build'))
    p.add_argument('--clients',type=int); p.add_argument('--repetitions',type=int,default=2); p.add_argument('--seed',type=int,default=4041)
    p.add_argument('--output-dir',default=str(ROOT/'build/benchmarks')); args=p.parse_args()
    output=Path(args.output_dir); output.mkdir(parents=True,exist_ok=True)
    loads=[args.clients] if args.clients else [1,3,5,10,25,50,100]
    env={'kernel':platform.platform(),'compiler':subprocess.check_output(['g++','--version'],text=True).splitlines()[0], 'seed':args.seed,'repetitions':args.repetitions,'loads':loads,'build_dir':Path(args.build_dir).name,'method':'wall time includes creator startup/shutdown; request latency includes queue/network time; 9 requests per client; individual business outcomes depend on scheduling; no memory/CPU metric'}
    (output/'environment.json').write_text(json.dumps(env,indent=2))
    rows=[]
    with tempfile.TemporaryDirectory(prefix='library-stress-') as tmp:
        td=Path(tmp)
        for clients in loads:
            scen=td/f'scenarios-{clients}'; scen.mkdir(); generate(scen,clients,args.seed)
            for repetition in range(1,args.repetitions+1):
                for phase in [1,2]:
                    log=td/'run.log'; start=time.monotonic()
                    result=subprocess.run([str((Path(args.build_dir)/f'library_phase{phase}').resolve()),'--scenario-dir',str(scen),'--port','0','--log-file',str(log)],cwd=ROOT,text=True,capture_output=True,timeout=90)
                    elapsed=time.monotonic()-start; lines=log.read_text().splitlines()
                    requests=[line for line in lines if 'REQUEST_COMPLETE' in line]
                    success=sum('result=success' in line for line in requests)
                    latencies=[int(m.group(1)) for line in lines if (m:=re.search(r'latency_us=(\d+)',line))]
                    peaks=[int(m.group(1)) for line in lines if 'HANDLER_START' in line and (m:=re.search(r'active=(\d+)',line))]
                    errors=sum('[CLIENT] ERROR' in line or '[LIBRARY] ERROR' in line for line in lines)
                    row={'phase':phase,'clients':clients,'repetition':repetition,'requests':len(requests),'successes':success,'expected_failures':len(requests)-success,'unexpected_errors':errors,'seconds':round(elapsed,6),'throughput':round(len(requests)/elapsed,3),'average_latency_us':round(statistics.mean(latencies),2),'peak_handlers':max(peaks,default=0),'lock_contentions':sum('_LOCK_CONTENDED' in line for line in lines),'exit_code':result.returncode}
                    rows.append(row); print(json.dumps(row),flush=True)
                    raw=(result.stdout+result.stderr).replace(str(ROOT),'$PROJECT').replace(str(td),'<temporary-run>')
                    (output/f'phase{phase}-{clients}-rep{repetition}.txt').write_text(raw)
                    if result.returncode or errors or len(requests)!=clients*9 or row['peak_handlers']>3: raise RuntimeError(f'stress failure: {row}\n{raw}')
    with (output/'results.csv').open('w',newline='') as f:
        writer=csv.DictWriter(f,fieldnames=rows[0].keys()); writer.writeheader(); writer.writerows(rows)
    print(f'PASS: {len(rows)} stress runs; {sum(r["requests"] for r in rows)} requests; zero unexpected errors')
if __name__=='__main__': main()
